#include <gmp.h>
#include <sys/mman.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

using u32 = std::uint32_t;
using u64 = std::uint64_t;
using u128 = unsigned __int128;
using Clock = std::chrono::steady_clock;
using GoodEvent = std::pair<u64, u32>;

#ifndef BROKEN_VARIANT
#define BROKEN_VARIANT 0
#endif

[[noreturn]] void fail(const std::string& message) {
  std::fprintf(stderr, "error: %s\n", message.c_str());
  std::exit(2);
}

double secondsSince(Clock::time_point start) {
  return std::chrono::duration<double>(Clock::now() - start).count();
}

int bitLength(u64 value) { return value == 0 ? 0 : 64 - __builtin_clzll(value); }

u64 addMod(u64 x, u64 y, u64 modulus) {
  const u64 sum = x + y;
  return sum >= modulus ? sum - modulus : sum;
}

struct Settings {
  int n = 0;
  int threads = 1;
  int split = -1;
  long long maskBound = 47;
  long long csrBound = 8192;
  int filterExtraBits = 4;
  int guardExtraBits = 5;
  std::string outPath;
};

Settings parseSettings(int argc, char** argv) {
  Settings settings;
  for (int k = 1; k < argc; ++k) {
    const std::string option = argv[k];
    if (k + 1 >= argc) fail("missing value for " + option);
    const char* value = argv[++k];
    if (option == "--n") {
      settings.n = std::atoi(value);
    } else if (option == "--threads") {
      settings.threads = std::atoi(value);
    } else if (option == "--split") {
      settings.split = std::atoi(value);
    } else if (option == "--mask-bound") {
      settings.maskBound = std::atoll(value);
    } else if (option == "--csr-bound") {
      settings.csrBound = std::atoll(value);
    } else if (option == "--filter-bits") {
      settings.filterExtraBits = std::atoi(value);
    } else if (option == "--guard-bits") {
      settings.guardExtraBits = std::atoi(value);
    } else if (option == "--out") {
      settings.outPath = value;
    } else {
      fail("unknown option " + option);
    }
  }
  if (settings.n < 1 || settings.n > 40) fail("--n must be in [1, 40]");
  if (settings.threads < 1 || settings.threads > 256) fail("--threads must be in [1, 256]");
  if (settings.filterExtraBits < 1 || settings.filterExtraBits > 8) fail("--filter-bits must be in [1, 8]");
  if (settings.guardExtraBits < 1 || settings.guardExtraBits > 8) fail("--guard-bits must be in [1, 8]");
  return settings;
}

std::vector<u32> primesUpTo(u64 limit) {
  std::vector<u32> primes;
  if (limit < 2) return primes;
  primes.push_back(2);
  const u64 half = (limit - 1) / 2;
  std::vector<u64> composite((half >> 6) + 1, 0);
  for (u64 k = 1; k <= half; ++k) {
    if ((composite[k >> 6] >> (k & 63)) & 1) continue;
    const u64 p = 2 * k + 1;
    primes.push_back(static_cast<u32>(p));
    if (p * p > limit) continue;
    for (u64 m = (p * p - 1) / 2; m <= half; m += p) composite[m >> 6] |= 1ULL << (m & 63);
  }
  return primes;
}

struct Problem {
  int n = 0;
  int lowCount = 0;
  int highCount = 0;
  std::vector<__mpz_struct> factorials;
  u64 bound5 = 0;
  u64 primeLimit = 0;
  std::vector<u32> maskPrimes;
  std::vector<u32> csrPrimes;
  std::vector<u32> mitmPrimes;
  std::vector<u64> lowSums;
  std::string bound5Text;
};

