#include <omp.h>
#include <sys/mman.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <parallel/algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

using u8 = std::uint8_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i64 = std::int64_t;
using u128 = unsigned __int128;

namespace {

constexpr int kHeightCap = 15;
constexpr u64 kNone = ~u64{0};
constexpr u64 kPerPrimeOverhead = 8;
constexpr u64 kProgressionBlock = 1 << 15;
constexpr std::array<u64, 12> kFirstPrimes{2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};

double secondsSince(std::chrono::steady_clock::time_point start) {
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

void logLine(const std::string& text) {
  std::fprintf(stderr, "%s\n", text.c_str());
  std::fflush(stderr);
}

u64 integerSqrt(u64 n) {
  u64 root = static_cast<u64>(std::sqrt(static_cast<long double>(n)));
  while (root > 0 && root * root > n) --root;
  while ((root + 1) * (root + 1) <= n) ++root;
  return root;
}

u64 ceilToMultiple(u64 value, u64 step) { return (value + step - 1) / step * step; }

u64 binaryGcd(u64 a, u64 b) {
  if (a == 0) return b;
  if (b == 0) return a;
  const int shift = __builtin_ctzll(a | b);
  a >>= __builtin_ctzll(a);
  while (b != 0) {
    b >>= __builtin_ctzll(b);
    if (a > b) std::swap(a, b);
    b -= a;
  }
  return a << shift;
}

u32 inverseModulo(u32 value, u32 modulus) {
  i64 oldRemainder = value;
  i64 remainder = modulus;
  i64 oldCoefficient = 1;
  i64 coefficient = 0;
  while (remainder != 0) {
    const i64 quotient = oldRemainder / remainder;
    std::tie(oldRemainder, remainder) = std::make_pair(remainder, oldRemainder - quotient * remainder);
    std::tie(oldCoefficient, coefficient) = std::make_pair(coefficient, oldCoefficient - quotient * coefficient);
  }
  const i64 normalized = oldCoefficient % static_cast<i64>(modulus);
  return static_cast<u32>(normalized < 0 ? normalized + modulus : normalized);
}

class Montgomery {
 public:
  explicit Montgomery(u64 modulus) : modulus_(modulus), inverse_(inverseModuloPowerOfTwo(modulus)) {
    const u64 radixResidue = (0 - modulus) % modulus;
    one_ = radixResidue;
    radixSquared_ = static_cast<u64>(static_cast<u128>(radixResidue) * radixResidue % modulus);
  }

  u64 modulus() const { return modulus_; }
  u64 one() const { return one_; }
  u64 minusOne() const { return modulus_ - one_; }

  u64 reduce(u128 value) const {
    const u64 quotient = static_cast<u64>(value) * inverse_;
    const u64 high = static_cast<u64>(value >> 64);
    const u64 correction = static_cast<u64>((static_cast<u128>(quotient) * modulus_) >> 64);
    return high >= correction ? high - correction : high - correction + modulus_;
  }

  u64 multiply(u64 left, u64 right) const { return reduce(static_cast<u128>(left) * right); }
  u64 toForm(u64 value) const { return multiply(value % modulus_, radixSquared_); }
  u64 fromForm(u64 value) const { return reduce(value); }

  u64 power(u64 base, u64 exponent) const {
    u64 result = one_;
    while (exponent != 0) {
      if (exponent & 1) result = multiply(result, base);
      base = multiply(base, base);
      exponent >>= 1;
    }
    return result;
  }

 private:
  static u64 inverseModuloPowerOfTwo(u64 odd) {
    u64 inverse = odd;
    for (int step = 0; step < 6; ++step) inverse *= 2 - odd * inverse;
    return inverse;
  }

  u64 modulus_;
  u64 inverse_;
  u64 one_ = 0;
  u64 radixSquared_ = 0;
};

bool passesStrongTest(const Montgomery& mont, u64 base, u64 oddPart, int twos) {
  const u64 residue = base % mont.modulus();
  if (residue == 0) return true;
  u64 x = mont.power(mont.toForm(residue), oddPart);
  if (x == mont.one() || x == mont.minusOne()) return true;
  for (int step = 1; step < twos; ++step) {
    x = mont.multiply(x, x);
    if (x == mont.minusOne()) return true;
    if (x == mont.one()) return false;
  }
  return false;
}

int millerRabinBaseCount(u64 n) {
  if (n < 341550071728321ULL) return 7;
  if (n < 3825123056546413051ULL) return 9;
  return 12;
}

bool isPrimeDeterministic(u64 n) {
  if (n < 2) return false;
  for (u64 prime : kFirstPrimes) {
    if (n == prime) return true;
    if (n % prime == 0) return false;
  }
  if (n < 41 * 41) return true;
  u64 oddPart = n - 1;
  const int twos = __builtin_ctzll(oddPart);
  oddPart >>= twos;
  const Montgomery mont(n);
  const int baseCount = millerRabinBaseCount(n);
  for (int index = 0; index < baseCount; ++index)
    if (!passesStrongTest(mont, kFirstPrimes[index], oddPart, twos)) return false;
  return true;
}

bool provePrimeByPocklington(u64 candidate, u64 prime, u64 multiplier) {
  const Montgomery mont(candidate);
  for (u64 base : kFirstPrimes) {
    const u64 partial = mont.power(mont.toForm(base), 2 * multiplier);
    if (mont.power(partial, prime) != mont.one()) return false;
    if (partial == mont.one()) continue;
    return binaryGcd(mont.fromForm(partial) - 1, candidate) == 1;
  }
  return isPrimeDeterministic(candidate);
}

template <u32... Primes>
bool divisibleByAnyOf(u64 value) {
  constexpr u32 product = (Primes * ...);
  const u32 residue = static_cast<u32>(value % product);
  return ((residue % Primes == 0) || ...);
}

bool hasOddPrimeFactorBelow100(u64 value) {
  return divisibleByAnyOf<3, 5, 7, 11, 13, 17, 19, 23, 29>(value) || divisibleByAnyOf<31, 37, 41, 43, 47>(value) ||
         divisibleByAnyOf<53, 59, 61, 67, 71>(value) || divisibleByAnyOf<73, 79, 83, 89, 97>(value);
}

std::vector<u8> primeFlagsBelow(u64 limit) {
  std::vector<u8> flags(std::max<u64>(limit, 2), 1);
  flags[0] = 0;
  flags[1] = 0;
  for (u64 i = 2; i * i < limit; ++i)
    if (flags[i])
      for (u64 multiple = i * i; multiple < limit; multiple += i) flags[multiple] = 0;
  flags.resize(limit);
  return flags;
}

std::vector<u32> oddPrimesUpTo(u64 limit) {
  const std::vector<u8> flags = primeFlagsBelow(limit + 1);
  std::vector<u32> primes;
  for (u64 n = 3; n <= limit; n += 2)
    if (flags[n]) primes.push_back(static_cast<u32>(n));
  return primes;
}

u64 pollardBrent(u64 n) {
  const Montgomery mont(n);
  for (u64 increment = 1;; ++increment) {
    const u64 shift = mont.toForm(increment);
    const auto step = [&](u64 x) {
      const u64 squared = mont.multiply(x, x) + shift;
      return squared >= n ? squared - n : squared;
    };
    u64 y = mont.toForm(2);
    u64 x = y;
    u64 saved = y;
    u64 product = mont.one();
    u64 divisor = 1;
    constexpr u64 kBatch = 128;
    for (u64 length = 1; divisor == 1; length *= 2) {
      x = y;
      for (u64 i = 0; i < length; ++i) y = step(y);
      for (u64 done = 0; done < length && divisor == 1; done += kBatch) {
        saved = y;
        const u64 batch = std::min(kBatch, length - done);
        for (u64 i = 0; i < batch; ++i) {
          y = step(y);
          product = mont.multiply(product, x > y ? x - y : y - x);
        }
        divisor = binaryGcd(product, n);
      }
    }
    if (divisor == n) {
      do {
        saved = step(saved);
        divisor = binaryGcd(x > saved ? x - saved : saved - x, n);
      } while (divisor == 1);
    }
    if (divisor != n) return divisor;
  }
}

void collectPrimeFactors(u64 n, std::vector<u64>& factors) {
  if (n == 1) return;
  if (isPrimeDeterministic(n)) {
    factors.push_back(n);
    return;
  }
  const u64 divisor = pollardBrent(n);
  collectPrimeFactors(divisor, factors);
  collectPrimeFactors(n / divisor, factors);
}

std::vector<u64> distinctPrimeFactors(u64 n) {
  std::vector<u64> factors;
  for (u64 trial = 2; trial < 1024 && trial * trial <= n; trial += (trial == 2 ? 1 : 2)) {
    if (n % trial != 0) continue;
    factors.push_back(trial);
    while (n % trial == 0) n /= trial;
  }
  collectPrimeFactors(n, factors);
  std::sort(factors.begin(), factors.end());
  factors.erase(std::unique(factors.begin(), factors.end()), factors.end());
  return factors;
}

class HeightOracle {
 public:
  int height(u64 prime) {
    if (prime == 2) return 1;
    if (const auto known = heights_.find(prime); known != heights_.end()) return known->second;
    int best = 0;
    u64 bestFactor = 0;
    for (u64 factor : distinctPrimeFactors(prime - 1)) {
      const int factorHeight = height(factor);
      if (factorHeight > best) {
        best = factorHeight;
        bestFactor = factor;
      }
    }
    heights_[prime] = best + 1;
    predecessors_[prime] = bestFactor;
    return best + 1;
  }

  std::vector<u64> longestChainEndingAt(u64 prime) {
    height(prime);
    std::vector<u64> chain{prime};
    while (chain.back() != 2) chain.push_back(predecessors_.at(chain.back()));
    std::reverse(chain.begin(), chain.end());
    return chain;
  }

 private:
  std::unordered_map<u64, int> heights_;
  std::unordered_map<u64, u64> predecessors_;
};

void writeSortedList(const fs::path& path, const std::vector<u64>& values) {
  const fs::path temporary = path.string() + ".tmp";
  std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
  std::vector<char> buffer;
  buffer.reserve(1 << 20);
  const auto flush = [&] {
    stream.write(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    buffer.clear();
  };
  const auto put = [&](u64 value) {
    while (value >= 0x80) {
      buffer.push_back(static_cast<char>((value & 0x7f) | 0x80));
      value >>= 7;
    }
    buffer.push_back(static_cast<char>(value));
    if (buffer.size() > (1 << 20) - 32) flush();
  };
  put(values.size());
  u64 previous = 0;
  for (u64 value : values) {
    put(value - previous);
    previous = value;
  }
  put(previous);
  put(values.size());
  flush();
  stream.close();
  if (!stream) throw std::runtime_error("cannot write " + temporary.string());
  fs::rename(temporary, path);
}

std::vector<u64> readSortedList(const fs::path& path) {
  std::ifstream stream(path, std::ios::binary);
  if (!stream) throw std::runtime_error("cannot read " + path.string());
  const auto size = static_cast<size_t>(fs::file_size(path));
  std::vector<unsigned char> bytes(size);
  stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size));
  size_t position = 0;
  const auto get = [&]() {
    u64 value = 0;
    int shift = 0;
    while (true) {
      if (position >= bytes.size()) throw std::runtime_error("truncated " + path.string());
      const unsigned char byte = bytes[position++];
      value |= static_cast<u64>(byte & 0x7f) << shift;
      if ((byte & 0x80) == 0) return value;
      shift += 7;
    }
  };
  const u64 count = get();
  std::vector<u64> values;
  values.reserve(count);
  u64 previous = 0;
  for (u64 index = 0; index < count; ++index) {
    previous += get();
    values.push_back(previous);
  }
  if (get() != previous || get() != count || position != bytes.size())
    throw std::runtime_error("corrupt " + path.string());
  return values;
}

void writeFileAtomically(const fs::path& path, const std::string& content) {
  const fs::path temporary = path.string() + ".tmp";
  {
    std::ofstream stream(temporary, std::ios::trunc);
    stream << content;
    if (!stream) throw std::runtime_error("cannot write " + temporary.string());
  }
  fs::rename(temporary, path);
}

std::string readFile(const fs::path& path) {
  std::ifstream stream(path);
  std::stringstream content;
  content << stream.rdbuf();
  return content.str();
}

struct LevelRecord {
  int level = 0;
  u64 bound = 0;
  u64 count = 0;
  u64 least = kNone;
};

std::string formatRecord(const LevelRecord& record) {
  std::ostringstream line;
  line << "level " << record.level << ' ' << record.bound << ' ' << record.count << ' ';
  if (record.least == kNone)
    line << '-';
  else
    line << record.least;
  return line.str();
}

struct LevelTally {
  std::array<u64, kHeightCap + 1> count{};
  std::array<u64, kHeightCap + 1> least{};
  LevelTally() { least.fill(kNone); }
  void absorb(const LevelTally& other) {
    for (int level = 0; level <= kHeightCap; ++level) {
      count[level] += other.count[level];
      least[level] = std::min(least[level], other.least[level]);
    }
  }
};

constexpr std::array<u8, 30> kWheelSlot = [] {
  std::array<u8, 30> slots{};
  constexpr std::array<int, 8> residues{1, 7, 11, 13, 17, 19, 23, 29};
  for (int slot = 0; slot < 8; ++slot) slots[residues[slot]] = static_cast<u8>(slot);
  return slots;
}();

class HeightTable {
 public:
  explicit HeightTable(u64 limit) : wordCount_(limit / 30 + 2) {
    bytes_ = wordCount_ * sizeof(u32);
    void* memory = mmap(nullptr, bytes_, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) throw std::runtime_error("cannot allocate height table");
    madvise(memory, bytes_, MADV_HUGEPAGE);
    words_ = static_cast<u32*>(memory);
  }
  HeightTable(const HeightTable&) = delete;
  HeightTable& operator=(const HeightTable&) = delete;
  ~HeightTable() { release(); }

