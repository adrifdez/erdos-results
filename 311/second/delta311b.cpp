#include <gmp.h>
#include <gmpxx.h>
#include <omp.h>
#include <sys/mman.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <numeric>
#include <random>
#include <string>
#include <vector>

using std::string;
using std::vector;
typedef uint64_t u64;
typedef uint32_t u32;
typedef unsigned __int128 u128;

static const int kMaxLimbs = 12;

[[noreturn]] static void fail(const string& message) {
  fprintf(stderr, "FATAL: %s\n", message.c_str());
  fflush(stderr);
  exit(2);
}

static void require(bool condition, const string& message) {
  if (!condition) fail(message);
}

static double secondsSince(std::chrono::steady_clock::time_point start) {
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

static double log2Of(const mpz_class& value) {
  if (value <= 0) return -1e300;
  long exponent = 0;
  double mantissa = mpz_get_d_2exp(&exponent, value.get_mpz_t());
  return std::log2(mantissa) + static_cast<double>(exponent);
}

static void toLimbs(const mpz_class& value, mp_limb_t* out, int limbs) {
  require(value >= 0, "negative value cannot be stored as limbs");
  require(static_cast<int>(mpz_size(value.get_mpz_t())) <= limbs, "value exceeds limb capacity");
  std::fill(out, out + limbs, 0);
  size_t count = 0;
  mpz_export(out, &count, -1, sizeof(mp_limb_t), 0, 0, value.get_mpz_t());
}

static mpz_class fromLimbs(const mp_limb_t* in, int limbs) {
  mpz_class value;
  mpz_import(value.get_mpz_t(), limbs, -1, sizeof(mp_limb_t), 0, 0, in);
  return value;
}

static u64 lowWord(const mpz_class& value) {
  mpz_class low = value % (mpz_class(1) << 64);
  u64 word = 0;
  mpz_export(&word, nullptr, -1, sizeof(u64), 0, 0, low.get_mpz_t());
  return word;
}

static u64 inverseModPowerOfTwo64(u64 odd) {
  u64 inverse = odd;
  for (int round = 0; round < 6; ++round) inverse *= 2 - odd * inverse;
  return inverse;
}

static u64 mulMod(u64 a, u64 b, u64 modulus) {
  return static_cast<u64>((static_cast<u128>(a) * b) % modulus);
}

static u64 subMod(u64 a, u64 b, u64 modulus) {
  return a >= b ? a - b : a + modulus - b;
}

static u64 addMod(u64 a, u64 b, u64 modulus) {
  u64 sum = a + b;
  return sum >= modulus ? sum - modulus : sum;
}

struct Options {
  int firstN = 0;
  int lastN = 0;
  string boundText;
  int threads = 8;
  int splitBitCap = 46;
  double candidateGoal = 1e4;
  double residueMargin = 1e3;
  vector<int> coarseExponents{6, 1, 1, 1, 1};
  vector<int> fineExponents{6, 2, 2, 1, 2};
  bool useFilters = true;
  bool useFineFilter = true;
  double verifyRate = 0.0;
  string outPath;
  size_t frontierTarget = 4096;
  bool verbose = false;
  bool checkRefutationsUnfiltered = false;
  int bottomLimit = 11;
  string dumpPath;
  double dumpRate = 0.0;
};

static vector<int> largestPrimeFactorTable(int n) {
  vector<int> table(n + 1, 1);
  for (int p = 2; p <= n; ++p) {
    if (table[p] != 1) continue;
    for (int k = p; k <= n; k += p) table[k] = p;
  }
  return table;
}

static u64 largestPowerAtMost(u64 p, u64 n) {
  u64 power = p;
  while (power * p <= n) power *= p;
  return power;
}

static u64 modulusFromExponents(const vector<int>& exponents, int bottomLimit) {
  static const u64 smallPrimes[5] = {2, 3, 5, 7, 11};
  u64 modulus = 1;
  for (int i = 0; i < 5; ++i) {
    if (static_cast<int>(smallPrimes[i]) > bottomLimit) continue;
    for (int e = 0; e < exponents[i]; ++e) modulus *= smallPrimes[i];
  }
  require(modulus % 64 == 0, "filter modulus must be a multiple of 64");
  return modulus;
}

struct PrimeGroup {
  int prime = 0;
  u64 power = 0;
  vector<int> members;
  bool separable = false;
};

struct Instance {
  int n = 0;
  mpz_class lcmAll;
  mpz_class width;
  mpz_class cofactor;
  u64 smoothLcm = 1;
  vector<int> smoothMembers;
  vector<PrimeGroup> splitGroups;
  vector<PrimeGroup> searchGroups;
  vector<int> splitItems;
  mpz_class splitModulus;
  int splitBits = 0;
  int limbs = 0;
  double log2ExpectedCandidates = 0;
};

static Instance buildInstance(int n, const mpq_class& bound, const Options& options) {
  Instance instance;
  instance.n = n;
  vector<int> lpf = largestPrimeFactorTable(n);
  instance.lcmAll = 1;
  instance.cofactor = 1;
  vector<PrimeGroup> allGroups;
  for (int p = 2; p <= n; ++p) {
    if (lpf[p] != p) continue;
    u64 power = largestPowerAtMost(p, n);
    instance.lcmAll *= static_cast<unsigned long>(power);
    if (p <= options.bottomLimit) {
      instance.smoothLcm *= power;
      continue;
    }
    instance.cofactor *= static_cast<unsigned long>(power);
    PrimeGroup group;
    group.prime = p;
    group.power = power;
    group.separable = true;
    for (int k = 1; k <= n; ++k) {
      if (lpf[k] == p) group.members.push_back(k);
      if (k % p == 0 && lpf[k] > p) group.separable = false;
    }
    allGroups.push_back(group);
  }
  for (int k = 1; k <= n; ++k)
    if (lpf[k] <= options.bottomLimit) instance.smoothMembers.push_back(k);
  std::reverse(allGroups.begin(), allGroups.end());

  mpq_class widthRational = bound * mpq_class(instance.lcmAll);
  widthRational.canonicalize();
  require(widthRational.get_den() == 1, "bound times lcm is not an integer");
  instance.width = widthRational.get_num();
  require(instance.width >= 1, "bound must be positive");

  double log2TwoWidth = log2Of(2 * instance.width + 1);
  double log2Margin = std::log2(options.residueMargin);
  double log2Goal = std::log2(options.candidateGoal);
  instance.splitModulus = 1;
  size_t index = 0;
  for (; index < allGroups.size(); ++index) {
    const PrimeGroup& group = allGroups[index];
    if (!group.separable) break;
    double log2Modulus = log2Of(instance.splitModulus);
    double log2Expected = instance.splitBits + log2TwoWidth - log2Modulus;
    bool marginReached = log2Modulus > log2TwoWidth + log2Margin;
    if (marginReached && log2Expected <= log2Goal) break;
    if (instance.splitBits + static_cast<int>(group.members.size()) > options.splitBitCap) break;
    instance.splitGroups.push_back(group);
    instance.splitModulus *= static_cast<unsigned long>(group.power);
    instance.splitBits += static_cast<int>(group.members.size());
    for (int member : group.members) instance.splitItems.push_back(member);
  }
  for (; index < allGroups.size(); ++index) instance.searchGroups.push_back(allGroups[index]);
  instance.log2ExpectedCandidates = instance.splitBits + log2TwoWidth - log2Of(instance.splitModulus);
  mpz_class largest = instance.lcmAll * 16;
  instance.limbs = static_cast<int>(mpz_size(largest.get_mpz_t())) + 1;
  require(instance.limbs <= kMaxLimbs, "too many limbs");
  return instance;
}

struct BottomBitmap {
  u64 smoothLcm = 0;
  vector<int> members;
  u64 total = 0;
  u64* words = nullptr;
  size_t wordCount = 0;

  BottomBitmap() = default;
  BottomBitmap(const BottomBitmap&) = delete;
  BottomBitmap& operator=(const BottomBitmap&) = delete;
  ~BottomBitmap() { release(); }

  void release() {
    if (words != nullptr) munmap(words, wordCount * sizeof(u64));
    words = nullptr;
    wordCount = 0;
  }

  bool has(u64 value) const { return value <= total && ((words[value >> 6] >> (value & 63)) & 1ULL); }

  static size_t roundedWords(size_t needed) {
    size_t perPage = 4096 / sizeof(u64);
    return (needed + perPage - 1) / perPage * perPage;
  }

  void ensureWords(size_t needed) {
    needed = roundedWords(needed);
    if (needed <= wordCount) return;
    void* region = nullptr;
    if (words == nullptr) {
      region = mmap(nullptr, needed * sizeof(u64), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    } else {
      region = mremap(words, wordCount * sizeof(u64), needed * sizeof(u64), MREMAP_MAYMOVE);
    }
    require(region != MAP_FAILED, "bitmap allocation failed");
    madvise(region, needed * sizeof(u64), MADV_HUGEPAGE);
    words = static_cast<u64*>(region);
    wordCount = needed;
  }

  void addWeight(u64 weight, int threads) {
    u64 newTotal = total + weight;
    ensureWords((newTotal >> 6) + 2);
    size_t wordShift = weight >> 6;
    unsigned bitShift = weight & 63;
    size_t topWord = newTotal >> 6;
    u64* data = words;
    auto shiftedSource = [data, wordShift, bitShift](size_t target) -> u64 {
      size_t source = target - wordShift;
      u64 value = data[source] << bitShift;
      if (bitShift != 0 && source > 0) value |= data[source - 1] >> (64 - bitShift);
      return value;
    };
    if (wordShift < 4096 || threads <= 1) {
      for (size_t target = topWord + 1; target-- > wordShift;) data[target] |= shiftedSource(target);
    } else {
      size_t blockEnd = topWord + 1;
      while (blockEnd > wordShift) {
        size_t blockBegin = blockEnd > 2 * wordShift ? blockEnd - wordShift : wordShift;
#pragma omp parallel for num_threads(threads) schedule(static)
        for (size_t target = blockBegin; target < blockEnd; ++target) data[target] |= shiftedSource(target);
        blockEnd = blockBegin;
      }
    }
    total = newTotal;
  }

  void rebuild(u64 lcmValue, const vector<int>& sortedMembers, int threads) {
    release();
    smoothLcm = lcmValue;
    vector<u64> weights;
    u64 sum = 0;
    for (int member : sortedMembers) {
      require(lcmValue % static_cast<u64>(member) == 0, "smooth member does not divide lcm");
      weights.push_back(lcmValue / static_cast<u64>(member));
      sum += weights.back();
    }
    std::sort(weights.begin(), weights.end());
    ensureWords((sum >> 6) + 2);
    words[0] = 1;
    total = 0;
    for (u64 weight : weights) addWeight(weight, threads);
    members = sortedMembers;
  }

  bool syncTo(u64 lcmValue, const vector<int>& smoothMembers, int threads) {
    vector<int> wanted = smoothMembers;
    std::sort(wanted.begin(), wanted.end());
    if (words != nullptr && lcmValue == smoothLcm && wanted == members) return false;
    bool canExtend = words != nullptr && lcmValue == smoothLcm && wanted.size() >= members.size() &&
                     std::equal(members.begin(), members.end(), wanted.begin());
    if (!canExtend) {
      rebuild(lcmValue, wanted, threads);
      return true;
    }
    for (size_t i = members.size(); i < wanted.size(); ++i) {
      require(lcmValue % static_cast<u64>(wanted[i]) == 0, "smooth member does not divide lcm");
      addWeight(lcmValue / static_cast<u64>(wanted[i]), threads);
    }
    members = wanted;
    return true;
  }
};

struct CyclicSet {
  u64 modulus = 0;
  vector<u64> words;
  bool full = false;
  u64 population = 0;

  bool has(u64 residue) const { return full || ((words[residue >> 6] >> (residue & 63)) & 1ULL); }
};

static void finishSet(CyclicSet& set) {
  u64 count = 0;
  for (u64 word : set.words) count += __builtin_popcountll(word);
  set.population = count;
  set.full = count == set.modulus;
  if (set.full) {
    set.words.clear();
    set.words.shrink_to_fit();
  }
}

static CyclicSet foldBitmap(const BottomBitmap& bitmap, u64 modulus, int threads) {
  CyclicSet result;
  result.modulus = modulus;
  size_t modulusWords = modulus / 64;
  result.words.assign(modulusWords, 0);
  size_t usedWords = (bitmap.total >> 6) + 1;
  u64* out = result.words.data();
  const u64* in = bitmap.words;
#pragma omp parallel num_threads(threads)
  {
    int thread = omp_get_thread_num();
    int threadCount = omp_get_num_threads();
    size_t begin = modulusWords * thread / threadCount;
    size_t end = modulusWords * (thread + 1) / threadCount;
    for (size_t base = 0; base < usedWords; base += modulusWords) {
      size_t limit = std::min(end, usedWords - base);
      for (size_t j = begin; j < limit; ++j) out[j] |= in[base + j];
    }
  }
  finishSet(result);
  return result;
}

static CyclicSet minkowskiSum(const CyclicSet& base, const vector<u64>& shifts, int threads) {
  CyclicSet result;
  result.modulus = base.modulus;
  if (base.full) {
    result.full = true;
    result.population = base.modulus;
    return result;
  }
  size_t modulusWords = base.modulus / 64;
  result.words.assign(modulusWords, 0);
  const u64* source = base.words.data();
  u64* target = result.words.data();
  int useThreads = modulusWords * shifts.size() > (size_t(1) << 22) ? threads : 1;
#pragma omp parallel num_threads(useThreads)
  {
    int thread = omp_get_thread_num();
    int threadCount = omp_get_num_threads();
    size_t begin = modulusWords * thread / threadCount;
    size_t end = modulusWords * (thread + 1) / threadCount;
    for (u64 shift : shifts) {
      size_t wordShift = shift >> 6;
      unsigned bitShift = shift & 63;
      for (size_t j = begin; j < end; ++j) {
        size_t i = j >= wordShift ? j - wordShift : j + modulusWords - wordShift;
        u64 value = source[i] << bitShift;
        if (bitShift != 0) {
          size_t previous = i == 0 ? modulusWords - 1 : i - 1;
          value |= source[previous] >> (64 - bitShift);
        }
        target[j] |= value;
      }
    }
  }
  finishSet(result);
  return result;
}

struct ResidueSystem {
  u64 modulus = 0;
  u64 cofactorInverse = 0;
  CyclicSet bottom;
};

struct SubsetTable {
  int prime = 0;
  u64 power = 0;
  int size = 0;
  int limbs = 0;
  vector<int> members;
  vector<int> doubleIds;
  int doubleCount = 0;
  vector<mp_limb_t> sums;
  vector<u64> coarseResidue;
  vector<u64> fineResidue;
  vector<u32> bucketStart;

  const mp_limb_t* sumAt(size_t entry) const { return sums.data() + entry * limbs; }
  size_t bucketKey(u64 cls, u32 signature) const { return cls * (1ULL << doubleCount) + signature; }
};

struct DoubleInfo {
  int number = 0;
  int ownerLevel = 0;
  int ownerPosition = 0;
  vector<int> affectedLevels;
  mpz_class term;
};

static SubsetTable buildSubsetTable(const PrimeGroup& group, const Instance& instance, const vector<DoubleInfo>& doubles,
                                    int level, const ResidueSystem& coarse, const ResidueSystem& fine) {
  SubsetTable table;
  table.prime = group.prime;
  table.power = group.power;
  table.members = group.members;
  table.size = static_cast<int>(group.members.size());
  table.limbs = instance.limbs;
  require(table.size <= 26, "group too large for subset table");
  vector<int> positionDoubleSlot(table.size, -1);
  for (size_t d = 0; d < doubles.size(); ++d) {
    if (doubles[d].ownerLevel != level) continue;
    positionDoubleSlot[doubles[d].ownerPosition] = table.doubleCount;
    table.doubleIds.push_back(static_cast<int>(d));
    ++table.doubleCount;
  }
  require(table.doubleCount <= 8, "too many doubles in one group");
  int limbs = instance.limbs;
  size_t count = size_t(1) << table.size;
  vector<mp_limb_t> termLimbs(static_cast<size_t>(table.size) * limbs);
  vector<u64> termClass(table.size), termCoarse(table.size), termFine(table.size);
  for (int i = 0; i < table.size; ++i) {
    mpz_class term = instance.lcmAll / group.members[i];
    toLimbs(term, termLimbs.data() + static_cast<size_t>(i) * limbs, limbs);
    termClass[i] = mpz_fdiv_ui(term.get_mpz_t(), group.power);
    termCoarse[i] = mulMod(mpz_fdiv_ui(term.get_mpz_t(), coarse.modulus), coarse.cofactorInverse, coarse.modulus);
    termFine[i] =
        fine.modulus ? mulMod(mpz_fdiv_ui(term.get_mpz_t(), fine.modulus), fine.cofactorInverse, fine.modulus) : 0;
  }
  vector<mp_limb_t> rawSums(count * limbs, 0);
  vector<u64> rawClass(count, 0), rawCoarse(count, 0), rawFine(count, 0);
  vector<u32> rawSignature(count, 0);
  for (size_t mask = 1; mask < count; ++mask) {
    int low = __builtin_ctzll(mask);
    size_t previous = mask & (mask - 1);
    mp_limb_t carry = mpn_add_n(rawSums.data() + mask * limbs, rawSums.data() + previous * limbs,
                                termLimbs.data() + static_cast<size_t>(low) * limbs, limbs);
    require(carry == 0, "subset sum overflow");
    rawClass[mask] = addMod(rawClass[previous], termClass[low], group.power);
    rawCoarse[mask] = addMod(rawCoarse[previous], termCoarse[low], coarse.modulus);
    rawFine[mask] = fine.modulus ? addMod(rawFine[previous], termFine[low], fine.modulus) : 0;
    rawSignature[mask] =
        rawSignature[previous] | (positionDoubleSlot[low] >= 0 ? (1u << positionDoubleSlot[low]) : 0u);
  }
  vector<u32> order(count);
  std::iota(order.begin(), order.end(), 0);
  auto keyOf = [&](u32 mask) { return table.bucketKey(rawClass[mask], rawSignature[mask]); };
  std::sort(order.begin(), order.end(), [&](u32 a, u32 b) {
    size_t keyA = keyOf(a), keyB = keyOf(b);
    if (keyA != keyB) return keyA < keyB;
    return mpn_cmp(rawSums.data() + static_cast<size_t>(a) * limbs, rawSums.data() + static_cast<size_t>(b) * limbs,
                   limbs) < 0;
  });
  table.sums.resize(count * limbs);
  table.coarseResidue.resize(count);
  table.fineResidue.resize(count);
  size_t keyCount = table.bucketKey(group.power, 0);
  table.bucketStart.assign(keyCount + 1, 0);
  for (size_t e = 0; e < count; ++e) {
    u32 mask = order[e];
    std::copy(rawSums.begin() + static_cast<size_t>(mask) * limbs,
              rawSums.begin() + static_cast<size_t>(mask + 1) * limbs, table.sums.begin() + e * limbs);
    table.coarseResidue[e] = rawCoarse[mask];
    table.fineResidue[e] = rawFine[mask];
    table.bucketStart[keyOf(mask) + 1]++;
  }
  for (size_t k = 0; k < keyCount; ++k) table.bucketStart[k + 1] += table.bucketStart[k];
  return table;
}

struct HalfList {
  int bits = 0;
  int limbs = 0;
  int levels = 0;
  vector<mp_limb_t> values;
  vector<u32> masks;
  vector<uint16_t> wrapResidues;
  size_t count() const { return masks.size(); }
  const mp_limb_t* valueAt(size_t i) const { return values.data() + i * limbs; }
  const uint16_t* wrapAt(size_t i) const { return wrapResidues.data() + i * levels; }
};

static u64 bitsAt(const mp_limb_t* value, int limbs, size_t shift) {
  size_t word = shift / 64;
  unsigned offset = shift % 64;
  if (word >= static_cast<size_t>(limbs)) return 0;
  u64 result = value[word] >> offset;
  if (offset != 0 && word + 1 < static_cast<size_t>(limbs)) result |= value[word + 1] << (64 - offset);
  return result;
}

static HalfList buildHalf(const vector<mpz_class>& residues, const vector<vector<u64>>& itemLevelResidues,
                          const vector<u64>& levelModuli, int limbs, const mp_limb_t* modulus, size_t keyShift,
                          int threads) {
  HalfList half;
  half.bits = static_cast<int>(residues.size());
  half.limbs = limbs;
  half.levels = static_cast<int>(levelModuli.size());
  int levels = half.levels;
  size_t count = size_t(1) << half.bits;
  vector<mp_limb_t> termLimbs(residues.size() * limbs);
  for (size_t i = 0; i < residues.size(); ++i) toLimbs(residues[i], termLimbs.data() + i * limbs, limbs);
  vector<mp_limb_t> raw(count * limbs, 0);
  vector<uint16_t> exactResidues(count * levels, 0);
  for (size_t mask = 1; mask < count; ++mask) {
    int low = __builtin_ctzll(mask);
    size_t previous = mask & (mask - 1);
    mp_limb_t* out = raw.data() + mask * limbs;
    mp_limb_t carry =
        mpn_add_n(out, raw.data() + previous * limbs, termLimbs.data() + static_cast<size_t>(low) * limbs, limbs);
    require(carry == 0, "half sum overflow");
    if (mpn_cmp(out, modulus, limbs) >= 0) mpn_sub_n(out, out, modulus, limbs);
    for (int level = 0; level < levels; ++level)
      exactResidues[mask * levels + level] = static_cast<uint16_t>(
          addMod(exactResidues[previous * levels + level], itemLevelResidues[low][level], levelModuli[level]));
  }
  vector<uint16_t> rawWrap(count * levels, 0);
#pragma omp parallel for num_threads(threads) schedule(static)
  for (size_t mask = 0; mask < count; ++mask) {
    const mp_limb_t* value = raw.data() + mask * limbs;
    for (int level = 0; level < levels; ++level) {
      u64 reduced = mpn_mod_1(value, limbs, levelModuli[level]);
      rawWrap[mask * levels + level] =
          static_cast<uint16_t>(subMod(reduced, exactResidues[mask * levels + level], levelModuli[level]));
    }
  }
  vector<uint16_t>().swap(exactResidues);
  vector<std::pair<u64, u32>> keyed(count);
  for (size_t mask = 0; mask < count; ++mask)
    keyed[mask] = {bitsAt(raw.data() + mask * limbs, limbs, keyShift), static_cast<u32>(mask)};
  std::sort(keyed.begin(), keyed.end());
  auto exactLess = [&](const std::pair<u64, u32>& a, const std::pair<u64, u32>& b) {
    return mpn_cmp(raw.data() + static_cast<size_t>(a.second) * limbs, raw.data() + static_cast<size_t>(b.second) * limbs,
                   limbs) < 0;
  };
  for (size_t runStart = 0; runStart < count;) {
    size_t runEnd = runStart + 1;
    while (runEnd < count && keyed[runEnd].first == keyed[runStart].first) ++runEnd;
    if (runEnd - runStart > 1) std::sort(keyed.begin() + runStart, keyed.begin() + runEnd, exactLess);
    runStart = runEnd;
  }
  half.values.resize(count * limbs);
  half.masks.resize(count);
  half.wrapResidues.resize(count * levels);
  for (size_t i = 0; i < count; ++i) {
    u32 mask = keyed[i].second;
    std::copy(raw.begin() + static_cast<size_t>(mask) * limbs, raw.begin() + static_cast<size_t>(mask + 1) * limbs,
              half.values.begin() + i * limbs);
    std::copy(rawWrap.begin() + static_cast<size_t>(mask) * levels,
              rawWrap.begin() + static_cast<size_t>(mask + 1) * levels, half.wrapResidues.begin() + i * levels);
    half.masks[i] = mask;
  }
  for (size_t i = 1; i < count; ++i)
    require(mpn_cmp(half.valueAt(i - 1), half.valueAt(i), limbs) <= 0, "half list not sorted");
  return half;
}

struct Candidate {
  mpz_class difference;
  mpz_class magnitude;
  u64 splitMask = 0;
};

class SplitEnumerator {
 public:
  SplitEnumerator(const Instance& instance, const vector<u64>& levelModuli, int threads)
      : instance_(instance), levelModuli_(levelModuli) {
    const mpz_class& modulus = instance.splitModulus;
    for (int item : instance.splitItems) residues_.push_back(mpz_class(instance.lcmAll / item) % modulus);
    exhaustive_ = modulus <= 2 * instance.width;
    if (exhaustive_) {
      require(instance.splitBits <= 24, "split residues do not determine D and too many subsets to enumerate");
      return;
    }
    int levels = static_cast<int>(levelModuli.size());
    vector<vector<u64>> itemLevelResidues;
    for (int item : instance.splitItems) {
      mpz_class term = instance.lcmAll / item;
      vector<u64> perLevel(levels);
      for (int level = 0; level < levels; ++level) perLevel[level] = mpz_fdiv_ui(term.get_mpz_t(), levelModuli[level]);
      itemLevelResidues.push_back(perLevel);
    }
    for (int multiple = 0; multiple < 3; ++multiple) {
      vector<uint16_t> perLevel(levels);
      mpz_class wrapped = -mpz_class(multiple) * modulus;
      for (int level = 0; level < levels; ++level)
        perLevel[level] = static_cast<uint16_t>(mpz_fdiv_ui(wrapped.get_mpz_t(), levelModuli[level]));
      windowWrap_.push_back(perLevel);
    }
    leftBits_ = instance.splitBits / 2;
    limbs_ = static_cast<int>(mpz_size(mpz_class(modulus * 2).get_mpz_t())) + 1;
    modulusLimbs_.assign(limbs_, 0);
    toLimbs(modulus, modulusLimbs_.data(), limbs_);
    size_t bitLength = mpz_sizeinbase(modulus.get_mpz_t(), 2);
    size_t keyShift = bitLength > 64 ? bitLength - 64 : 0;
    vector<mpz_class> leftResidues(residues_.begin(), residues_.begin() + leftBits_);
    vector<mpz_class> rightResidues(residues_.begin() + leftBits_, residues_.end());
    vector<vector<u64>> leftItems(itemLevelResidues.begin(), itemLevelResidues.begin() + leftBits_);
    vector<vector<u64>> rightItems(itemLevelResidues.begin() + leftBits_, itemLevelResidues.end());
    left_ = buildHalf(leftResidues, leftItems, levelModuli, limbs_, modulusLimbs_.data(), keyShift, threads);
    right_ = buildHalf(rightResidues, rightItems, levelModuli, limbs_, modulusLimbs_.data(), keyShift, threads);
  }

  bool exhaustive() const { return exhaustive_; }
  const uint16_t* leftWrap(size_t i) const { return left_.wrapAt(i); }
  const uint16_t* rightWrap(size_t j) const { return right_.wrapAt(j); }
  const uint16_t* windowWrap(int window) const { return windowWrap_[window].data(); }

  u64 maskOf(size_t i, size_t j) const {
    return static_cast<u64>(left_.masks[i]) | (static_cast<u64>(right_.masks[j]) << leftBits_);
  }

  mpz_class differenceOf(size_t i, size_t j, int window) const {
    vector<mp_limb_t> sum(limbs_);
    mpn_add_n(sum.data(), left_.valueAt(i), right_.valueAt(j), limbs_);
    return fromLimbs(sum.data(), limbs_) - window * instance_.splitModulus;
  }

  template <typename PairVisit>
  void forEachPair(const mpz_class& width, int threads, PairVisit&& visit) const {
    vector<mp_limb_t> modulusLimbs(limbs_, 0);
    toLimbs(instance_.splitModulus, modulusLimbs.data(), limbs_);
    forEachRange(width, threads, [&](int thread, size_t i, size_t first, size_t last, int window) {
      vector<mp_limb_t> sum(limbs_);
      for (size_t j = first; j < last; ++j) {
        if (window == 1) {
          mpn_add_n(sum.data(), left_.valueAt(i), right_.valueAt(j), limbs_);
          if (mpn_cmp(sum.data(), modulusLimbs.data(), limbs_) == 0) continue;
        }
        visit(thread, i, j, window);
      }
    });
  }

  u64 countPairs(const mpz_class& width, int threads) const {
    vector<mp_limb_t> modulusLimbs(limbs_, 0);
    toLimbs(instance_.splitModulus, modulusLimbs.data(), limbs_);
    struct alignas(64) PaddedCount {
      u64 value = 0;
    };
    vector<PaddedCount> counts(std::max(1, threads));
    forEachRange(width, threads, [&](int thread, size_t i, size_t first, size_t last, int window) {
      u64 count = last - first;
      if (window == 1 && first < last) {
        vector<mp_limb_t> sum(limbs_);
        size_t lo = first, hi = last;
        while (lo < hi) {
          size_t mid = lo + (hi - lo) / 2;
          mpn_add_n(sum.data(), left_.valueAt(i), right_.valueAt(mid), limbs_);
          if (mpn_cmp(sum.data(), modulusLimbs.data(), limbs_) < 0) lo = mid + 1;
          else hi = mid;
        }
        for (size_t j = lo; j < last; ++j) {
          mpn_add_n(sum.data(), left_.valueAt(i), right_.valueAt(j), limbs_);
          if (mpn_cmp(sum.data(), modulusLimbs.data(), limbs_) != 0) break;
          --count;
        }
      }
      counts[thread].value += count;
    });
    u64 total = 0;
    for (const PaddedCount& count : counts) total += count.value;
    return total;
  }

  template <typename RangeVisit>
  void forEachRange(const mpz_class& width, int threads, RangeVisit&& visit) const {
    require(!exhaustive_, "pair enumeration needs the split modulus to exceed twice the width");
    if (width <= 0) return;
    const mpz_class& modulus = instance_.splitModulus;
    require(2 * width < modulus, "window too wide for the split modulus");
    vector<std::pair<mpz_class, mpz_class>> windows = {
        {mpz_class(1), width}, {modulus - width, modulus + width}, {2 * modulus - width, 2 * modulus - 2}};
    int limbs = limbs_;
    for (int window = 0; window < 3; ++window) {
      if (windows[window].second < windows[window].first) continue;
      vector<mp_limb_t> lowLimbs(limbs), highLimbs(limbs);
      toLimbs(windows[window].first, lowLimbs.data(), limbs);
      toLimbs(windows[window].second, highLimbs.data(), limbs);
#pragma omp parallel num_threads(threads)
      {
        int thread = omp_get_thread_num();
        int threadCount = omp_get_num_threads();
        size_t begin = left_.count() * thread / threadCount;
        size_t end = left_.count() * (thread + 1) / threadCount;
        vector<mp_limb_t> sum(limbs);
        auto firstIndex = [&](const mp_limb_t* a, const mp_limb_t* bound, bool strict) {
          size_t lo = 0, hi = right_.count();
          while (lo < hi) {
            size_t mid = lo + (hi - lo) / 2;
            mpn_add_n(sum.data(), a, right_.valueAt(mid), limbs);
            int comparison = mpn_cmp(sum.data(), bound, limbs);
            bool before = strict ? comparison <= 0 : comparison < 0;
            if (before) lo = mid + 1;
            else hi = mid;
          }
          return lo;
        };
        if (begin < end) {
          size_t firstAtLeastLow = firstIndex(left_.valueAt(begin), lowLimbs.data(), false);
          size_t firstAboveHigh = firstIndex(left_.valueAt(begin), highLimbs.data(), true);
          for (size_t i = begin; i < end; ++i) {
            const mp_limb_t* a = left_.valueAt(i);
            while (firstAtLeastLow > 0) {
              mpn_add_n(sum.data(), a, right_.valueAt(firstAtLeastLow - 1), limbs);
              if (mpn_cmp(sum.data(), lowLimbs.data(), limbs) >= 0) --firstAtLeastLow;
              else break;
            }
            while (firstAboveHigh > 0) {
              mpn_add_n(sum.data(), a, right_.valueAt(firstAboveHigh - 1), limbs);
              if (mpn_cmp(sum.data(), highLimbs.data(), limbs) > 0) --firstAboveHigh;
              else break;
            }
            if (firstAtLeastLow < firstAboveHigh) visit(thread, i, firstAtLeastLow, firstAboveHigh, window);
          }
        }
      }
    }
  }

  template <typename Visit>
  void forEach(const mpz_class& width, int threads, Visit&& visit) const {
    if (width <= 0) return;
    const mpz_class& modulus = instance_.splitModulus;
    if (exhaustive_) {
      int bits = instance_.splitBits;
      for (u64 mask = 0; mask < (1ULL << bits); ++mask) {
        mpz_class residue = 0;
        for (int b = 0; b < bits; ++b)
          if ((mask >> b) & 1) residue += residues_[b];
        residue %= modulus;
        mpz_class steps = (residue + width) / modulus;
        mpz_class difference = residue - steps * modulus;
        for (; difference <= width; difference += modulus)
          if (difference != 0) visit(0, difference, mask);
      }
      return;
    }
    forEachPair(width, threads, [&](int thread, size_t i, size_t j, int window) {
      visit(thread, differenceOf(i, j, window), maskOf(i, j));
    });
  }

 private:
  const Instance& instance_;
  vector<u64> levelModuli_;
  vector<mpz_class> residues_;
  bool exhaustive_ = false;
  int leftBits_ = 0;
  int limbs_ = 0;
  vector<mp_limb_t> modulusLimbs_;
  vector<vector<uint16_t>> windowWrap_;
  HalfList left_;
  HalfList right_;
};

struct Counters {
  u64 nodes = 0;
  u64 leaves = 0;
  u64 filterRejects = 0;
  u64 verifiedRejects = 0;
  u64 rootRejects = 0;
  u64 boundRejects = 0;
  u64 emptyRejects = 0;
  u64 deepSearches = 0;
};

struct SharedCounters {
  std::atomic<u64> nodes{0};
  std::atomic<u64> leaves{0};
  std::atomic<u64> filterRejects{0};
  std::atomic<u64> verifiedRejects{0};

  void add(const Counters& local) {
    nodes += local.nodes;
    leaves += local.leaves;
    filterRejects += local.filterRejects;
    verifiedRejects += local.verifiedRejects;
  }
};

struct LevelPlan {
  const SubsetTable* table = nullptr;
  size_t begin = 0;
  size_t end = 0;
  mp_limb_t lowAfter[kMaxLimbs];
  mp_limb_t highAfter[kMaxLimbs];
  const CyclicSet* coarseAfter = nullptr;
  const CyclicSet* fineAfter = nullptr;
};

struct FrontierNode {
  int level = 0;
  mp_limb_t remainder[kMaxLimbs];
  u64 coarse = 0;
  u64 fine = 0;
};

struct SolutionRecord {
  bool found = false;
  u64 bottomValue = 0;
};

class Searcher {
 public:
  Searcher(const Instance& instance, const BottomBitmap& bitmap, const vector<SubsetTable>& tables,
           const vector<DoubleInfo>& doubles, const ResidueSystem& coarse, const ResidueSystem& fine,
           const Options& options)
      : bitmap_(bitmap), tables_(tables), doubles_(doubles), coarse_(coarse), fine_(fine), options_(options) {
    limbs_ = instance.limbs;
    toLimbs(instance.cofactor, cofactorLimbs_, limbs_);
    u64 low = lowWord(instance.cofactor);
    require(low % 2 == 1, "cofactor must be odd");
    cofactorInverse64_ = inverseModPowerOfTwo64(low);
    require(cofactorInverse64_ * low == 1, "inverse computation failed");
    require(bitmap.total < (1ULL << 62), "bitmap too large");
    bottomCeiling_ = instance.cofactor * mpz_class(static_cast<unsigned long>(bitmap.total));
    require(tables.size() <= 64, "too many search levels");
    levelDependsOnDoubles_.assign(tables.size(), false);
    doubleSlot_.assign(doubles.size(), 0);
    doubleTermResidue_.assign(doubles.size(), vector<u64>(tables.size(), 0));
    doubleAffects_.assign(doubles.size(), vector<bool>(tables.size(), false));
    for (size_t d = 0; d < doubles.size(); ++d) {
      const DoubleInfo& info = doubles[d];
      levelDependsOnDoubles_[info.ownerLevel] = true;
      const SubsetTable& owner = tables[info.ownerLevel];
      for (int slot = 0; slot < owner.doubleCount; ++slot)
        if (owner.doubleIds[slot] == static_cast<int>(d)) doubleSlot_[d] = 1u << slot;
      for (int level : info.affectedLevels) {
        levelDependsOnDoubles_[level] = true;
        doubleAffects_[d][level] = true;
        doubleTermResidue_[d][level] = mpz_fdiv_ui(info.term.get_mpz_t(), tables[level].power);
      }
    }
  }

  bool quickRefutes(const mpz_class& remainder, string* reasons) const {
    if (remainder < 0) {
      if (reasons) *reasons = "N";
      return true;
    }
    int levels = static_cast<int>(tables_.size());
    u64 residues[64];
    for (int level = 0; level < levels; ++level)
      residues[level] = mpz_fdiv_ui(remainder.get_mpz_t(), tables_[level].power);
    return residuesRefute(residues, reasons);
  }

  bool residuesRefute(const u64* residues, string* reasons) const {
    int levels = static_cast<int>(tables_.size());
    for (int level = 0; level < levels; ++level) {
      if (levelDependsOnDoubles_[level]) continue;
      const SubsetTable& table = tables_[level];
      size_t key = table.bucketKey(residues[level], 0);
      if (table.bucketStart[key] == table.bucketStart[key + 1]) {
        if (reasons) *reasons = "F";
        return true;
      }
    }
    size_t assignments = size_t(1) << doubles_.size();
    for (size_t assignment = 0; assignment < assignments; ++assignment)
      if (!assignmentHasEmptyLevel(residues, assignment)) return false;
    if (reasons) *reasons = string(assignments, 'E');
    return true;
  }

  bool levelDependsOnDoubles(int level) const { return levelDependsOnDoubles_[level]; }

  Counters summary;
  double filterSeconds = 0;
  string lastReasons;

  bool searchRemainder(const mpz_class& remainder, SharedCounters& shared, SolutionRecord& record) {
    lastReasons.clear();
    if (remainder < 0) {
      summary.boundRejects++;
      lastReasons = "N";
      return false;
    }
    int levels = static_cast<int>(tables_.size());
    for (int level = 0; level < levels; ++level) {
      if (levelDependsOnDoubles_[level]) continue;
      const SubsetTable& table = tables_[level];
      size_t key = table.bucketKey(mpz_fdiv_ui(remainder.get_mpz_t(), table.power), 0);
      if (table.bucketStart[key] == table.bucketStart[key + 1]) {
        summary.emptyRejects++;
        lastReasons = "F";
        return false;
      }
    }
    size_t assignments = size_t(1) << doubles_.size();
    for (size_t assignment = 0; assignment < assignments; ++assignment)
      if (searchAssignment(remainder, assignment, levels, shared, record)) return true;
    return false;
  }

 private:
  bool searchAssignment(const mpz_class& remainder, size_t assignment, int levels, SharedCounters& shared,
                        SolutionRecord& record) {
    plans_.assign(levels, LevelPlan());
    for (int level = 0; level < levels; ++level) {
      const SubsetTable& table = tables_[level];
      mpz_class adjusted = remainder;
      u32 signature = 0;
      for (size_t d = 0; d < doubles_.size(); ++d) {
        bool chosen = (assignment >> d) & 1;
        const DoubleInfo& info = doubles_[d];
        if (!chosen) continue;
        if (info.ownerLevel == level)
          for (int slot = 0; slot < table.doubleCount; ++slot)
            if (table.doubleIds[slot] == static_cast<int>(d)) signature |= 1u << slot;
        if (std::find(info.affectedLevels.begin(), info.affectedLevels.end(), level) != info.affectedLevels.end())
          adjusted -= info.term;
      }
      unsigned long cls = mpz_fdiv_ui(adjusted.get_mpz_t(), table.power);
      size_t key = table.bucketKey(cls, signature);
      plans_[level].table = &table;
      plans_[level].begin = table.bucketStart[key];
      plans_[level].end = table.bucketStart[key + 1];
      if (plans_[level].begin == plans_[level].end) {
        summary.emptyRejects++;
        lastReasons += 'E';
        return false;
      }
    }
    mpz_class low = 0, high = bottomCeiling_;
    for (int level = levels - 1; level >= 0; --level) {
      toLimbs(low, plans_[level].lowAfter, limbs_);
      toLimbs(high, plans_[level].highAfter, limbs_);
      const SubsetTable& table = *plans_[level].table;
      low += fromLimbs(table.sumAt(plans_[level].begin), limbs_);
      high += fromLimbs(table.sumAt(plans_[level].end - 1), limbs_);
    }
    if (remainder < low || remainder > high) {
      summary.boundRejects++;
      lastReasons += 'B';
      return false;
    }

    u64 coarseRoot = mulMod(mpz_fdiv_ui(remainder.get_mpz_t(), coarse_.modulus), coarse_.cofactorInverse, coarse_.modulus);
    u64 fineRoot =
        fine_.modulus ? mulMod(mpz_fdiv_ui(remainder.get_mpz_t(), fine_.modulus), fine_.cofactorInverse, fine_.modulus) : 0;
    mp_limb_t rootLimbs[kMaxLimbs];
    toLimbs(remainder, rootLimbs, limbs_);
    Counters local;

    if (options_.useFilters) {
      auto filterStart = std::chrono::steady_clock::now();
      buildFilterChain(coarse_, coarseStorage_, coarseChain_, levels, true);
      bool coarsePass = coarseChain_[0]->has(coarseRoot);
      bool finePass = coarsePass;
      if (coarsePass && fine_.modulus) {
        buildFilterChain(fine_, fineStorage_, fineChain_, levels, false);
        finePass = fineChain_[0]->has(fineRoot);
      }
      filterSeconds += secondsSince(filterStart);
      if (!finePass) {
        summary.rootRejects++;
        lastReasons += 'R';
        noteReject(0, rootLimbs, local);
        shared.add(local);
        return false;
      }
      for (int level = 0; level < levels; ++level) {
        plans_[level].coarseAfter = coarseChain_[level + 1];
        plans_[level].fineAfter = fine_.modulus ? fineChain_[level + 1] : nullptr;
      }
    }
    summary.deepSearches++;
    lastReasons += 'D';

    if (levels == 0) {
      u64 bottomValue = 0;
      local.leaves++;
      shared.add(local);
      if (bottomAccepts(rootLimbs, &bottomValue)) {
        record.found = true;
        record.bottomValue = bottomValue;
        return true;
      }
      return false;
    }

    vector<FrontierNode> frontier(1);
    frontier[0].level = 0;
    std::copy(rootLimbs, rootLimbs + limbs_, frontier[0].remainder);
    frontier[0].coarse = coarseRoot;
    frontier[0].fine = fineRoot;
    while (frontier.size() < options_.frontierTarget && frontier[0].level < levels - 2) {
      vector<FrontierNode> next;
      for (const FrontierNode& node : frontier) expandNode(node, next, local);
      frontier.swap(next);
      if (frontier.empty()) {
        shared.add(local);
        return false;
      }
    }
    shared.add(local);
    std::atomic<bool> found{false};
    std::atomic<u64> foundBottom{0};
    int threads = frontier.size() > 1 ? options_.threads : 1;
#pragma omp parallel for num_threads(threads) schedule(dynamic, 1)
    for (size_t i = 0; i < frontier.size(); ++i) {
      if (found.load(std::memory_order_relaxed)) continue;
      Counters nodeCounters;
      u64 bottomValue = 0;
      if (dfs(frontier[i].level, frontier[i].remainder, frontier[i].coarse, frontier[i].fine, nodeCounters,
              options_.useFilters, &bottomValue, &found)) {
        foundBottom = bottomValue;
        found = true;
      }
      shared.add(nodeCounters);
    }
    if (found) {
      record.found = true;
      record.bottomValue = foundBottom;
      return true;
    }
    return false;
  }

  bool sampleVerify() {
    thread_local std::mt19937_64 generator(1234567 + 7919 * omp_get_thread_num());
    std::uniform_real_distribution<double> uniform(0.0, 1.0);
    return uniform(generator) < options_.verifyRate;
  }

  void noteReject(int level, const mp_limb_t* remainder, Counters& counters) {
    counters.filterRejects++;
    if (options_.verifyRate <= 0 || !sampleVerify()) return;
    u64 bottomValue = 0;
    bool realizable = level == static_cast<int>(tables_.size()) ? bottomAccepts(remainder, &bottomValue)
                                                                : dfs(level, remainder, 0, 0, counters, false, &bottomValue);
    if (realizable) fail("filter rejected a realizable node");
    counters.verifiedRejects++;
  }

  void buildFilterChain(const ResidueSystem& system, vector<CyclicSet>& storage, vector<const CyclicSet*>& chain,
                        int levels, bool coarse) {
    storage.assign(levels, CyclicSet());
    chain.assign(levels + 1, nullptr);
    chain[levels] = &system.bottom;
    for (int level = levels - 1; level >= 0; --level) {
      if (chain[level + 1]->full) {
        storage[level].modulus = system.modulus;
        storage[level].full = true;
        storage[level].population = system.modulus;
        chain[level] = &storage[level];
        continue;
      }
      const SubsetTable& table = *plans_[level].table;
      vector<u64> shifts;
      shifts.reserve(plans_[level].end - plans_[level].begin);
      for (size_t e = plans_[level].begin; e < plans_[level].end; ++e)
        shifts.push_back(coarse ? table.coarseResidue[e] : table.fineResidue[e]);
      std::sort(shifts.begin(), shifts.end());
      shifts.erase(std::unique(shifts.begin(), shifts.end()), shifts.end());
      storage[level] = minkowskiSum(*chain[level + 1], shifts, options_.threads);
      chain[level] = &storage[level];
    }
  }

  bool bottomAccepts(const mp_limb_t* remainder, u64* bottomValue) const {
    u64 quotient = remainder[0] * cofactorInverse64_;
    mp_limb_t product[kMaxLimbs];
    mp_limb_t carry = mpn_mul_1(product, cofactorLimbs_, limbs_, quotient);
    if (carry != 0 || mpn_cmp(product, remainder, limbs_) != 0) fail("remainder at bottom is not a multiple of the cofactor");
    *bottomValue = quotient;
    return bitmap_.has(quotient);
  }

  void rangeFor(const LevelPlan& plan, const mp_limb_t* remainder, size_t* first, size_t* last) const {
    const SubsetTable& table = *plan.table;
    mp_limb_t lowSum[kMaxLimbs], highSum[kMaxLimbs];
    bool lowNegative = mpn_sub_n(lowSum, remainder, plan.highAfter, limbs_) != 0;
    bool highNegative = mpn_sub_n(highSum, remainder, plan.lowAfter, limbs_) != 0;
    if (highNegative) {
      *first = *last = plan.begin;
      return;
    }
    size_t lo = plan.begin, hi = plan.end;
    if (!lowNegative) {
      while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (mpn_cmp(table.sumAt(mid), lowSum, limbs_) < 0) lo = mid + 1;
        else hi = mid;
      }
    }
    size_t begin = lo;
    hi = plan.end;
    while (lo < hi) {
      size_t mid = lo + (hi - lo) / 2;
      if (mpn_cmp(table.sumAt(mid), highSum, limbs_) <= 0) lo = mid + 1;
      else hi = mid;
    }
    *first = begin;
    *last = lo;
  }

  bool passesFilters(const LevelPlan& plan, u64 coarse, u64 fine) const {
    if (!plan.coarseAfter->has(coarse)) return false;
    if (plan.fineAfter != nullptr && !plan.fineAfter->has(fine)) return false;
    return true;
  }

  void expandNode(const FrontierNode& node, vector<FrontierNode>& next, Counters& counters) {
    const LevelPlan& plan = plans_[node.level];
    const SubsetTable& table = *plan.table;
    size_t first = 0, last = 0;
    rangeFor(plan, node.remainder, &first, &last);
    counters.nodes++;
    for (size_t e = first; e < last; ++e) {
      FrontierNode child;
      child.level = node.level + 1;
      child.coarse = subMod(node.coarse, table.coarseResidue[e], coarse_.modulus);
      child.fine = fine_.modulus ? subMod(node.fine, table.fineResidue[e], fine_.modulus) : 0;
      mpn_sub_n(child.remainder, node.remainder, table.sumAt(e), limbs_);
      if (options_.useFilters && !passesFilters(plan, child.coarse, child.fine)) {
        noteReject(child.level, child.remainder, counters);
        continue;
      }
      next.push_back(child);
    }
  }

  bool dfs(int level, const mp_limb_t* remainder, u64 coarse, u64 fine, Counters& counters, bool filtered,
           u64* bottomValue, std::atomic<bool>* stop = nullptr) {
    const LevelPlan& plan = plans_[level];
    const SubsetTable& table = *plan.table;
    size_t first = 0, last = 0;
    rangeFor(plan, remainder, &first, &last);
    counters.nodes++;
    bool lastLevel = level + 1 == static_cast<int>(tables_.size());
    mp_limb_t child[kMaxLimbs];
    for (size_t e = first; e < last; ++e) {
      u64 childCoarse = 0, childFine = 0;
      if (filtered) {
        childCoarse = subMod(coarse, table.coarseResidue[e], coarse_.modulus);
        childFine = fine_.modulus ? subMod(fine, table.fineResidue[e], fine_.modulus) : 0;
      }
      mpn_sub_n(child, remainder, table.sumAt(e), limbs_);
      if (filtered && !passesFilters(plan, childCoarse, childFine)) {
        noteReject(level + 1, child, counters);
        continue;
      }
      if (lastLevel) {
        counters.leaves++;
        if (bottomAccepts(child, bottomValue)) return true;
      } else {
        if (dfs(level + 1, child, childCoarse, childFine, counters, filtered, bottomValue, stop)) return true;
        if (stop != nullptr && stop->load(std::memory_order_relaxed)) return false;
      }
    }
    return false;
  }

  const BottomBitmap& bitmap_;
  const vector<SubsetTable>& tables_;
  const vector<DoubleInfo>& doubles_;
  const ResidueSystem& coarse_;
  const ResidueSystem& fine_;
  const Options& options_;
  int limbs_ = 0;
  mp_limb_t cofactorLimbs_[kMaxLimbs];
  u64 cofactorInverse64_ = 0;
  mpz_class bottomCeiling_;
  vector<LevelPlan> plans_;
  vector<CyclicSet> coarseStorage_;
  vector<CyclicSet> fineStorage_;
  vector<const CyclicSet*> coarseChain_;
  vector<const CyclicSet*> fineChain_;
  vector<bool> levelDependsOnDoubles_;
  vector<u32> doubleSlot_;
  vector<vector<u64>> doubleTermResidue_;
  vector<vector<bool>> doubleAffects_;

  bool assignmentHasEmptyLevel(const u64* residues, size_t assignment) const {
    int levels = static_cast<int>(tables_.size());
    for (int level = 0; level < levels; ++level) {
      if (!levelDependsOnDoubles_[level]) continue;
      const SubsetTable& table = tables_[level];
      u64 cls = residues[level];
      u32 signature = 0;
      for (size_t d = 0; d < doubles_.size(); ++d) {
        if (!((assignment >> d) & 1)) continue;
        if (doubles_[d].ownerLevel == level) signature |= doubleSlot_[d];
        if (doubleAffects_[d][level]) cls = subMod(cls, doubleTermResidue_[d][level], table.power);
      }
      size_t key = table.bucketKey(cls, signature);
      if (table.bucketStart[key] == table.bucketStart[key + 1]) return true;
    }
    return false;
  }
};

static ResidueSystem makeResidueSystem(const vector<int>& exponents, const Instance& instance,
                                       const BottomBitmap& bitmap, const Options& options) {
  int threads = options.threads;
  ResidueSystem system;
  system.modulus = modulusFromExponents(exponents, options.bottomLimit);
  mpz_class modulus(static_cast<unsigned long>(system.modulus));
  mpz_class inverse;
  require(mpz_invert(inverse.get_mpz_t(), instance.cofactor.get_mpz_t(), modulus.get_mpz_t()) != 0,
          "cofactor not invertible modulo filter modulus");
  system.cofactorInverse = inverse.get_ui();
  system.bottom = foldBitmap(bitmap, system.modulus, threads);
  return system;
}

static vector<DoubleInfo> findDoubles(const Instance& instance) {
  vector<DoubleInfo> doubles;
  int levels = static_cast<int>(instance.searchGroups.size());
  for (int owner = 0; owner < levels; ++owner) {
    const PrimeGroup& group = instance.searchGroups[owner];
    for (size_t position = 0; position < group.members.size(); ++position) {
      int number = group.members[position];
      DoubleInfo info;
      info.number = number;
      info.ownerLevel = owner;
      info.ownerPosition = static_cast<int>(position);
      for (int level = owner + 1; level < levels; ++level)
        if (number % instance.searchGroups[level].prime == 0) info.affectedLevels.push_back(level);
      if (info.affectedLevels.empty()) continue;
      info.term = instance.lcmAll / number;
      doubles.push_back(info);
    }
  }
  require(doubles.size() <= 12, "too many doubles");
  return doubles;
}

struct StepResult {
  mpq_class delta;
  int sign = 0;
  u64 candidates = 0;
  u64 refuted = 0;
  u64 quickRefuted = 0;
  u64 survivors = 0;
  u64 survivorsRefuted = 0;
  Counters summary;
  u64 nodes = 0;
  u64 leaves = 0;
  u64 filterRejects = 0;
  u64 verifiedRejects = 0;
  double seconds = 0;
  double hardestSeconds = 0;
  double filterSeconds = 0;
  int splitBits = 0;
  int minimumSplitPrime = 0;
  string witnessSplit;
  string witnessBottom = "0";
};

static string joinNumbers(const vector<int>& numbers, const char* separator = " ") {
  string out;
  for (size_t i = 0; i < numbers.size(); ++i) {
    if (i) out += separator;
    out += std::to_string(numbers[i]);
  }
  return out;
}

class RefutationDump {
 public:
  RefutationDump(const Options& options, const Instance& instance, const vector<DoubleInfo>& doubles)
      : options_(options), instance_(instance) {
    vector<int> searchPrimes;
    for (const PrimeGroup& group : instance.searchGroups) searchPrimes.push_back(group.prime);
    vector<int> doubleNumbers;
    for (const DoubleInfo& info : doubles) doubleNumbers.push_back(info.number);
    searchText_ = joinNumbers(searchPrimes, ", ");
    doublesText_ = joinNumbers(doubleNumbers, ", ");
  }

  bool enabled() const { return !options_.dumpPath.empty() && options_.dumpRate > 0; }

  bool sample(int thread) {
    thread_local std::mt19937_64 generator(987654321ULL + 104729ULL * static_cast<u64>(thread));
    return std::uniform_real_distribution<double>(0.0, 1.0)(generator) < options_.dumpRate;
  }

  void write(const mpz_class& difference, u64 mask, const string& reasons) {
    vector<int> chosen;
    for (int b = 0; b < instance_.splitBits; ++b)
      if ((mask >> b) & 1) chosen.push_back(instance_.splitItems[b]);
    string line = "{\"N\": " + std::to_string(instance_.n) + ", \"bottom_limit\": " +
                  std::to_string(options_.bottomLimit) + ", \"D\": \"" + difference.get_str() + "\", \"W\": \"" +
                  instance_.width.get_str() + "\", \"X\": [" + joinNumbers(chosen, ", ") + "], \"search_primes\": [" +
                  searchText_ + "], \"doubles\": [" + doublesText_ + "], \"reasons\": \"" + reasons + "\"}\n";
#pragma omp critical(refutation_dump)
    {
      FILE* dump = fopen(options_.dumpPath.c_str(), "a");
      require(dump != nullptr, "cannot open dump file");
      fputs(line.c_str(), dump);
      fclose(dump);
    }
  }

 private:
  const Options& options_;
  const Instance& instance_;
  string searchText_;
  string doublesText_;
};

static StepResult solveStep(int n, const mpq_class& bound, BottomBitmap& bitmap, const Options& options) {
  auto start = std::chrono::steady_clock::now();
  StepResult result;
  Instance instance = buildInstance(n, bound, options);
  bitmap.syncTo(instance.smoothLcm, instance.smoothMembers, options.threads);
  double bitmapSeconds = secondsSince(start);
  ResidueSystem coarse = makeResidueSystem(options.coarseExponents, instance, bitmap, options);
  ResidueSystem fine;
  if (options.useFineFilter) fine = makeResidueSystem(options.fineExponents, instance, bitmap, options);
  vector<DoubleInfo> doubles = findDoubles(instance);
  vector<SubsetTable> tables;
  for (size_t level = 0; level < instance.searchGroups.size(); ++level)
    tables.push_back(buildSubsetTable(instance.searchGroups[level], instance, doubles, static_cast<int>(level), coarse, fine));
  double tableSeconds = secondsSince(start);
  Searcher searcher(instance, bitmap, tables, doubles, coarse, fine, options);
  RefutationDump dump(options, instance, doubles);
  vector<u64> levelModuli;
  for (const SubsetTable& table : tables) levelModuli.push_back(table.power);
  SplitEnumerator enumerator(instance, levelModuli, std::max(1, options.threads));
  double halvesSeconds = secondsSince(start);

  int threads = std::max(1, options.threads);
  int limbs = instance.limbs;
  vector<mp_limb_t> itemLimbs(static_cast<size_t>(instance.splitBits) * limbs);
  for (int b = 0; b < instance.splitBits; ++b)
    toLimbs(instance.lcmAll / instance.splitItems[b], itemLimbs.data() + static_cast<size_t>(b) * limbs, limbs);
  vector<vector<Candidate>> survivorsByThread(threads);
  vector<u64> candidatesByThread(threads, 0), quickByThread(threads, 0);
  vector<mpz_class> splitScratch(threads), remainderScratch(threads);
  vector<vector<mp_limb_t>> limbScratch(threads, vector<mp_limb_t>(limbs));
  const size_t survivorCap = 50000000;
  auto remainderOf = [&](int thread, const mpz_class& difference, u64 mask) -> const mpz_class& {
    mp_limb_t* sum = limbScratch[thread].data();
    std::fill(sum, sum + limbs, 0);
    for (u64 bits = mask; bits != 0; bits &= bits - 1) {
      int b = __builtin_ctzll(bits);
      mp_limb_t carry = mpn_add_n(sum, sum, itemLimbs.data() + static_cast<size_t>(b) * limbs, limbs);
      require(carry == 0, "split sum overflow");
    }
    mpz_import(splitScratch[thread].get_mpz_t(), limbs, -1, sizeof(mp_limb_t), 0, 0, sum);
    mpz_class& remainder = remainderScratch[thread];
    mpz_add(remainder.get_mpz_t(), instance.lcmAll.get_mpz_t(), difference.get_mpz_t());
    mpz_sub(remainder.get_mpz_t(), remainder.get_mpz_t(), splitScratch[thread].get_mpz_t());
    return remainder;
  };
  auto keepSurvivor = [&](int thread, const mpz_class& difference, u64 mask) {
    Candidate candidate;
    candidate.difference = difference;
    candidate.magnitude = abs(difference);
    candidate.splitMask = mask;
    survivorsByThread[thread].push_back(candidate);
    require(survivorsByThread[thread].size() <= survivorCap, "too many surviving candidates");
  };
  if (enumerator.exhaustive()) {
    enumerator.forEach(instance.width, threads, [&](int thread, const mpz_class& difference, u64 mask) {
      candidatesByThread[thread]++;
      const mpz_class& remainder = remainderOf(thread, difference, mask);
      bool dumpThis = dump.enabled() && dump.sample(thread);
      string reasons;
      if (searcher.quickRefutes(remainder, dumpThis ? &reasons : nullptr)) {
        quickByThread[thread]++;
        if (dumpThis) dump.write(difference, mask, reasons);
        return;
      }
      keepSurvivor(thread, difference, mask);
    });
  } else {
    int levelCount = static_cast<int>(tables.size());
    vector<vector<char>> fixedAllows(levelCount);
    vector<std::pair<double, int>> selectivity;
    for (int level = 0; level < levelCount; ++level) {
      if (searcher.levelDependsOnDoubles(level)) continue;
      const SubsetTable& table = tables[level];
      fixedAllows[level].assign(table.power, 0);
      u64 allowed = 0;
      for (u64 cls = 0; cls < table.power; ++cls) {
        size_t key = table.bucketKey(cls, 0);
        fixedAllows[level][cls] = table.bucketStart[key] != table.bucketStart[key + 1];
        allowed += fixedAllows[level][cls];
      }
      selectivity.push_back({double(allowed) / double(table.power), level});
    }
    std::sort(selectivity.begin(), selectivity.end());
    vector<int> fixedOrder;
    for (const auto& entry : selectivity) fixedOrder.push_back(entry.second);
    struct alignas(64) PaddedCount {
      u64 value = 0;
    };
    vector<PaddedCount> fixedRefutedByThread(threads);
    enumerator.forEachPair(instance.width, threads, [&](int thread, size_t i, size_t j, int window) {
      const uint16_t* leftWrap = enumerator.leftWrap(i);
      const uint16_t* rightWrap = enumerator.rightWrap(j);
      const uint16_t* windowWrap = enumerator.windowWrap(window);
      for (int level : fixedOrder) {
        u64 modulus = levelModuli[level];
        u64 cls = static_cast<u64>(leftWrap[level]) + rightWrap[level] + windowWrap[level];
        while (cls >= modulus) cls -= modulus;
        if (!fixedAllows[level][cls]) {
          fixedRefutedByThread[thread].value++;
          if (dump.enabled() && dump.sample(thread))
            dump.write(enumerator.differenceOf(i, j, window), enumerator.maskOf(i, j), "F");
          return;
        }
      }
      candidatesByThread[thread]++;
      bool dumpThis = dump.enabled() && dump.sample(thread);
      u64 residues[64];
      for (int level = 0; level < levelCount; ++level)
        residues[level] = (static_cast<u64>(leftWrap[level]) + rightWrap[level] + windowWrap[level]) % levelModuli[level];
      string reasons;
      mpz_class difference = enumerator.differenceOf(i, j, window);
      u64 mask = enumerator.maskOf(i, j);
      const mpz_class& remainder = remainderOf(thread, difference, mask);
      for (int level = 0; level < levelCount; ++level)
        require(residues[level] == mpz_fdiv_ui(remainder.get_mpz_t(), levelModuli[level]),
                "wrap residues disagree with the exact remainder");
      if (searcher.quickRefutes(remainder, dumpThis ? &reasons : nullptr)) {
        quickByThread[thread]++;
        if (dumpThis) dump.write(difference, mask, reasons);
        return;
      }
      keepSurvivor(thread, difference, mask);
    });
    for (int t = 0; t < threads; ++t) {
      candidatesByThread[t] += fixedRefutedByThread[t].value;
      quickByThread[t] += fixedRefutedByThread[t].value;
    }
  }
  vector<Candidate> survivors;
  for (int t = 0; t < threads; ++t) {
    result.candidates += candidatesByThread[t];
    result.quickRefuted += quickByThread[t];
    for (Candidate& candidate : survivorsByThread[t]) survivors.push_back(std::move(candidate));
    vector<Candidate>().swap(survivorsByThread[t]);
  }
  std::sort(survivors.begin(), survivors.end(), [](const Candidate& a, const Candidate& b) {
    int byMagnitude = cmp(a.magnitude, b.magnitude);
    if (byMagnitude != 0) return byMagnitude < 0;
    if (a.difference != b.difference) return a.difference < b.difference;
    return a.splitMask < b.splitMask;
  });
  result.survivors = survivors.size();
  double mitmSeconds = secondsSince(start);
  result.splitBits = instance.splitBits;
  result.minimumSplitPrime = instance.splitGroups.empty() ? 0 : instance.splitGroups.back().prime;
  if (options.verbose) {
    vector<int> searchPrimes;
    for (const PrimeGroup& group : instance.searchGroups) searchPrimes.push_back(group.prime);
    fprintf(stderr,
            "N=%d log2W=%.1f splitBits=%d minSplit=%d log2(P/2W)=%.1f expected=%.3g candidates=%llu quick=%llu "
            "survivors=%llu doubles=%zu searchPrimes=[%s] bitmapBits=%llu coarseDensity=%.4f fineDensity=%.4f "
            "t_bitmap=%.1f t_tables=%.1f t_halves=%.1f t_phase1=%.1f\n",
            n, log2Of(instance.width), instance.splitBits, result.minimumSplitPrime,
            log2Of(instance.splitModulus) - log2Of(2 * instance.width), std::exp2(instance.log2ExpectedCandidates),
            (unsigned long long)result.candidates, (unsigned long long)result.quickRefuted,
            (unsigned long long)result.survivors, doubles.size(), joinNumbers(searchPrimes).c_str(),
            (unsigned long long)bitmap.total, double(coarse.bottom.population) / double(coarse.modulus),
            fine.modulus ? double(fine.bottom.population) / double(fine.modulus) : -1.0, bitmapSeconds, tableSeconds,
            halvesSeconds, mitmSeconds);
  }
  SharedCounters shared;
  bool found = false;
  mpz_class answer;
  for (const Candidate& candidate : survivors) {
    const mpz_class remainder = remainderOf(0, candidate.difference, candidate.splitMask);
    auto candidateStart = std::chrono::steady_clock::now();
    u64 nodesBefore = shared.nodes.load();
    SolutionRecord record;
    bool realizable = searcher.searchRemainder(remainder, shared, record);
    double candidateSeconds = secondsSince(candidateStart);
    result.hardestSeconds = std::max(result.hardestSeconds, candidateSeconds);
    if (options.verbose && candidateSeconds > 5.0)
      fprintf(stderr, "  N=%d candidate |D|~2^%.3f sign=%d seconds=%.1f nodes=%llu realizable=%d\n", n,
              log2Of(candidate.magnitude), sgn(candidate.difference), candidateSeconds,
              (unsigned long long)(shared.nodes.load() - nodesBefore), realizable ? 1 : 0);
    if (!realizable && options.checkRefutationsUnfiltered) {
      Options plainOptions = options;
      plainOptions.useFilters = false;
      Searcher plain(instance, bitmap, tables, doubles, coarse, fine, plainOptions);
      SharedCounters plainShared;
      SolutionRecord plainRecord;
      if (plain.searchRemainder(remainder, plainShared, plainRecord)) fail("unfiltered search realizes a refuted candidate");
    }
    if (!realizable && dump.enabled() && dump.sample(0)) dump.write(candidate.difference, candidate.splitMask, searcher.lastReasons);
    if (realizable) {
      found = true;
      answer = candidate.magnitude;
      result.sign = sgn(candidate.difference);
      vector<int> splitChosen;
      for (int b = 0; b < instance.splitBits; ++b)
        if ((candidate.splitMask >> b) & 1) splitChosen.push_back(instance.splitItems[b]);
      result.witnessSplit = joinNumbers(splitChosen);
      result.witnessBottom = std::to_string(record.bottomValue);
      break;
    }
    result.survivorsRefuted++;
  }
  require(found, "no candidate up to the bound is realizable: bound is wrong or the search is broken");
  vector<u64> belowByThread(threads, 0);
  if (enumerator.exhaustive())
    enumerator.forEach(answer - 1, threads, [&](int thread, const mpz_class&, u64) { belowByThread[thread]++; });
  else
    belowByThread[0] = enumerator.countPairs(answer - 1, threads);
  for (int t = 0; t < threads; ++t) result.refuted += belowByThread[t];
  result.delta = mpq_class(answer, instance.lcmAll);
  result.delta.canonicalize();
  result.summary = searcher.summary;
  result.filterSeconds = searcher.filterSeconds;
  result.nodes = shared.nodes.load();
  result.leaves = shared.leaves.load();
  result.filterRejects = shared.filterRejects.load();
  result.verifiedRejects = shared.verifiedRejects.load();
  result.seconds = secondsSince(start);
  return result;
}

static vector<int> parseExponents(const string& text) {
  vector<int> exponents;
  size_t position = 0;
  while (position <= text.size()) {
    size_t comma = text.find(',', position);
    if (comma == string::npos) comma = text.size();
    exponents.push_back(std::stoi(text.substr(position, comma - position)));
    position = comma + 1;
  }
  require(exponents.size() == 5, "exponents need five entries for 2,3,5,7,11");
  return exponents;
}

static Options parseOptions(int argc, char** argv) {
  Options options;
  for (int i = 1; i < argc; ++i) {
    string key = argv[i];
    auto value = [&]() -> string {
      require(i + 1 < argc, "missing value for " + key);
      return argv[++i];
    };
    if (key == "--from") options.firstN = std::stoi(value());
    else if (key == "--to") options.lastN = std::stoi(value());
    else if (key == "--bound") options.boundText = value();
    else if (key == "--threads") options.threads = std::stoi(value());
    else if (key == "--split-bits") options.splitBitCap = std::stoi(value());
    else if (key == "--goal") options.candidateGoal = std::stod(value());
    else if (key == "--margin") options.residueMargin = std::stod(value());
    else if (key == "--coarse") options.coarseExponents = parseExponents(value());
    else if (key == "--fine") options.fineExponents = parseExponents(value());
    else if (key == "--no-fine") options.useFineFilter = false;
    else if (key == "--no-filters") options.useFilters = false;
    else if (key == "--verify-rate") options.verifyRate = std::stod(value());
    else if (key == "--check-refutations") options.checkRefutationsUnfiltered = true;
    else if (key == "--frontier") options.frontierTarget = std::stoul(value());
    else if (key == "--out") options.outPath = value();
    else if (key == "--verbose") options.verbose = true;
    else if (key == "--bottom-limit") options.bottomLimit = std::stoi(value());
    else if (key == "--dump-refuted") options.dumpPath = value();
    else if (key == "--dump-rate") options.dumpRate = std::stod(value());
    else fail("unknown option " + key);
  }
  require(options.firstN >= 1, "--from is required");
  if (options.lastN < options.firstN) options.lastN = options.firstN;
  require(!options.boundText.empty(), "--bound is required");
  return options;
}

int main(int argc, char** argv) {
  Options options = parseOptions(argc, argv);
  mpq_class bound(options.boundText);
  bound.canonicalize();
  BottomBitmap bitmap;
  for (int n = options.firstN; n <= options.lastN; ++n) {
    StepResult step = solveStep(n, bound, bitmap, options);
    const Counters& s = step.summary;
    string line = "{\"N\": " + std::to_string(n) + ", \"delta\": \"" + step.delta.get_str() + "\", \"side\": \"" +
                  (step.sign > 0 ? "+" : "-") + "\", \"candidates\": " + std::to_string(step.candidates) +
                  ", \"refuted\": " + std::to_string(step.refuted) +
                  ", \"quick_refuted\": " + std::to_string(step.quickRefuted) +
                  ", \"survivors\": " + std::to_string(step.survivors) +
                  ", \"survivors_refuted\": " + std::to_string(step.survivorsRefuted) +
                  ", \"empty_class\": " + std::to_string(s.emptyRejects) +
                  ", \"out_of_bounds\": " + std::to_string(s.boundRejects) +
                  ", \"root_filter\": " + std::to_string(s.rootRejects) +
                  ", \"deep_searches\": " + std::to_string(s.deepSearches) +
                  ", \"split_bits\": " + std::to_string(step.splitBits) +
                  ", \"min_split_prime\": " + std::to_string(step.minimumSplitPrime) +
                  ", \"nodes\": " + std::to_string(step.nodes) + ", \"leaves\": " + std::to_string(step.leaves) +
                  ", \"filter_rejects\": " + std::to_string(step.filterRejects) +
                  ", \"verified_rejects\": " + std::to_string(step.verifiedRejects) +
                  ", \"filter_seconds\": " + std::to_string(step.filterSeconds) +
                  ", \"hardest_candidate_seconds\": " + std::to_string(step.hardestSeconds) +
                  ", \"seconds\": " + std::to_string(step.seconds) + ", \"witness_split\": \"" + step.witnessSplit +
                  "\", \"witness_bottom_value\": " + step.witnessBottom + "}";
    printf("%s\n", line.c_str());
    fflush(stdout);
    if (!options.outPath.empty()) {
      FILE* out = fopen(options.outPath.c_str(), "a");
      require(out != nullptr, "cannot open output file");
      fprintf(out, "%s\n", line.c_str());
      fclose(out);
    }
    require(step.delta <= bound, "delta exceeds the bound");
    bound = step.delta;
  }
  return 0;
}