void buildProblem(const Settings& settings, Problem& problem) {
  const int n = settings.n;
  problem.n = n;
  problem.lowCount = settings.split >= 0 ? settings.split : (n - 1) / 2;
  if (problem.lowCount > n - 1) fail("--split larger than n-1");
  if (problem.lowCount > 20) fail("--split must be at most 20");
  problem.highCount = n - 1 - problem.lowCount;
  if (problem.highCount > 31) fail("high part too large");
  problem.factorials.resize(n + 1);
  for (int k = 0; k <= n; ++k) mpz_init(&problem.factorials[k]);
  mpz_set_ui(&problem.factorials[0], 1);
  for (int k = 1; k <= n; ++k) mpz_mul_ui(&problem.factorials[k], &problem.factorials[k - 1], k);
  mpz_t total;
  mpz_t root;
  mpz_init_set_ui(total, 0);
  mpz_init(root);
  for (int k = 1; k <= n; ++k) mpz_add(total, total, &problem.factorials[k]);
  mpz_root(root, total, 5);
  mpz_add_ui(root, root, 1);
  if (!mpz_fits_ulong_p(root)) fail("bound does not fit");
  problem.bound5 = mpz_get_ui(root);
  mpz_t check;
  mpz_init(check);
  mpz_pow_ui(check, root, 5);
  if (mpz_cmp(check, total) <= 0) fail("bound check failed");
  mpz_sub_ui(root, root, 1);
  mpz_pow_ui(check, root, 5);
  if (mpz_cmp(check, total) > 0) fail("bound minimality failed");
  mpz_clear(check);
  mpz_clear(total);
  mpz_clear(root);
  problem.bound5Text = std::to_string(problem.bound5);
  problem.primeLimit = std::max<u64>(problem.bound5, 50);
  if (problem.primeLimit >= (1ULL << 31)) fail("prime limit too large");
  const std::vector<u32> primes = primesUpTo(problem.primeLimit);
  for (const u32 p : primes) {
    if (static_cast<long long>(p) <= settings.maskBound) {
      problem.maskPrimes.push_back(p);
    } else if (static_cast<long long>(p) <= settings.csrBound) {
      problem.csrPrimes.push_back(p);
    } else {
      problem.mitmPrimes.push_back(p);
    }
  }
  const int a = problem.lowCount;
  u64 lowFactorials[21];
  u64 running = 1;
  for (int k = 0; k < a; ++k) {
    running *= static_cast<u64>(k + 1);
    lowFactorials[k] = running;
  }
  problem.lowSums.assign(1ULL << a, 0);
  for (int k = 0; k < a; ++k) {
    const u64 len = 1ULL << k;
    for (u64 i = 0; i < len; ++i) problem.lowSums[i + len] = problem.lowSums[i] + lowFactorials[k];
  }
  if (!problem.csrPrimes.empty() && a + bitLength(problem.csrPrimes.back()) > 32) fail("csr packing overflow");
}

std::vector<u64> factorialResidues(int n, u64 modulus) {
  std::vector<u64> residues(n + 1);
  u64 value = 1 % modulus;
  residues[0] = value;
  const bool small = modulus < (1ULL << 56);
  for (int k = 1; k <= n; ++k) {
    value = small ? value * static_cast<u64>(k) % modulus
                  : static_cast<u64>((static_cast<u128>(value) * static_cast<u64>(k)) % modulus);
    residues[k] = value;
  }
  return residues;
}

struct SplitResidue {
  u64 modulus = 1;
  int lowBits = 0;
  u64 lowMask = 0;
  std::vector<u64> low;
  std::vector<u64> high;

  void build(const u64* values, int count, u64 constant, u64 mod) {
    if (count > 32) fail("split table too large");
    modulus = mod;
    lowBits = count / 2;
    lowMask = (1ULL << lowBits) - 1;
    low.assign(1ULL << lowBits, 0);
    high.assign(1ULL << (count - lowBits), 0);
    high[0] = constant % mod;
    for (int k = 0; k < lowBits; ++k) {
      const u64 len = 1ULL << k;
      for (u64 i = 0; i < len; ++i) low[i + len] = addMod(low[i], values[k], mod);
    }
    for (int k = 0; k < count - lowBits; ++k) {
      const u64 len = 1ULL << k;
      for (u64 i = 0; i < len; ++i) high[i + len] = addMod(high[i], values[lowBits + k], mod);
    }
  }

  u64 at(u64 index) const { return addMod(low[index & lowMask], high[index >> lowBits], modulus); }
};

class MitmWorker {
 public:
  MitmWorker(const Problem& problem, u64* badBits, int filterExtraBits, int guardExtraBits)
      : problem_(problem), badBits_(badBits), filterExtraBits_(filterExtraBits), guardExtraBits_(guardExtraBits) {
    const int a = problem.lowCount;
    const int b = problem.highCount;
    lowResidues_.resize(1ULL << a);
    candidates_.resize((1ULL << b) + 1);
    sortedTargets_.resize(1ULL << b);
    sortedHigh_.resize(1ULL << b);
    passList_.resize((1ULL << a) + 1);
  }