  void release() {
    if (words_ != nullptr) munmap(words_, bytes_);
    words_ = nullptr;
  }

  int heightOf(u64 prime) const {
    if (prime == 2) return 1;
    if (prime == 3 || prime == 5) return 2;
    return static_cast<int>((words_[prime / 30] >> (4 * kWheelSlot[prime % 30])) & 15);
  }

  void store(u64 prime, int height) {
    u32& word = words_[prime / 30];
    const int shift = 4 * kWheelSlot[prime % 30];
    word = (word & ~(u32{15} << shift)) | (static_cast<u32>(height) << shift);
  }

  const u32* address(u64 prime) const { return words_ + prime / 30; }
  u64 bytes() const { return bytes_; }

 private:
  u64 wordCount_;
  u64 bytes_ = 0;
  u32* words_ = nullptr;
};

struct PhaseAResult {
  LevelTally tally;
  std::vector<u64> topMembers;
};

class PhaseASieve {
 public:
  PhaseASieve(const std::vector<u64>& bounds, int topLevel, int threads, u64 segmentNumbers)
      : bounds_(bounds),
        topLevel_(topLevel),
        threads_(threads),
        segmentNumbers_(ceilToMultiple(std::max<u64>(segmentNumbers, 60), 60)),
        limit_(bounds[topLevel]),
        tableLimit_(bounds[topLevel] / 2),
        firstRoundStart_(ceilToMultiple(std::max<u64>(u64{1} << 20, integerSqrt(bounds[topLevel]) + 2), 60)),
        table_(std::max(tableLimit_, firstRoundStart_)) {}