  void processPrime(u32 p) {
    const int n = problem_.n;
    const int a = problem_.lowCount;
    const int b = problem_.highCount;
    const u64 p2 = static_cast<u64>(p) * p;
    const std::vector<u64> modP = factorialResidues(n, p);
    const std::vector<u64> modP2 = factorialResidues(n, p2);
    const int width = bitLength(p - 1);

    u32* rl = lowResidues_.data();
    rl[0] = 0;
    for (int k = 0; k < a; ++k) {
      const u32 f = static_cast<u32>(modP[k + 1]);
      const u64 len = 1ULL << k;
      for (u64 i = 0; i < len; ++i) {
        const u32 x = rl[i] + f;
        rl[i + len] = x >= p ? x - p : x;
      }
    }

    const int filterBits = a + filterExtraBits_;
    const int filterShift = width > filterBits ? width - filterBits : 0;
    const u64 filterWords = ((static_cast<u64>(p - 1) >> filterShift) >> 6) + 1;
    if (filter_.size() < filterWords) filter_.resize(filterWords);
    u64* filter = filter_.data();
    std::memset(filter, 0, filterWords * sizeof(u64));
    const u64 lowTotal = 1ULL << a;
    for (u64 i = 0; i < lowTotal; ++i) {
      const u32 v = rl[i] >> filterShift;
      filter[v >> 6] |= 1ULL << (v & 63);
    }

    const int baseBits = std::min(b, 11);
    const int outerBits = b - baseBits;
    base_.resize(1ULL << baseBits);
    outer_.resize(1ULL << outerBits);
    u32* base = base_.data();
    u32* outer = outer_.data();
#if BROKEN_VARIANT == 2
    const u32 top = 0;
#else
    const u32 top = static_cast<u32>(modP[n]);
#endif
    base[0] = top == 0 ? 0 : p - top;
    for (int k = 0; k < baseBits; ++k) {
      const u32 g = p - static_cast<u32>(modP[a + 1 + k]);
      const u64 len = 1ULL << k;
      for (u64 i = 0; i < len; ++i) {
        const u32 x = base[i] + g;
        base[i + len] = x >= p ? x - p : x;
      }
    }
    outer[0] = 0;
    for (int k = 0; k < outerBits; ++k) {
      const u32 g = static_cast<u32>(modP[a + 1 + baseBits + k]);
      const u64 len = 1ULL << k;
      for (u64 i = 0; i < len; ++i) {
        const u32 x = outer[i] + g;
        outer[i + len] = x >= p ? x - p : x;
      }
    }

    u64* candidates = candidates_.data();
    u64 candidateCount = 0;
    const u64 baseTotal = 1ULL << baseBits;
    const u64 outerTotal = 1ULL << outerBits;
    for (u64 hi = 0; hi < outerTotal; ++hi) {
      const u32 shift = p - outer[hi];
      const u64 highBase = hi << baseBits;
      for (u64 k = 0; k < baseTotal; ++k) {
        const u32 x = base[k] + shift;
        const u32 t = x >= p ? x - p : x;
        const u32 v = t >> filterShift;
        const u64 bit = (filter[v >> 6] >> (v & 63)) & 1;
        candidates[candidateCount] = (static_cast<u64>(t) << 32) | (highBase | k);
        candidateCount += bit;
      }
    }
    candidateTotal += candidateCount;
    if (candidateCount == 0) return;

    const int bucketBits = bitLength(candidateCount);
    const int bucketShift = width > bucketBits ? width - bucketBits : 0;
    const u64 bucketCount = (static_cast<u64>(p - 1) >> bucketShift) + 1;
    if (bucketStart_.size() < bucketCount + 1) bucketStart_.resize(bucketCount + 1);
    if (bucketCursor_.size() < bucketCount) bucketCursor_.resize(bucketCount);
    u32* start = bucketStart_.data();
    u32* cursor = bucketCursor_.data();
    std::memset(start, 0, (bucketCount + 1) * sizeof(u32));
    for (u64 k = 0; k < candidateCount; ++k) ++start[((candidates[k] >> 32) >> bucketShift) + 1];
    for (u64 k = 1; k <= bucketCount; ++k) start[k] += start[k - 1];
    std::memcpy(cursor, start, bucketCount * sizeof(u32));
    u32* sortedTargets = sortedTargets_.data();
    u32* sortedHigh = sortedHigh_.data();
    for (u64 k = 0; k < candidateCount; ++k) {
      const u32 t = static_cast<u32>(candidates[k] >> 32);
      const u32 position = cursor[t >> bucketShift]++;
      sortedTargets[position] = t;
      sortedHigh[position] = static_cast<u32>(candidates[k]);
    }

    const int guardBits = bucketBits + guardExtraBits_;
    const int guardShift = width > guardBits ? width - guardBits : 0;
    const u64 guardWords = ((static_cast<u64>(p - 1) >> guardShift) >> 6) + 1;
    if (guard_.size() < guardWords) guard_.resize(guardWords);
    u64* guard = guard_.data();
    std::memset(guard, 0, guardWords * sizeof(u64));
    for (u64 k = 0; k < candidateCount; ++k) {
      const u32 v = static_cast<u32>(candidates[k] >> 32) >> guardShift;
      guard[v >> 6] |= 1ULL << (v & 63);
    }

    u32* passList = passList_.data();
    u64 passCount = 0;
    for (u64 i = 0; i < lowTotal; ++i) {
      const u32 v = rl[i] >> guardShift;
      passList[passCount] = static_cast<u32>(i);
      passCount += (guard[v >> 6] >> (v & 63)) & 1;
    }
    if (passCount == 0) return;

    u64 lowP2[32];
    for (int k = 0; k < a; ++k) lowP2[k] = modP2[k + 1];
    u64 highP2[32];
    for (int k = 0; k < b; ++k) highP2[k] = modP2[a + 1 + k];
    lowSquare_.build(lowP2, a, 0, p2);
    highSquare_.build(highP2, b, modP2[n], p2);

    for (u64 q = 0; q < passCount; ++q) {
      const u32 i = passList[q];
      const u32 r = rl[i];
      const u32 bucket = r >> bucketShift;
      const u32 end = start[bucket + 1];
      for (u32 k = start[bucket]; k < end; ++k) {
        if (sortedTargets[k] != r) continue;
        const u64 j = sortedHigh[k];
        const u64 residue = addMod(lowSquare_.at(i), highSquare_.at(j), p2);
        const u64 index = (j << a) | i;
#if BROKEN_VARIANT == 1
        const bool exactlyOnce = true;
#else
        const bool exactlyOnce = residue != 0;
#endif
        if (exactlyOnce) {
          pending_[pendingCount_++] = index;
          if (pendingCount_ == kBatch) flush();
        } else {
          good.emplace_back(index, p);
        }
      }
    }
    flush();
  }

  std::vector<GoodEvent> good;
  u64 badTotal = 0;
  u64 candidateTotal = 0;

 private:
  static constexpr size_t kBatch = 64;

  void flush() {
    for (size_t k = 0; k < pendingCount_; ++k) __builtin_prefetch(&badBits_[pending_[k] >> 6], 1, 0);
    for (size_t k = 0; k < pendingCount_; ++k) {
      const u64 index = pending_[k];
      __atomic_fetch_or(&badBits_[index >> 6], 1ULL << (index & 63), __ATOMIC_RELAXED);
    }
    badTotal += pendingCount_;
    pendingCount_ = 0;
  }

  const Problem& problem_;
  u64* badBits_;
  int filterExtraBits_;
  int guardExtraBits_;
  std::vector<u32> lowResidues_;
  std::vector<u64> filter_;
  std::vector<u32> base_;
  std::vector<u32> outer_;
  std::vector<u64> candidates_;
  std::vector<u32> bucketStart_;
  std::vector<u32> bucketCursor_;
  std::vector<u32> sortedTargets_;
  std::vector<u32> sortedHigh_;
  std::vector<u64> guard_;
  std::vector<u32> passList_;
  u64 pending_[kBatch];
  size_t pendingCount_ = 0;
  SplitResidue lowSquare_;
  SplitResidue highSquare_;
};

struct MaskPrime {
  u32 p = 0;
  u64 p2 = 0;
  size_t bitsStart = 0;
  SplitResidue high;
  u64 inverse = 0;
  u64 divisibleLimit = 0;
};

struct CsrPrime {
  u32 p = 0;
  u64 p2 = 0;
  size_t entryStart = 0;
  size_t offsetStart = 0;
  SplitResidue high;
};

struct BlockTables {
  int words = 1;
  u64 lastMask = ~0ULL;
  std::vector<MaskPrime> maskPrimes;
  std::vector<u64> maskBits;
  std::vector<CsrPrime> csrPrimes;
  std::vector<u32> csrEntries;
  std::vector<u32> csrOffsets;
  u64 maskProduct = 1;
  std::vector<u64> lowModProduct;
  std::vector<unsigned char> cubeTables[5];
};

const u32 kCubeModuli[5] = {7, 9, 13, 19, 37};
const u32 kCubeProduct = 7 * 9 * 13 * 19 * 37;

u64 inverseModTwo64(u64 odd) {
  u64 inverse = odd;
  for (int k = 0; k < 6; ++k) inverse *= 2 - odd * inverse;
  return inverse;
}

std::vector<u64> highResidues(const std::vector<u64>& residues, int a, int b) {
  std::vector<u64> values(b);
  for (int k = 0; k < b; ++k) values[k] = residues[a + 1 + k];
  return values;
}

void buildMaskPrime(const Problem& problem, BlockTables& tables, MaskPrime& mask) {
  const int a = problem.lowCount;
  const int b = problem.highCount;
  const u32 p = mask.p;
  const u64 p2 = mask.p2;
  const std::vector<u64> residues = factorialResidues(problem.n, p2);
  mask.high.build(highResidues(residues, a, b).data(), b, residues[problem.n], p2);
  u64* bits = tables.maskBits.data() + mask.bitsStart;
  const u64 lowTotal = 1ULL << a;
  const size_t words = tables.words;
  for (u64 i = 0; i < lowTotal; ++i) {
    const u64 u = problem.lowSums[i] % p2;
    const u64 exactZero = (p2 - u) % p2;
    const u64 firstClass = exactZero % p;
    for (u64 k = 0; k < p; ++k) {
      const u64 c = firstClass + k * p;
#if BROKEN_VARIANT == 1
      const bool skip = false;
#else
      const bool skip = c == exactZero;
#endif
      if (skip) continue;
      bits[c * words + (i >> 6)] |= 1ULL << (i & 63);
    }
  }
  if (p != 2) {
    mask.inverse = inverseModTwo64(p);
    mask.divisibleLimit = ~0ULL / p;
  }
}