  PhaseAResult run() {
    PhaseAResult result;
    seedBelowFirstRound(result);
    for (u64 roundBegin = firstRoundStart_; roundBegin <= limit_;) {
      const auto started = std::chrono::steady_clock::now();
      const u64 roundEnd = std::min(2 * roundBegin, limit_ + 1);
      const u64 span = roundEnd - roundBegin;
      const u64 pieceCount = std::clamp<u64>(span / segmentNumbers_, 1, static_cast<u64>(threads_) * 8);
      const u64 pieceLength = ceilToMultiple((span + pieceCount - 1) / pieceCount, 60);
      std::vector<LevelTally> tallies(pieceCount);
      std::vector<std::vector<u64>> tops(pieceCount);
#pragma omp parallel for schedule(dynamic, 1) num_threads(threads_)
      for (i64 piece = 0; piece < static_cast<i64>(pieceCount); ++piece) {
        const u64 begin = roundBegin + static_cast<u64>(piece) * pieceLength;
        const u64 end = std::min(roundEnd, begin + pieceLength);
        if (begin < end) sievePiece(begin, end, tallies[piece], tops[piece]);
      }
      if (roundEnd > limit_) table_.release();
      for (u64 piece = 0; piece < pieceCount; ++piece) {
        result.tally.absorb(tallies[piece]);
        result.topMembers.insert(result.topMembers.end(), tops[piece].begin(), tops[piece].end());
        std::vector<u64>().swap(tops[piece]);
      }
      std::ostringstream message;
      message << "phase A round [" << roundBegin << ", " << roundEnd << ") in " << secondsSince(started) << " s";
      logLine(message.str());
      roundBegin = roundEnd;
    }
    table_.release();
    return result;
  }

  u64 tableBytes() const { return table_.bytes(); }