void buildCsrPrime(const Problem& problem, BlockTables& tables, CsrPrime& csr) {
  const int a = problem.lowCount;
  const int b = problem.highCount;
  const u32 p = csr.p;
  const u64 p2 = csr.p2;
  const std::vector<u64> residues = factorialResidues(problem.n, p2);
  csr.high.build(highResidues(residues, a, b).data(), b, residues[problem.n], p2);
  const u64 lowTotal = 1ULL << a;
  std::vector<u64> lowSquare(lowTotal);
  lowSquare[0] = 0;
  for (int k = 0; k < a; ++k) {
    const u64 len = 1ULL << k;
    for (u64 i = 0; i < len; ++i) lowSquare[i + len] = addMod(lowSquare[i], residues[k + 1], p2);
  }
  u32* offsets = tables.csrOffsets.data() + csr.offsetStart;
  u32* entries = tables.csrEntries.data() + csr.entryStart;
  std::memset(offsets, 0, (p + 1) * sizeof(u32));
  for (u64 i = 0; i < lowTotal; ++i) ++offsets[lowSquare[i] % p + 1];
  for (u32 c = 1; c <= p; ++c) offsets[c] += offsets[c - 1];
  std::vector<u32> cursor(offsets, offsets + p);
  for (u64 i = 0; i < lowTotal; ++i) {
    const u32 cls = static_cast<u32>(lowSquare[i] % p);
    const u32 quotient = static_cast<u32>(lowSquare[i] / p);
    entries[cursor[cls]++] = (quotient << a) | static_cast<u32>(i);
  }
}

void buildBlockTables(const Problem& problem, int threads, BlockTables& tables) {
  const int a = problem.lowCount;
  tables.words = a >= 6 ? 1 << (a - 6) : 1;
  tables.lastMask = a >= 6 ? ~0ULL : ((1ULL << (1u << a)) - 1);
  size_t bitsCursor = 0;
  for (const u32 p : problem.maskPrimes) {
    MaskPrime mask;
    mask.p = p;
    mask.p2 = static_cast<u64>(p) * p;
    mask.bitsStart = bitsCursor;
    bitsCursor += mask.p2 * tables.words;
    tables.maskPrimes.push_back(std::move(mask));
  }
  tables.maskBits.assign(bitsCursor, 0);
  size_t entryCursor = 0;
  size_t offsetCursor = 0;
  for (const u32 p : problem.csrPrimes) {
    CsrPrime csr;
    csr.p = p;
    csr.p2 = static_cast<u64>(p) * p;
    csr.entryStart = entryCursor;
    csr.offsetStart = offsetCursor;
    entryCursor += 1ULL << a;
    offsetCursor += p + 1;
    tables.csrPrimes.push_back(std::move(csr));
  }
  tables.csrEntries.assign(entryCursor, 0);
  tables.csrOffsets.assign(offsetCursor, 0);
  std::atomic<size_t> next{0};
  const size_t maskCount = tables.maskPrimes.size();
  const size_t total = maskCount + tables.csrPrimes.size();
  std::vector<std::thread> pool;
  for (int t = 0; t < threads; ++t) {
    pool.emplace_back([&]() {
      for (size_t k = next++; k < total; k = next++) {
        if (k < maskCount) {
          buildMaskPrime(problem, tables, tables.maskPrimes[k]);
        } else {
          buildCsrPrime(problem, tables, tables.csrPrimes[k - maskCount]);
        }
      }
    });
  }
  for (std::thread& worker : pool) worker.join();
  u128 product = 1;
  for (const u32 p : problem.maskPrimes) {
    product *= p;
    if (product >= (static_cast<u128>(1) << 62)) fail("mask prime product too large");
  }
  tables.maskProduct = static_cast<u64>(product);
  tables.lowModProduct.resize(problem.lowSums.size());
  for (size_t i = 0; i < problem.lowSums.size(); ++i) {
    tables.lowModProduct[i] = problem.lowSums[i] % tables.maskProduct;
  }
  for (int k = 0; k < 5; ++k) {
    const u32 modulus = kCubeModuli[k];
    tables.cubeTables[k].assign(modulus, 0);
    for (u32 y = 0; y < modulus; ++y) tables.cubeTables[k][(y * y % modulus) * y % modulus] = 1;
  }
}