 private:
  void seedBelowFirstRound(PhaseAResult& result) {
    const u64 seedLimit = firstRoundStart_;
    std::vector<u32> smallestFactor(seedLimit, 0);
    for (u64 n = 2; n < seedLimit; ++n) {
      if (smallestFactor[n] != 0) continue;
      smallestFactor[n] = static_cast<u32>(n);
      for (u64 multiple = n * n; multiple < seedLimit; multiple += n)
        if (smallestFactor[multiple] == 0) smallestFactor[multiple] = static_cast<u32>(n);
    }
    const u64 baseLimit = integerSqrt(limit_);
    for (u64 prime = 2; prime < seedLimit; ++prime) {
      if (smallestFactor[prime] != prime) continue;
      int height = 1;
      if (prime > 2) {
        int best = 0;
        for (u64 rest = prime - 1; rest > 1;) {
          const u64 factor = smallestFactor[rest];
          best = std::max(best, table_.heightOf(factor));
          while (rest % factor == 0) rest /= factor;
        }
        height = std::min(kHeightCap, best + 1);
      }
      if (prime > 5) table_.store(prime, height);
      if (prime <= limit_) record(prime, height, result.tally, result.topMembers);
      if (prime > 2 && prime <= baseLimit) {
        basePrimes_.push_back(static_cast<u32>(prime));
        baseHeights_.push_back(static_cast<u8>(height));
      }
    }
    for (u32 prime : basePrimes_)
      for (u64 power = static_cast<u64>(prime) * prime;; power *= prime) {
        primePowers_.push_back({power, prime});
        if (power > limit_ / prime) break;
      }
    std::sort(primePowers_.begin(), primePowers_.end());
  }

  void record(u64 prime, int height, LevelTally& tally, std::vector<u64>& top) const {
    const int reach = std::min(height, topLevel_);
    for (int level = 1; level <= reach; ++level) {
      if (prime > bounds_[level]) continue;
      ++tally.count[level];
      if (tally.least[level] == kNone) tally.least[level] = prime;
    }
    if (height >= topLevel_) top.push_back(prime);
  }

  void sievePiece(u64 begin, u64 end, LevelTally& tally, std::vector<u64>& top) {
    const u64 primeRoot = integerSqrt(end - 1);
    const u64 factorRoot = integerSqrt(end - 2);
    const size_t primeCount =
        std::upper_bound(basePrimes_.begin(), basePrimes_.end(), primeRoot) - basePrimes_.begin();
    const size_t factorCount =
        std::upper_bound(basePrimes_.begin(), basePrimes_.end(), factorRoot) - basePrimes_.begin();
    size_t powerCount = 0;
    while (powerCount < primePowers_.size() && primePowers_[powerCount].first <= end - 2) ++powerCount;

    std::vector<u64> compositeNext(primeCount);
    std::vector<u64> factorNext(factorCount);
    std::vector<u64> powerNext(powerCount);
    for (size_t k = 0; k < primeCount; ++k) {
      const u64 prime = basePrimes_[k];
      u64 start = std::max(prime * prime, ceilToMultiple(begin + 1, prime));
      if (start % 2 == 0) start += prime;
      compositeNext[k] = (start - begin - 1) / 2;
    }
    for (size_t k = 0; k < factorCount; ++k) {
      const u64 doubled = 2 * static_cast<u64>(basePrimes_[k]);
      factorNext[k] = (ceilToMultiple(begin, doubled) - begin) / 2;
    }
    for (size_t k = 0; k < powerCount; ++k) {
      const u64 doubled = 2 * primePowers_[k].first;
      powerNext[k] = (ceilToMultiple(begin, doubled) - begin) / 2;
    }

    const u64 slotCapacity = segmentNumbers_ / 2;
    std::vector<u8> composite(slotCapacity);
    std::vector<u8> smallHeight(slotCapacity);
    std::vector<u64> smoothPart(slotCapacity);
    std::vector<u64> pendingPrime;
    std::vector<u64> pendingCofactor;
    std::vector<u8> pendingHeight;
    pendingPrime.reserve(slotCapacity / 4);
    pendingCofactor.reserve(slotCapacity / 4);
    pendingHeight.reserve(slotCapacity / 4);

    for (u64 segmentBegin = begin; segmentBegin < end; segmentBegin += segmentNumbers_) {
      const u64 segmentEnd = std::min(end, segmentBegin + segmentNumbers_);
      const u64 slots = (segmentEnd - segmentBegin) / 2;
      const u64 firstSlot = (segmentBegin - begin) / 2;
      const u64 stopSlot = firstSlot + slots;
      std::fill(composite.begin(), composite.begin() + slots, 0);
      std::fill(smallHeight.begin(), smallHeight.begin() + slots, 0);
      std::fill(smoothPart.begin(), smoothPart.begin() + slots, 1);

      for (size_t k = 0; k < primeCount; ++k) {
        const u64 stride = basePrimes_[k];
        u64 slot = compositeNext[k];
        for (; slot < stopSlot; slot += stride) composite[slot - firstSlot] = 1;
        compositeNext[k] = slot;
      }
      for (size_t k = 0; k < factorCount; ++k) {
        const u64 stride = basePrimes_[k];
        const u8 height = baseHeights_[k];
        u64 slot = factorNext[k];
        for (; slot < stopSlot; slot += stride) {
          smoothPart[slot - firstSlot] *= stride;
          smallHeight[slot - firstSlot] = std::max(smallHeight[slot - firstSlot], height);
        }
        factorNext[k] = slot;
      }
      for (size_t k = 0; k < powerCount; ++k) {
        const u64 stride = primePowers_[k].first;
        const u64 prime = primePowers_[k].second;
        u64 slot = powerNext[k];
        for (; slot < stopSlot; slot += stride) smoothPart[slot - firstSlot] *= prime;
        powerNext[k] = slot;
      }

      pendingPrime.clear();
      pendingCofactor.clear();
      pendingHeight.clear();
      for (u64 slot = 0; slot < slots; ++slot) {
        if (composite[slot]) continue;
        const u64 prime = segmentBegin + 1 + 2 * slot;
        const u64 even = prime - 1;
        const u64 oddPart = even >> __builtin_ctzll(even);
        const u64 cofactor = oddPart / smoothPart[slot];
        if (cofactor > 1) __builtin_prefetch(table_.address(cofactor));
        pendingPrime.push_back(prime);
        pendingCofactor.push_back(cofactor);
        pendingHeight.push_back(std::max<u8>(1, smallHeight[slot]));
      }
      for (size_t index = 0; index < pendingPrime.size(); ++index) {
        int best = pendingHeight[index];
        const u64 cofactor = pendingCofactor[index];
        if (cofactor > 1) {
          const int cofactorHeight = table_.heightOf(cofactor);
          if (cofactorHeight == 0) {
            std::fprintf(stderr, "cofactor %llu of %llu has no recorded height\n",
                         static_cast<unsigned long long>(cofactor),
                         static_cast<unsigned long long>(pendingPrime[index]));
            std::abort();
          }
          best = std::max(best, cofactorHeight);
        }
        const u64 prime = pendingPrime[index];
        const int height = std::min(kHeightCap, best + 1);
        if (prime <= tableLimit_) table_.store(prime, height);
        record(prime, height, tally, top);
      }
    }
  }