struct Hit {
  std::string value;
  u64 high = 0;
  u64 low = 0;
};

class BlockWorker {
 public:
  BlockWorker(const Problem& problem, const BlockTables& tables, const u64* badBits,
              const std::vector<GoodEvent>& globalGood)
      : problem_(problem), tables_(tables), badBits_(badBits), globalGood_(globalGood) {
    row_.resize(tables.words);
    mpz_init(highValue_);
    mpz_init(value_);
    mpz_init(root_);
  }

  ~BlockWorker() {
    mpz_clear(highValue_);
    mpz_clear(value_);
    mpz_clear(root_);
  }

  void processBlock(u64 j) {
    const int a = problem_.lowCount;
    const int words = tables_.words;
    u64* row = row_.data();
    if (a >= 6) {
      std::memcpy(row, badBits_ + j * static_cast<u64>(words), words * sizeof(u64));
    } else {
      const u64 bitIndex = j << a;
      row[0] = (badBits_[bitIndex >> 6] >> (bitIndex & 63)) & tables_.lastMask;
    }
    for (const MaskPrime& mask : tables_.maskPrimes) {
      const u64 c = mask.high.at(j);
      const u64* bits = tables_.maskBits.data() + mask.bitsStart + c * words;
      for (int w = 0; w < words; ++w) row[w] |= bits[w];
    }
    localGood_.clear();
    const u32 lowMask = static_cast<u32>((1ULL << a) - 1);
    for (const CsrPrime& csr : tables_.csrPrimes) {
      const u32 p = csr.p;
      const u64 c2 = csr.high.at(j);
      const u32 rHigh = static_cast<u32>(c2 % p);
      const u32 qHigh = static_cast<u32>(c2 / p);
      const u32 cls = rHigh == 0 ? 0 : p - rHigh;
#if BROKEN_VARIANT == 3
      const u32 carry = 0;
#else
      const u32 carry = rHigh == 0 ? 0 : 1;
#endif
      const u32 sum = (qHigh + carry) % p;
      const u32 zeroQuotient = sum == 0 ? 0 : p - sum;
      const u32* offsets = tables_.csrOffsets.data() + csr.offsetStart;
      const u32* entries = tables_.csrEntries.data() + csr.entryStart;
      const u32 end = offsets[cls + 1];
      for (u32 k = offsets[cls]; k < end; ++k) {
        const u32 entry = entries[k];
        const u32 i = entry & lowMask;
        const u32 quotient = entry >> a;
#if BROKEN_VARIANT == 1
        const bool exactlyOnce = true;
#else
        const bool exactlyOnce = quotient != zeroQuotient;
#endif
        if (exactlyOnce) {
          row[i >> 6] |= 1ULL << (i & 63);
        } else {
          localGood_.emplace_back(i, p);
        }
      }
    }
    std::sort(localGood_.begin(), localGood_.end());

    const u64 blockFirst = j << a;
    const u64 blockEnd = (j + 1) << a;
    auto globalIt = std::lower_bound(globalGood_.begin(), globalGood_.end(), GoodEvent(blockFirst, 0));
    size_t localPos = 0;
    bool highReady = false;
    u64 highModProduct = 0;
    for (int w = 0; w < words; ++w) {
      const u64 validMask = a >= 6 ? ~0ULL : tables_.lastMask;
      u64 alive = ~row[w] & validMask;
      survivors += static_cast<u64>(__builtin_popcountll(alive));
      while (alive != 0) {
        const u32 i = static_cast<u32>(w * 64 + __builtin_ctzll(alive));
        alive &= alive - 1;
        if (!highReady) {
          computeHigh(j);
          highModProduct = mpz_fdiv_ui(highValue_, tables_.maskProduct);
          highReady = true;
        }
        while (localPos < localGood_.size() && localGood_[localPos].first < i) ++localPos;
        const u64 index = blockFirst | i;
        while (globalIt != globalGood_.end() && globalIt->first < index) ++globalIt;
        testSurvivor(j, i, highModProduct, localPos, globalIt, blockEnd);
      }
    }
  }

  u64 survivors = 0;
  std::vector<Hit> hits;

 private:
  void computeHigh(u64 j) {
    const int a = problem_.lowCount;
    mpz_set(highValue_, &problem_.factorials[problem_.n]);
    for (int k = 0; k < problem_.highCount; ++k) {
      if ((j >> k) & 1) mpz_add(highValue_, highValue_, &problem_.factorials[a + 1 + k]);
    }
  }

  void divideOut(u32 p) {
    while (mpz_divisible_ui_p(value_, p)) mpz_divexact_ui(value_, value_, p);
  }