  const std::vector<u64>& bounds_;
  int topLevel_;
  int threads_;
  u64 segmentNumbers_;
  u64 limit_;
  u64 tableLimit_;
  u64 firstRoundStart_;
  HeightTable table_;
  std::vector<u32> basePrimes_;
  std::vector<u8> baseHeights_;
  std::vector<std::pair<u64, u64>> primePowers_;
};

class CandidateTester {
 public:
  explicit CandidateTester(u64 exactLimit) : exactLimit_(exactLimit), exactFlags_(primeFlagsBelow(exactLimit)) {}

  bool isPrime(u64 candidate, u64 prime, u64 multiplier) const {
    if (candidate < exactLimit_) return exactFlags_[candidate] != 0;
    if (hasOddPrimeFactorBelow100(candidate)) return false;
    if (multiplier <= 2 * prime + 1) return provePrimeByPocklington(candidate, prime, multiplier);
    return isPrimeDeterministic(candidate);
  }

 private:
  u64 exactLimit_;
  std::vector<u8> exactFlags_;
};

class ProgressionSieve {
 public:
  explicit ProgressionSieve(const std::vector<u32>& sievingPrimes)
      : sievingPrimes_(sievingPrimes), nextMultiplier_(sievingPrimes.size()), marks_(kProgressionBlock) {}

  template <typename Accept>
  void run(u64 prime, u64 firstMultiplier, u64 lastMultiplier, Accept&& accept) {
    const u64 step = 2 * prime;
    for (size_t k = 0; k < sievingPrimes_.size(); ++k) {
      const u32 small = sievingPrimes_[k];
      const u32 stepResidue = static_cast<u32>(step % small);
      if (stepResidue == 0) {
        nextMultiplier_[k] = kNone;
        continue;
      }
      const u64 forbidden = small - inverseModulo(stepResidue, small);
      nextMultiplier_[k] = firstMultiplier + (forbidden + small - firstMultiplier % small) % small;
    }
    for (u64 blockStart = firstMultiplier; blockStart <= lastMultiplier; blockStart += kProgressionBlock) {
      const u64 blockEnd = std::min(lastMultiplier + 1, blockStart + kProgressionBlock);
      const u64 length = blockEnd - blockStart;
      std::fill(marks_.begin(), marks_.begin() + length, 0);
      for (size_t k = 0; k < sievingPrimes_.size(); ++k) {
        u64 multiplier = nextMultiplier_[k];
        if (multiplier == kNone) continue;
        const u64 small = sievingPrimes_[k];
        for (; multiplier < blockEnd; multiplier += small) marks_[multiplier - blockStart] = 1;
        nextMultiplier_[k] = multiplier;
      }
      for (u64 offset = 0; offset < length; ++offset)
        if (!marks_[offset]) {
          const u64 multiplier = blockStart + offset;
          accept(1 + multiplier * step, multiplier);
        }
    }
  }

 private:
  const std::vector<u32>& sievingPrimes_;
  std::vector<u64> nextMultiplier_;
  std::vector<u8> marks_;
};

struct Config {
  int chainLength = 0;
  u64 bound = 0;
  int threads = 8;
  u64 phaseALimit = 200000000000ULL;
  fs::path workDir = "work";
  fs::path summaryPath = "summary.txt";
  fs::path topListsPath;
  u64 exactLimit = u64{1} << 20;
  u64 sieveSpan = u64{1} << 15;
  u64 sieveLimit = u64{1} << 15;
  u64 segmentNumbers = 60 * 2048;
  u64 taskWork = u64{1} << 20;
  u64 chunkWork = u64{1} << 30;
  u64 verifyTopCount = 20000;
  u64 keepListMax = 2000000;
  u64 listMax = 5000;
};

struct Task {
  size_t firstIndex = 0;
  size_t endIndex = 0;
  u64 firstMultiplier = 0;
  u64 lastMultiplier = 0;
  bool fullRanges = true;
  u64 work = 0;
  u64 candidates = 0;
};

class ChainSearch {
 public:
  explicit ChainSearch(Config config)
      : config_(std::move(config)),
        tester_(config_.exactLimit),
        sievingPrimes_(oddPrimesUpTo(config_.sieveLimit)) {
    bounds_.assign(config_.chainLength + 1, 0);
    for (int level = 1; level <= config_.chainLength; ++level)
      bounds_[level] = config_.bound >> (config_.chainLength - level);
  }

  int run() {
    const auto started = std::chrono::steady_clock::now();
    fs::create_directories(config_.workDir);
    checkParameters();
    loadRecords();
    int level = 0;
    std::vector<u64> members;
    for (int candidate = config_.chainLength; candidate >= 1; --candidate) {
      if (records_.count(candidate) && fs::exists(levelFile(candidate))) {
        level = candidate;
        members = readSortedList(levelFile(candidate));
        logLine("resuming from level " + std::to_string(level) + " with " + std::to_string(members.size()) +
                " members");
        removeStaleFiles(level);
        break;
      }
    }
    if (level == 0) {
      level = runPhaseA(members);
    }
    while (level < config_.chainLength) {
      const int next = level + 1;
      const auto levelStarted = std::chrono::steady_clock::now();
      std::vector<u64> nextMembers = extendLevel(members, next);
      std::vector<u64>().swap(members);
      LevelRecord record{next, bounds_[next], nextMembers.size(), nextMembers.empty() ? kNone : nextMembers.front()};
      records_[next] = record;
      writeSortedList(levelFile(next), nextMembers);
      saveRecords();
      appendTiming("level " + std::to_string(next) + " seconds " + std::to_string(secondsSince(levelStarted)));
      logLine(formatRecord(record) + "  (" + std::to_string(secondsSince(levelStarted)) + " s)");
      removeChunkFiles(next);
      if (records_.at(level).count > config_.keepListMax) fs::remove(levelFile(level));
      members = std::move(nextMembers);
      level = next;
    }
    const bool verified = finish(members);
    logLine("total " + std::to_string(secondsSince(started)) + " s in this run");
    return verified ? 0 : 2;
  }