  bool isPerfectCube() {
    const u32 residue = static_cast<u32>(mpz_fdiv_ui(value_, kCubeProduct));
    for (int k = 0; k < 5; ++k) {
      if (!tables_.cubeTables[k][residue % kCubeModuli[k]]) return false;
    }
    return mpz_root(root_, value_, 3) != 0;
  }

  void testSurvivor(u64 j, u32 i, u64 highModProduct, size_t localPos,
                    std::vector<GoodEvent>::const_iterator globalIt, u64 blockEnd) {
    mpz_add_ui(value_, highValue_, problem_.lowSums[i]);
    u64 smallResidue = highModProduct + tables_.lowModProduct[i];
    if (smallResidue >= tables_.maskProduct) smallResidue -= tables_.maskProduct;
    for (const MaskPrime& mask : tables_.maskPrimes) {
      const bool divisible = mask.p == 2 ? (smallResidue & 1) == 0
                                         : smallResidue * mask.inverse <= mask.divisibleLimit;
      if (divisible) divideOut(mask.p);
    }
    for (size_t k = localPos; k < localGood_.size() && localGood_[k].first == i; ++k) {
      divideOut(localGood_[k].second);
    }
    const u64 index = (j << problem_.lowCount) | i;
    for (auto it = globalIt; it != globalGood_.end() && it->first == index && it->first < blockEnd; ++it) {
      divideOut(it->second);
    }
    const bool powerful = mpz_cmp_ui(value_, 1) == 0 || mpz_perfect_square_p(value_) != 0 || isPerfectCube();
    if (!powerful) return;
    Hit hit;
    mpz_add_ui(value_, highValue_, problem_.lowSums[i]);
    char* text = mpz_get_str(nullptr, 10, value_);
    hit.value = text;
    std::free(text);
    hit.high = j;
    hit.low = i;
    hits.push_back(std::move(hit));
  }

  const Problem& problem_;
  const BlockTables& tables_;
  const u64* badBits_;
  const std::vector<GoodEvent>& globalGood_;
  std::vector<u64> row_;
  std::vector<std::pair<u32, u32>> localGood_;
  mpz_t highValue_;
  mpz_t value_;
  mpz_t root_;
};

std::string indexSet(const Problem& problem, const Hit& hit) {
  std::string text = "{";
  bool first = true;
  auto append = [&](int k) {
    if (!first) text += ",";
    text += std::to_string(k);
    first = false;
  };
  for (int k = 0; k < problem.lowCount; ++k) {
    if ((hit.low >> k) & 1) append(k + 1);
  }
  for (int k = 0; k < problem.highCount; ++k) {
    if ((hit.high >> k) & 1) append(problem.lowCount + 1 + k);
  }
  append(problem.n);
  return text + "}";
}

bool numericLess(const std::string& x, const std::string& y) {
  if (x.size() != y.size()) return x.size() < y.size();
  return x < y;
}

}