 private:
  fs::path levelFile(int level) const { return config_.workDir / ("level_" + std::to_string(level) + ".bin"); }
  fs::path chunkFile(int level, size_t index, size_t count) const {
    return config_.workDir /
           ("chunk_" + std::to_string(level) + "_" + std::to_string(index) + "_of_" + std::to_string(count) + ".bin");
  }

  std::string parameterText() const {
    std::ostringstream text;
    text << "format levelsearch-1 cap " << kHeightCap << " overhead " << kPerPrimeOverhead << " block "
         << kProgressionBlock << "\nH " << config_.chainLength << "\nB " << config_.bound << "\nphase_a_limit " << config_.phaseALimit
         << "\nexact_limit " << config_.exactLimit << "\nsieve_span " << config_.sieveSpan << "\nsieve_limit "
         << config_.sieveLimit << "\ntask_work " << config_.taskWork << "\nchunk_work " << config_.chunkWork << "\n";
    return text.str();
  }

  void checkParameters() const {
    const fs::path path = config_.workDir / "params.txt";
    if (fs::exists(path)) {
      if (readFile(path) != parameterText())
        throw std::runtime_error("work directory " + config_.workDir.string() + " holds a run with other parameters");
      return;
    }
    writeFileAtomically(path, parameterText());
  }

  void loadRecords() {
    std::istringstream lines(readFile(config_.workDir / "levels.txt"));
    std::string word;
    while (lines >> word) {
      LevelRecord record;
      std::string least;
      lines >> record.level >> record.bound >> record.count >> least;
      record.least = least == "-" ? kNone : std::stoull(least);
      records_[record.level] = record;
    }
  }

  void saveRecords() const {
    std::ostringstream text;
    for (const auto& entry : records_) text << formatRecord(entry.second) << '\n';
    writeFileAtomically(config_.workDir / "levels.txt", text.str());
  }

  void appendTiming(const std::string& line) const {
    std::ofstream stream(config_.workDir / "timing.txt", std::ios::app);
    stream << line << '\n';
  }

  int chooseTopLevel() const {
    const int highest = std::min(config_.chainLength, kHeightCap);
    int top = std::min(2, config_.chainLength);
    for (int level = top; level <= highest; ++level)
      if (bounds_[level] <= config_.phaseALimit) top = level;
    return top;
  }

  int runPhaseA(std::vector<u64>& members) {
    const auto started = std::chrono::steady_clock::now();
    const int topLevel = chooseTopLevel();
    if (bounds_[topLevel] > 4000000000000ULL)
      throw std::runtime_error("Y_" + std::to_string(topLevel) + " is too large for phase A");
    PhaseAResult result;
    {
      PhaseASieve sieve(bounds_, topLevel, config_.threads, config_.segmentNumbers);
      logLine("phase A up to Y_" + std::to_string(topLevel) + " = " + std::to_string(bounds_[topLevel]) +
              ", height table " + std::to_string(sieve.tableBytes()) + " bytes");
      result = sieve.run();
    }
    for (int level = 1; level <= topLevel; ++level) {
      records_[level] = LevelRecord{level, bounds_[level], result.tally.count[level], result.tally.least[level]};
      logLine(formatRecord(records_[level]));
    }
    members = std::move(result.topMembers);
    writeSortedList(levelFile(topLevel), members);
    saveRecords();
    appendTiming("phase_a top_level " + std::to_string(topLevel) + " seconds " +
                 std::to_string(secondsSince(started)));
    return topLevel;
  }

  void planRange(const std::vector<u64>& members, size_t begin, size_t end, u64 bound, std::vector<Task>& tasks) const {
    size_t start = begin;
    u64 work = 0;
    u64 candidates = 0;
    for (size_t index = begin; index < end; ++index) {
      const u64 span = (bound - 1) / (2 * members[index]);
      if (span > config_.taskWork) {
        if (index > start) tasks.push_back({start, index, 0, 0, true, work, candidates});
        for (u64 first = 1; first <= span; first += config_.taskWork) {
          const u64 last = std::min(span, first + config_.taskWork - 1);
          tasks.push_back({index, index + 1, first, last, false, last - first + 1, last - first + 1});
        }
        start = index + 1;
        work = 0;
        candidates = 0;
        continue;
      }
      work += span + kPerPrimeOverhead;
      candidates += span;
      if (work >= config_.taskWork) {
        tasks.push_back({start, index + 1, 0, 0, true, work, candidates});
        start = index + 1;
        work = 0;
        candidates = 0;
      }
    }
    if (start < end) tasks.push_back({start, end, 0, 0, true, work, candidates});
  }

  std::vector<Task> planTasks(const std::vector<u64>& members, u64 bound) const {
    constexpr size_t kPlanningRanges = 64;
    std::vector<std::vector<Task>> perRange(kPlanningRanges);
#pragma omp parallel for schedule(dynamic, 1) num_threads(config_.threads)
    for (i64 range = 0; range < static_cast<i64>(kPlanningRanges); ++range) {
      const size_t begin = members.size() * range / kPlanningRanges;
      const size_t end = members.size() * (range + 1) / kPlanningRanges;
      planRange(members, begin, end, bound, perRange[range]);
    }
    std::vector<Task> tasks;
    for (auto& range : perRange) tasks.insert(tasks.end(), range.begin(), range.end());
    return tasks;
  }

  void extendFrom(u64 prime, u64 firstMultiplier, u64 lastMultiplier, ProgressionSieve& sieve,
                  std::vector<u64>& found) const {
    if (lastMultiplier - firstMultiplier + 1 >= config_.sieveSpan && 2 * prime + 1 > config_.sieveLimit) {
      sieve.run(prime, firstMultiplier, lastMultiplier, [&](u64 candidate, u64 multiplier) {
        if (tester_.isPrime(candidate, prime, multiplier)) found.push_back(candidate);
      });
      return;
    }
    const u64 step = 2 * prime;
    u64 candidate = 1 + firstMultiplier * step;
    for (u64 multiplier = firstMultiplier; multiplier <= lastMultiplier; ++multiplier, candidate += step)
      if (tester_.isPrime(candidate, prime, multiplier)) found.push_back(candidate);
  }

  void executeTask(const std::vector<u64>& members, const Task& task, u64 bound, ProgressionSieve& sieve,
                   std::vector<u64>& found) const {
    if (!task.fullRanges) {
      extendFrom(members[task.firstIndex], task.firstMultiplier, task.lastMultiplier, sieve, found);
      return;
    }
    for (size_t index = task.firstIndex; index < task.endIndex; ++index) {
      const u64 prime = members[index];
      const u64 span = (bound - 1) / (2 * prime);
      if (span > 0) extendFrom(prime, 1, span, sieve, found);
    }
  }

  std::vector<u64> runChunk(const std::vector<u64>& members, const std::vector<Task>& tasks, size_t taskBegin,
                            size_t taskEnd, u64 bound) const {
    std::vector<std::vector<u64>> perThread(config_.threads);
#pragma omp parallel num_threads(config_.threads)
    {
      ProgressionSieve sieve(sievingPrimes_);
      std::vector<u64>& found = perThread[omp_get_thread_num()];
#pragma omp for schedule(dynamic, 1)
      for (i64 task = static_cast<i64>(taskBegin); task < static_cast<i64>(taskEnd); ++task)
        executeTask(members, tasks[task], bound, sieve, found);
    }
    std::vector<u64> merged;
    size_t total = 0;
    for (const auto& part : perThread) total += part.size();
    merged.reserve(total);
    for (auto& part : perThread) {
      merged.insert(merged.end(), part.begin(), part.end());
      std::vector<u64>().swap(part);
    }
    __gnu_parallel::sort(merged.begin(), merged.end());
    merged.erase(std::unique(merged.begin(), merged.end()), merged.end());
    return merged;
  }

  std::vector<u64> extendLevel(const std::vector<u64>& members, int next) {
    const u64 bound = bounds_[next];
    if (members.empty() || bound < 7) return {};
    const auto planned = std::chrono::steady_clock::now();
    const std::vector<Task> tasks = planTasks(members, bound);
    std::vector<std::pair<size_t, size_t>> chunks;
    u64 totalCandidates = 0;
    {
      size_t start = 0;
      u64 work = 0;
      for (size_t index = 0; index < tasks.size(); ++index) {
        work += tasks[index].work;
        totalCandidates += tasks[index].candidates;
        if (work >= config_.chunkWork) {
          chunks.emplace_back(start, index + 1);
          start = index + 1;
          work = 0;
        }
      }
      if (start < tasks.size()) chunks.emplace_back(start, tasks.size());
    }
    {
      std::ostringstream message;
      message << "level " << next << ": " << members.size() << " primes below, " << tasks.size() << " tasks, "
              << chunks.size() << " chunks, " << totalCandidates << " candidates, planned in "
              << secondsSince(planned) << " s";
      logLine(message.str());
      appendTiming("level " + std::to_string(next) + " candidates " + std::to_string(totalCandidates));
    }
    std::vector<u64> collected;
    for (size_t chunk = 0; chunk < chunks.size(); ++chunk) {
      const fs::path path = chunkFile(next, chunk, chunks.size());
      std::vector<u64> found;
      if (fs::exists(path)) {
        found = readSortedList(path);
      } else {
        const auto started = std::chrono::steady_clock::now();
        found = runChunk(members, tasks, chunks[chunk].first, chunks[chunk].second, bound);
        writeSortedList(path, found);
        std::ostringstream message;
        message << "  level " << next << " chunk " << chunk + 1 << "/" << chunks.size() << ": " << found.size()
                << " primes in " << secondsSince(started) << " s";
        logLine(message.str());
      }
      collected.insert(collected.end(), found.begin(), found.end());
    }
    __gnu_parallel::sort(collected.begin(), collected.end());
    collected.erase(std::unique(collected.begin(), collected.end()), collected.end());
    collected.shrink_to_fit();
    return collected;
  }

  void removeStaleFiles(int resumedLevel) const {
    for (int level = 1; level <= resumedLevel; ++level) {
      removeChunkFiles(level);
      if (level < resumedLevel && records_.count(level) && records_.at(level).count > config_.keepListMax &&
          fs::exists(levelFile(level)))
        fs::remove(levelFile(level));
    }
  }

  void removeChunkFiles(int level) const {
    const std::string prefix = "chunk_" + std::to_string(level) + "_";
    for (const auto& entry : fs::directory_iterator(config_.workDir)) {
      const std::string name = entry.path().filename().string();
      if (name.rfind(prefix, 0) == 0) fs::remove(entry.path());
    }
  }