int main(int argc, char** argv) {
  const Settings settings = parseSettings(argc, argv);
  const Clock::time_point started = Clock::now();
  Problem problem;
  buildProblem(settings, problem);
  const int a = problem.lowCount;
  const int b = problem.highCount;
  const u64 totalSums = 1ULL << (problem.n - 1);
  std::fprintf(stderr, "N=%d B=%s P=%" PRIu64 " split=%d+%d mask=%zu csr=%zu mitm=%zu\n", problem.n,
               problem.bound5Text.c_str(), problem.primeLimit, a, b, problem.maskPrimes.size(),
               problem.csrPrimes.size(), problem.mitmPrimes.size());

  const u64 badWords = (totalSums + 63) / 64;
  const size_t badBytes = badWords * sizeof(u64);
  void* badMemory = mmap(nullptr, badBytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (badMemory == MAP_FAILED) fail("bitmap allocation failed");
  madvise(badMemory, badBytes, MADV_HUGEPAGE);
  u64* badBits = static_cast<u64*>(badMemory);

  const Clock::time_point mitmStart = Clock::now();
  std::vector<GoodEvent> globalGood;
  u64 mitmBad = 0;
  u64 mitmCandidates = 0;
  {
    std::atomic<size_t> next{0};
    std::atomic<size_t> done{0};
    const size_t primeCount = problem.mitmPrimes.size();
    const size_t chunk = 16;
    std::vector<MitmWorker*> workers;
    for (int t = 0; t < settings.threads; ++t) {
      workers.push_back(new MitmWorker(problem, badBits, settings.filterExtraBits, settings.guardExtraBits));
    }
    std::vector<std::thread> pool;
    for (int t = 0; t < settings.threads; ++t) {
      pool.emplace_back([&, t]() {
        MitmWorker& worker = *workers[t];
        for (size_t first = next.fetch_add(chunk); first < primeCount; first = next.fetch_add(chunk)) {
          const size_t last = std::min(primeCount, first + chunk);
          for (size_t k = first; k < last; ++k) worker.processPrime(problem.mitmPrimes[k]);
          const size_t finished = done.fetch_add(last - first) + (last - first);
          const size_t step = std::max<size_t>(primeCount / 20, 1);
          if (finished / step != (finished - (last - first)) / step) {
            std::fprintf(stderr, "mitm %zu/%zu primes, %.1f s\n", finished, primeCount, secondsSince(mitmStart));
          }
        }
      });
    }
    for (std::thread& worker : pool) worker.join();
    for (MitmWorker* worker : workers) {
      globalGood.insert(globalGood.end(), worker->good.begin(), worker->good.end());
      mitmBad += worker->badTotal;
      mitmCandidates += worker->candidateTotal;
      delete worker;
    }
    std::sort(globalGood.begin(), globalGood.end());
  }
  const double mitmSeconds = secondsSince(mitmStart);
  std::fprintf(stderr, "mitm done %.1f s, bad events %" PRIu64 ", good events %zu\n", mitmSeconds, mitmBad,
               globalGood.size());

  const Clock::time_point tableStart = Clock::now();
  BlockTables tables;
  buildBlockTables(problem, settings.threads, tables);
  const double tableSeconds = secondsSince(tableStart);

  const Clock::time_point blockStart = Clock::now();
  u64 survivorCount = 0;
  std::vector<Hit> hits;
  {
    std::atomic<u64> next{0};
    const u64 blockCount = 1ULL << b;
    const u64 chunk = 16;
    std::vector<BlockWorker*> workers;
    for (int t = 0; t < settings.threads; ++t) {
      workers.push_back(new BlockWorker(problem, tables, badBits, globalGood));
    }
    std::vector<std::thread> pool;
    for (int t = 0; t < settings.threads; ++t) {
      pool.emplace_back([&, t]() {
        BlockWorker& worker = *workers[t];
        for (u64 first = next.fetch_add(chunk); first < blockCount; first = next.fetch_add(chunk)) {
          const u64 last = std::min(blockCount, first + chunk);
          for (u64 j = first; j < last; ++j) worker.processBlock(j);
        }
      });
    }
    for (std::thread& worker : pool) worker.join();
    for (BlockWorker* worker : workers) {
      survivorCount += worker->survivors;
      hits.insert(hits.end(), worker->hits.begin(), worker->hits.end());
      delete worker;
    }
  }
  const double blockSeconds = secondsSince(blockStart);
  munmap(badMemory, badBytes);
  std::sort(hits.begin(), hits.end(), [](const Hit& x, const Hit& y) { return numericLess(x.value, y.value); });

  std::string report;
  char line[512];
  auto add = [&](const std::string& text) { report += text + "\n"; };
  add("N " + std::to_string(problem.n));
  add("sums " + std::to_string(totalSums));
  add("B " + problem.bound5Text);
  add("P " + std::to_string(problem.primeLimit));
  add("split " + std::to_string(a) + " " + std::to_string(b));
  add("mask_primes " + std::to_string(problem.maskPrimes.size()));
  add("csr_primes " + std::to_string(problem.csrPrimes.size()));
  add("mitm_primes " + std::to_string(problem.mitmPrimes.size()));
  add("mitm_candidates " + std::to_string(mitmCandidates));
  add("mitm_exactly_once_events " + std::to_string(mitmBad));
  add("mitm_square_events " + std::to_string(globalGood.size()));
  add("C " + std::to_string(survivorCount));
  add("powerful_count " + std::to_string(hits.size()));
  for (const Hit& hit : hits) add("powerful " + hit.value + " " + indexSet(problem, hit));
  std::snprintf(line, sizeof line, "threads %d", settings.threads);
  add(line);
  std::snprintf(line, sizeof line, "seconds_mitm %.2f", mitmSeconds);
  add(line);
  std::snprintf(line, sizeof line, "seconds_tables %.2f", tableSeconds);
  add(line);
  std::snprintf(line, sizeof line, "seconds_blocks %.2f", blockSeconds);
  add(line);
  std::snprintf(line, sizeof line, "seconds_total %.2f", secondsSince(started));
  add(line);
  std::fputs(report.c_str(), stdout);
  if (!settings.outPath.empty()) {
    const std::string temporary = settings.outPath + ".tmp";
    FILE* file = std::fopen(temporary.c_str(), "w");
    if (file == nullptr) fail("cannot open output");
    std::fputs(report.c_str(), file);
    std::fputs("complete\n", file);
    std::fclose(file);
    if (std::rename(temporary.c_str(), settings.outPath.c_str()) != 0) fail("cannot rename output");
  }
  for (int k = 0; k <= problem.n; ++k) mpz_clear(&problem.factorials[k]);
  return 0;
}