  bool finish(const std::vector<u64>& finalMembers) {
    HeightOracle oracle;
    std::ostringstream summary;
    std::ostringstream verification;
    bool allVerified = true;
    std::ostringstream lists;
    for (int level = 1; level <= config_.chainLength; ++level) {
      const LevelRecord& record = records_.at(level);
      if (record.count == 0 || record.count > config_.keepListMax || !fs::exists(levelFile(level))) continue;
      const std::vector<u64> members = level == config_.chainLength ? finalMembers : readSortedList(levelFile(level));
      if (members.size() <= config_.verifyTopCount) {
        u64 lowest = kNone;
        for (u64 member : members) {
          const int height = oracle.height(member);
          lowest = std::min<u64>(lowest, static_cast<u64>(height));
          if (height < level) allVerified = false;
        }
        verification << "height_check level " << level << " members " << members.size() << " min_height " << lowest
                     << (lowest >= static_cast<u64>(level) ? " ok" : " FAILED") << '\n';
      }
      if (members.size() <= config_.listMax) {
        lists << "members " << level << ' ' << members.size() << ':';
        for (u64 member : members) lists << ' ' << member;
        lists << '\n';
      }
    }
    summary << "program levelsearch (second independent program, Erdos problem 695)\n";
    summary << "H " << config_.chainLength << "\nB " << config_.bound << "\n";
    int phaseATop = 0;
    {
      std::istringstream timing(readFile(config_.workDir / "timing.txt"));
      std::string line;
      while (std::getline(timing, line))
        if (line.rfind("phase_a top_level ", 0) == 0) phaseATop = std::stoi(line.substr(18));
    }
    summary << "phase_a_levels 1.." << phaseATop << " (exact sieve up to Y_" << phaseATop << ")\n";
    summary << "phase_b_levels " << phaseATop + 1 << ".." << config_.chainLength << " (extension by p = 1 + 2mq)\n";
    summary << "columns: level j, Y_j = floor(B / 2^(H-j)), #{p <= Y_j prime : H(p) >= j}, least such p\n";
    for (int level = 1; level <= config_.chainLength; ++level) summary << formatRecord(records_.at(level)) << '\n';
    if (finalMembers.empty()) {
      summary << "answer none: no prime p <= " << config_.bound << " has height >= " << config_.chainLength << '\n';
    } else {
      const u64 answer = finalMembers.front();
      summary << "answer M_" << config_.chainLength << " = " << answer << '\n';
      const std::vector<u64> longest = oracle.longestChainEndingAt(answer);
      if (longest.size() < static_cast<size_t>(config_.chainLength)) allVerified = false;
      summary << "height_of_answer " << longest.size() << '\n';
      const size_t take = std::min<size_t>(longest.size(), static_cast<size_t>(config_.chainLength));
      summary << "chain " << take << ':';
      for (size_t index = longest.size() - take; index < longest.size(); ++index) summary << ' ' << longest[index];
      summary << '\n';
    }
    summary << verification.str();
    summary << "height_checks " << (allVerified ? "all ok" : "FAILED") << '\n';
    writeFileAtomically(config_.summaryPath, summary.str());
    if (!config_.topListsPath.empty()) writeFileAtomically(config_.topListsPath, lists.str());
    std::fputs(summary.str().c_str(), stdout);
    std::fflush(stdout);
    return allVerified;
  }

  Config config_;
  CandidateTester tester_;
  std::vector<u32> sievingPrimes_;
  std::vector<u64> bounds_;
  std::map<int, LevelRecord> records_;
};

u64 parseNumber(const std::string& text) {
  if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos)
    throw std::runtime_error("not a non-negative integer: " + text);
  size_t used = 0;
  const u64 value = std::stoull(text, &used);
  if (used != text.size()) throw std::runtime_error("not a number: " + text);
  return value;
}

Config parseArguments(int argc, char** argv) {
  if (argc < 3) {
    throw std::runtime_error(
        "usage: levelsearch H B [--threads T] [--phase-a-limit L] [--work DIR] [--summary FILE] [--top-lists FILE]\n"
        "       [--exact-limit E] [--sieve-span S] [--sieve-limit R] [--segment N] [--task-work W] [--chunk-work W]\n"
        "       [--verify-top N] [--keep-list-max N] [--list-max N]");
  }
  Config config;
  const u64 chainLength = parseNumber(argv[1]);
  if (chainLength < 2 || chainLength > 62) throw std::runtime_error("H must be in [2, 62]");
  config.chainLength = static_cast<int>(chainLength);
  config.bound = parseNumber(argv[2]);
  for (int index = 3; index < argc; index += 2) {
    const std::string option = argv[index];
    if (index + 1 >= argc) throw std::runtime_error("missing value for " + option);
    const std::string value = argv[index + 1];
    if (option == "--threads") config.threads = static_cast<int>(parseNumber(value));
    else if (option == "--phase-a-limit") config.phaseALimit = parseNumber(value);
    else if (option == "--work") config.workDir = value;
    else if (option == "--summary") config.summaryPath = value;
    else if (option == "--top-lists") config.topListsPath = value;
    else if (option == "--exact-limit") config.exactLimit = parseNumber(value);
    else if (option == "--sieve-span") config.sieveSpan = parseNumber(value);
    else if (option == "--sieve-limit") config.sieveLimit = parseNumber(value);
    else if (option == "--segment") config.segmentNumbers = parseNumber(value);
    else if (option == "--task-work") config.taskWork = parseNumber(value);
    else if (option == "--chunk-work") config.chunkWork = parseNumber(value);
    else if (option == "--verify-top") config.verifyTopCount = parseNumber(value);
    else if (option == "--keep-list-max") config.keepListMax = parseNumber(value);
    else if (option == "--list-max") config.listMax = parseNumber(value);
    else throw std::runtime_error("unknown option " + option);
  }
  if (config.chainLength < 2 || config.chainLength > 62) throw std::runtime_error("H must be in [2, 62]");
  if (config.bound >= (u64{1} << 62)) throw std::runtime_error("B must be below 2^62");
  if (config.exactLimit < 128) throw std::runtime_error("exact limit must be at least 128");
  if (config.exactLimit > (u64{1} << 32)) throw std::runtime_error("exact limit must be at most 2^32");
  if (config.sieveLimit > (u64{1} << 31)) throw std::runtime_error("sieve limit must be at most 2^31");
  if (config.phaseALimit > 4000000000000ULL) throw std::runtime_error("phase A limit must be at most 4e12");
  if (config.threads > 1024) throw std::runtime_error("too many threads");
  if (config.taskWork == 0 || config.chunkWork == 0 || config.sieveSpan == 0)
    throw std::runtime_error("work sizes must be positive");
  if (config.threads < 1) throw std::runtime_error("threads must be positive");
  return config;
}

}

int main(int argc, char** argv) {
  try {
    Config config = parseArguments(argc, argv);
    omp_set_num_threads(config.threads);
    ChainSearch search(std::move(config));
    return search.run();
  } catch (const std::exception& error) {
    std::fprintf(stderr, "error: %s\n", error.what());
    return 1;
  }
}
