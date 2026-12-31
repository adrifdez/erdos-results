#include <gmpxx.h>
#include <omp.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace std;
typedef unsigned __int128 u128;
typedef __int128 i128;

static chrono::steady_clock::time_point programStart = chrono::steady_clock::now();

static double elapsedSeconds() {
  return chrono::duration<double>(chrono::steady_clock::now() - programStart).count();
}

static void fail(const string &message) {
  fprintf(stdout, "FATAL %s\n", message.c_str());
  fflush(stdout);
  exit(2);
}

static vector<int> primesUpTo(int n) {
  vector<char> composite(n + 1, 0);
  vector<int> result;
  for (int i = 2; i <= n; i++) {
    if (composite[i]) continue;
    result.push_back(i);
    for (long j = (long)i * i; j <= n; j += i) composite[j] = 1;
  }
  return result;
}

static int largestPrimeFactor(int n) {
  int largest = 1;
  for (int d = 2; (long)d * d <= n; d++) {
    while (n % d == 0) {
      largest = d;
      n /= d;
    }
  }
  if (n > 1) largest = max(largest, n);
  return largest;
}

static long topPower(int p, int n, int &exponent) {
  long power = 1;
  exponent = 0;
  while (power * p <= n) {
    power *= p;
    exponent++;
  }
  return power;
}

static mpz_class smoothScale(const vector<int> &primes, int n, int maxPrime) {
  mpz_class result = 1;
  for (int p : primes) {
    if (p > maxPrime) break;
    int exponent;
    result *= topPower(p, n, exponent);
  }
  return result;
}

static long modInverse(long value, long modulus) {
  long r0 = modulus, r1 = ((value % modulus) + modulus) % modulus;
  long s0 = 0, s1 = 1;
  while (r1 != 0) {
    long quotient = r0 / r1;
    long nextR = r0 - quotient * r1;
    r0 = r1;
    r1 = nextR;
    long nextS = s0 - quotient * s1;
    s0 = s1;
    s1 = nextS;
  }
  if (r0 != 1) fail("modInverse of non-unit");
  s0 %= modulus;
  if (s0 < 0) s0 += modulus;
  return s0;
}

static u128 mpzToU128(const mpz_class &value) {
  if (value < 0 || value >= (mpz_class(1) << 128)) fail("mpzToU128 out of range");
  mpz_class high = value >> 64;
  mpz_class low = value - (high << 64);
  return ((u128)mpz_get_ui(high.get_mpz_t()) << 64) | (u128)mpz_get_ui(low.get_mpz_t());
}

static mpz_class u128ToMpz(u128 value) {
  mpz_class result = (unsigned long)(value >> 64);
  result <<= 64;
  result += (unsigned long)(value & (u128)0xFFFFFFFFFFFFFFFFULL);
  return result;
}

static i128 mpzToI128(const mpz_class &value) {
  mpz_class magnitude = abs(value);
  if (magnitude >= (mpz_class(1) << 126)) fail("mpzToI128 out of range");
  u128 converted = mpzToU128(magnitude);
  return value < 0 ? -(i128)converted : (i128)converted;
}

static mpz_class i128ToMpz(i128 value) {
  bool negative = value < 0;
  u128 magnitude = negative ? (u128)(-value) : (u128)value;
  mpz_class result = u128ToMpz(magnitude);
  if (negative) result = -result;
  return result;
}

static long modOfI128(i128 value, long modulus) {
  i128 remainder = value % modulus;
  if (remainder < 0) remainder += modulus;
  return (long)remainder;
}

static long modOfMpz(const mpz_class &value, long modulus) {
  mpz_class remainder = value % modulus;
  if (remainder < 0) remainder += modulus;
  return remainder.get_si();
}

struct ResidueSet {
  int p;
  long power;
  int layerSize;
  vector<int> residues;
  vector<char> reachable;
  double bits;
  double filterBits;
};

static ResidueSet topLayerResidues(int p, int n, const mpz_class &fullScale) {
  ResidueSet set;
  set.p = p;
  int exponent;
  set.power = topPower(p, n, exponent);
  long base = modOfMpz(fullScale / set.power, p);
  vector<char> reachable(p, 0);
  reachable[0] = 1;
  set.layerSize = 0;
  for (long m = 1; m <= n / set.power; m++) {
    if (m % p == 0) continue;
    set.layerSize++;
    long step = base * modInverse(m % p, p) % p;
    vector<char> next = reachable;
    for (int r = 0; r < p; r++)
      if (reachable[r]) next[(r + step) % p] = 1;
    reachable = next;
  }
  set.reachable = reachable;
  for (int r = 0; r < p; r++)
    if (reachable[r]) set.residues.push_back(r);
  set.bits = log2((double)set.residues.size());
  set.filterBits = log2((double)p / set.residues.size());
  return set;
}

struct Level {
  int p;
  long power;
  bool big;
  mpz_class scale;
  vector<int> elements;
  vector<vector<uint32_t>> masks;
  vector<vector<mpz_class>> bigSums;
  vector<vector<i128>> smallSums;
};

static Level buildLevel(int p, int n, const vector<int> &primes) {
  Level level;
  level.p = p;
  int exponent;
  level.power = topPower(p, n, exponent);
  level.scale = smoothScale(primes, n, p);
  for (int m = p; m <= n; m += p)
    if (largestPrimeFactor(m) == p) level.elements.push_back(m);
  int count = level.elements.size();
  if (count > 24) fail("level too wide");
  level.big = level.scale >= (mpz_class(1) << 118);
  vector<mpz_class> values(count);
  for (int i = 0; i < count; i++) {
    if (level.scale % level.elements[i] != 0) fail("scale not divisible");
    values[i] = level.scale / level.elements[i];
  }
  long subsets = 1L << count;
  vector<mpz_class> sums(subsets);
  sums[0] = 0;
  for (long mask = 1; mask < subsets; mask++) sums[mask] = sums[mask & (mask - 1)] + values[__builtin_ctzl(mask)];
  vector<vector<uint32_t>> groups(level.power);
  for (long mask = 0; mask < subsets; mask++) groups[modOfMpz(sums[mask], level.power)].push_back((uint32_t)mask);
  level.masks.resize(level.power);
  if (level.big)
    level.bigSums.resize(level.power);
  else
    level.smallSums.resize(level.power);
  for (long r = 0; r < level.power; r++) {
    vector<uint32_t> &group = groups[r];
    sort(group.begin(), group.end(), [&](uint32_t a, uint32_t b) { return sums[a] < sums[b]; });
    level.masks[r] = group;
    for (uint32_t mask : group) {
      if (level.big)
        level.bigSums[r].push_back(sums[mask]);
      else
        level.smallSums[r].push_back(mpzToI128(sums[mask]));
    }
  }
  return level;
}

static vector<uint64_t> buildBitmapParallel(const vector<long> &values, long cap) {
  long words = cap / 64 + 1;
  vector<uint64_t> current(words, 0), next(words, 0);
  current[0] = 1;
  for (long value : values) {
    if (value > cap) continue;
    long wordShift = value / 64;
    int bitShift = value % 64;
#pragma omp parallel for schedule(static)
    for (long i = 0; i < words; i++) {
      uint64_t shifted = 0;
      if (i >= wordShift) {
        shifted = current[i - wordShift] << bitShift;
        if (bitShift && i - wordShift - 1 >= 0) shifted |= current[i - wordShift - 1] >> (64 - bitShift);
      }
      next[i] = current[i] | shifted;
    }
    current.swap(next);
  }
  return current;
}

static inline bool bitTest(const vector<uint64_t> &bits, i128 index) {
  return (bits[(long)(index >> 6)] >> (int)(index & 63)) & 1;
}

struct Problem {
  int n;
  vector<int> primes;
  mpz_class fullScale;
  mpz_class claimScaled;
  mpz_class windowLimit;
  int bitmapPrime;
  mpz_class bitmapScale;
  long bitmapCap;
  vector<long> bitmapItems;
  vector<uint64_t> bitmap;
  vector<Level> levels;
  int bottomPrime;
  vector<Level> reconstructionLevels;
  vector<int> bottomElements;
  vector<long> bottomValues;
  long bottomCap;
  vector<vector<uint64_t>> prefixBitmaps;
  vector<ResidueSet> restricted;
};

static vector<mpz_class> stageOne(Problem &problem, double budgetBits, long &pairCount, long &exactCount) {
  vector<ResidueSet> sorted = problem.restricted;
  sort(sorted.begin(), sorted.end(), [](const ResidueSet &a, const ResidueSet &b) {
    return a.filterBits / max(a.bits, 1e-9) > b.filterBits / max(b.bits, 1e-9);
  });
  vector<ResidueSet> chosen, filters;
  double totalBits = 0;
  mpz_class modulus = 1;
  for (ResidueSet &set : sorted) {
    bool needMore = modulus <= 8 * problem.windowLimit;
    if (totalBits + set.bits <= budgetBits || needMore) {
      chosen.push_back(set);
      totalBits += set.bits;
      modulus *= set.p;
    } else {
      filters.push_back(set);
    }
  }
  double windowBits = log2(max(1.0, 2 * problem.windowLimit.get_d()));
  while (!filters.empty() && totalBits + windowBits - log2(modulus.get_d()) > 24 && totalBits + filters.front().bits <= 52) {
    chosen.push_back(filters.front());
    totalBits += filters.front().bits;
    modulus *= filters.front().p;
    filters.erase(filters.begin());
  }
  printf("stage1 enumerated primes:");
  for (ResidueSet &set : chosen) printf(" %d(%zu)", set.p, set.residues.size());
  printf("\nstage1 filter primes:");
  for (ResidueSet &set : filters) printf(" %d(%zu)", set.p, set.residues.size());
  printf("\nstage1 enumeration bits %.2f modulus bits %.1f window bits %.1f\n", totalBits,
         log2(modulus.get_d()), log2(max(1.0, 2 * problem.windowLimit.get_d())));
  fflush(stdout);
  int count = chosen.size();
  vector<mpz_class> basis(count);
  vector<vector<u128>> fixedValues(count);
  for (int i = 0; i < count; i++) {
    int p = chosen[i].p;
    mpz_class cofactor = modulus / p;
    long inverse = modInverse(modOfMpz(cofactor, p), p);
    basis[i] = cofactor * inverse;
    for (int residue : chosen[i].residues) {
      long numerator = (long)residue * inverse % p;
      mpz_class fixedPoint = (mpz_class(numerator) << 128) / p;
      fixedValues[i].push_back(mpzToU128(fixedPoint));
    }
  }
  mpz_class omegaExact = (problem.windowLimit << 128) / modulus + count + 3;
  bool acceptAll = omegaExact >= (mpz_class(1) << 126);
  u128 omega = acceptAll ? 0 : mpzToU128(omegaExact);
  u128 width = 2 * omega;
  vector<int> halfOne, halfTwo;
  vector<int> order(count);
  for (int i = 0; i < count; i++) order[i] = i;
  sort(order.begin(), order.end(), [&](int a, int b) { return chosen[a].bits > chosen[b].bits; });
  double bitsOne = 0, bitsTwo = 0;
  for (int index : order) {
    if (bitsOne <= bitsTwo) {
      halfOne.push_back(index);
      bitsOne += chosen[index].bits;
    } else {
      halfTwo.push_back(index);
      bitsTwo += chosen[index].bits;
    }
  }
  auto generate = [&](const vector<int> &half, vector<u128> &values, vector<uint64_t> &codes) {
    values.assign(1, 0);
    codes.assign(1, 0);
    for (int index : half) {
      size_t radix = chosen[index].residues.size();
      vector<u128> nextValues;
      vector<uint64_t> nextCodes;
      nextValues.reserve(values.size() * radix);
      nextCodes.reserve(values.size() * radix);
      for (size_t j = 0; j < values.size(); j++) {
        for (size_t digit = 0; digit < radix; digit++) {
          nextValues.push_back(values[j] + fixedValues[index][digit]);
          nextCodes.push_back(codes[j] * radix + digit);
        }
      }
      values.swap(nextValues);
      codes.swap(nextCodes);
    }
  };
  auto decode = [&](const vector<int> &half, uint64_t code, vector<int> &residueByIndex) {
    for (int position = (int)half.size() - 1; position >= 0; position--) {
      int index = half[position];
      size_t radix = chosen[index].residues.size();
      residueByIndex[index] = chosen[index].residues[code % radix];
      code /= radix;
    }
  };
  vector<u128> valuesOne, valuesTwo;
  vector<uint64_t> codesOne, codesTwo;
  generate(halfOne, valuesOne, codesOne);
  generate(halfTwo, valuesTwo, codesTwo);
  vector<size_t> permutation(valuesTwo.size());
  for (size_t i = 0; i < permutation.size(); i++) permutation[i] = i;
  sort(permutation.begin(), permutation.end(), [&](size_t a, size_t b) { return valuesTwo[a] < valuesTwo[b]; });
  vector<u128> sortedValues(valuesTwo.size());
  vector<uint64_t> sortedCodes(valuesTwo.size());
  for (size_t i = 0; i < permutation.size(); i++) {
    sortedValues[i] = valuesTwo[permutation[i]];
    sortedCodes[i] = codesTwo[permutation[i]];
  }
  printf("stage1 list sizes %zu x %zu acceptAll %d time %.1f\n", valuesOne.size(), sortedValues.size(), (int)acceptAll,
         elapsedSeconds());
  fflush(stdout);
  vector<pair<uint64_t, uint64_t>> pairs;
  size_t sizeTwo = sortedValues.size();
#pragma omp parallel
  {
    vector<pair<uint64_t, uint64_t>> local;
#pragma omp for schedule(dynamic, 4096)
    for (size_t i = 0; i < valuesOne.size(); i++) {
      if (acceptAll) {
        for (size_t j = 0; j < sizeTwo; j++) local.push_back({codesOne[i], sortedCodes[j]});
        continue;
      }
      u128 low = (u128)0 - valuesOne[i] - omega;
      size_t start = lower_bound(sortedValues.begin(), sortedValues.end(), low) - sortedValues.begin();
      for (size_t step = 0; step < sizeTwo; step++) {
        size_t j = (start + step) % sizeTwo;
        u128 offset = sortedValues[j] - low;
        if (offset > width) break;
        local.push_back({codesOne[i], sortedCodes[j]});
      }
    }
#pragma omp critical
    pairs.insert(pairs.end(), local.begin(), local.end());
  }
  pairCount = pairs.size();
  printf("stage1 pairs in approximate window %zu time %.1f\n", pairs.size(), elapsedSeconds());
  fflush(stdout);
  mpz_class half = modulus / 2;
  vector<mpz_class> survivors;
  long exactTotal = 0;
#pragma omp parallel
  {
    vector<mpz_class> local;
    long localExact = 0;
    vector<int> residueByIndex(count);
#pragma omp for schedule(dynamic, 1024)
    for (size_t t = 0; t < pairs.size(); t++) {
      decode(halfOne, pairs[t].first, residueByIndex);
      decode(halfTwo, pairs[t].second, residueByIndex);
      mpz_class combined = 0;
      for (int i = 0; i < count; i++) combined += basis[i] * residueByIndex[i];
      combined %= modulus;
      if (combined > half) combined -= modulus;
      mpz_class first = combined - modulus * ((combined + problem.windowLimit) / modulus);
      while (first - modulus >= -problem.windowLimit) first -= modulus;
      while (first < -problem.windowLimit) first += modulus;
      for (mpz_class d = first; d <= problem.windowLimit; d += modulus) {
        if (d == 0) continue;
        localExact++;
        bool passes = true;
        for (ResidueSet &set : problem.restricted) {
          if (!set.reachable[modOfMpz(d, set.p)]) {
            passes = false;
            break;
          }
        }
        if (passes) local.push_back(d);
      }
    }
#pragma omp critical
    {
      survivors.insert(survivors.end(), local.begin(), local.end());
      exactTotal += localExact;
    }
  }
  exactCount = exactTotal;
  sort(survivors.begin(), survivors.end(), [](const mpz_class &a, const mpz_class &b) {
    int c = cmp(abs(a), abs(b));
    if (c != 0) return c < 0;
    return a < b;
  });
  survivors.erase(unique(survivors.begin(), survivors.end()), survivors.end());
  return survivors;
}

struct SearchOutcome {
  bool found;
  long leaves;
  vector<uint32_t> masks;
  i128 bottomTarget;
};

struct SmallState {
  i128 target;
  vector<uint32_t> masks;
};

static bool depthSearch(const Problem &problem, const vector<i128> &bounds, int level, i128 target,
                        vector<uint32_t> &masks, long &leaves, const atomic<bool> &stopFlag, i128 &bottomTarget) {
  int levelCount = problem.levels.size();
  if (level == levelCount) {
    leaves++;
    if (target >= 0 && target <= bounds[levelCount] && target <= problem.bitmapCap && bitTest(problem.bitmap, target)) {
      bottomTarget = target;
      return true;
    }
    return false;
  }
  if ((leaves & 0xFFFF) == 0 && stopFlag.load(memory_order_relaxed)) return false;
  const Level &current = problem.levels[level];
  long residue = modOfI128(target, current.power);
  const vector<i128> &sums = current.smallSums[residue];
  const vector<uint32_t> &groupMasks = current.masks[residue];
  i128 nextBound = bounds[level + 1];
  for (size_t j = 0; j < sums.size(); j++) {
    if (sums[j] > target) break;
    i128 nextTarget = (target - sums[j]) / current.power;
    if (nextTarget > nextBound) continue;
    masks[level] = groupMasks[j];
    if (depthSearch(problem, bounds, level + 1, nextTarget, masks, leaves, stopFlag, bottomTarget)) return true;
  }
  return false;
}

static SearchOutcome feasibility(const Problem &problem, const mpz_class &d, int threads) {
  SearchOutcome outcome;
  outcome.found = false;
  outcome.leaves = 0;
  int levelCount = problem.levels.size();
  mpz_class total = problem.fullScale + d;
  vector<mpz_class> bigBounds(levelCount + 1);
  vector<i128> bounds(levelCount + 1, 0);
  for (int i = 0; i <= levelCount; i++) {
    mpz_class scale = i < levelCount ? problem.levels[i].scale : problem.bitmapScale;
    bigBounds[i] = scale * total / problem.fullScale;
    if (i == levelCount || !problem.levels[i].big) bounds[i] = mpzToI128(bigBounds[i]);
  }
  vector<pair<mpz_class, vector<uint32_t>>> bigStates;
  bigStates.push_back({total, {}});
  int level = 0;
  while (level < levelCount && problem.levels[level].big) {
    const Level &current = problem.levels[level];
    vector<pair<mpz_class, vector<uint32_t>>> nextStates;
    for (auto &state : bigStates) {
      long residue = modOfMpz(state.first, current.power);
      const vector<mpz_class> &sums = current.bigSums[residue];
      for (size_t j = 0; j < sums.size(); j++) {
        if (sums[j] > state.first) break;
        mpz_class nextTarget = (state.first - sums[j]) / current.power;
        if (nextTarget > bigBounds[level + 1]) continue;
        vector<uint32_t> masks = state.second;
        masks.push_back(current.masks[residue][j]);
        nextStates.push_back({nextTarget, masks});
      }
    }
    bigStates.swap(nextStates);
    level++;
  }
  vector<SmallState> states;
  for (auto &state : bigStates) states.push_back({mpzToI128(state.first), state.second});
  while (level < levelCount && states.size() < 3000 && !states.empty()) {
    const Level &current = problem.levels[level];
    vector<SmallState> nextStates;
    for (SmallState &state : states) {
      long residue = modOfI128(state.target, current.power);
      const vector<i128> &sums = current.smallSums[residue];
      for (size_t j = 0; j < sums.size(); j++) {
        if (sums[j] > state.target) break;
        i128 nextTarget = (state.target - sums[j]) / current.power;
        if (nextTarget > bounds[level + 1]) continue;
        SmallState next;
        next.target = nextTarget;
        next.masks = state.masks;
        next.masks.push_back(current.masks[residue][j]);
        nextStates.push_back(next);
      }
    }
    states.swap(nextStates);
    level++;
  }
  int splitLevel = level;
  atomic<bool> stopFlag(false);
  long totalLeaves = 0;
#pragma omp parallel for schedule(dynamic, 1) num_threads(threads) reduction(+ : totalLeaves)
  for (size_t s = 0; s < states.size(); s++) {
    if (stopFlag.load()) continue;
    vector<uint32_t> masks(levelCount, 0);
    for (int i = 0; i < splitLevel; i++) masks[i] = states[s].masks[i];
    long leaves = 0;
    i128 bottomTarget = 0;
    bool found = depthSearch(problem, bounds, splitLevel, states[s].target, masks, leaves, stopFlag, bottomTarget);
    totalLeaves += leaves;
    if (found) {
#pragma omp critical
      {
        if (!stopFlag.load()) {
          stopFlag.store(true);
          outcome.found = true;
          outcome.masks = masks;
          outcome.bottomTarget = bottomTarget;
        }
      }
    }
  }
  outcome.leaves = totalLeaves;
  return outcome;
}

static bool reconstructionSearch(const Problem &problem, size_t level, i128 target, vector<int> &chosen) {
  if (level == problem.reconstructionLevels.size()) {
    if (target < 0 || target > problem.bottomCap) return false;
    const vector<uint64_t> &last = problem.prefixBitmaps.back();
    if (!bitTest(last, target)) return false;
    vector<int> picked;
    long remaining = (long)target;
    for (size_t i = problem.bottomValues.size(); i >= 1; i--) {
      if (bitTest(problem.prefixBitmaps[i - 1], remaining)) continue;
      picked.push_back(problem.bottomElements[i - 1]);
      remaining -= problem.bottomValues[i - 1];
    }
    if (remaining != 0) fail("prefix backtrack failed");
    chosen.insert(chosen.end(), picked.begin(), picked.end());
    return true;
  }
  const Level &current = problem.reconstructionLevels[level];
  long residue = modOfI128(target, current.power);
  for (size_t j = 0; j < current.smallSums[residue].size(); j++) {
    i128 sum = current.smallSums[residue][j];
    if (sum > target) break;
    i128 nextTarget = (target - sum) / current.power;
    vector<int> attempt = chosen;
    uint32_t mask = current.masks[residue][j];
    for (size_t b = 0; b < current.elements.size(); b++)
      if (mask >> b & 1) attempt.push_back(current.elements[b]);
    if (reconstructionSearch(problem, level + 1, nextTarget, attempt)) {
      chosen = attempt;
      return true;
    }
  }
  return false;
}

static mpz_class reduceFractionDenominator(const mpz_class &numerator, const mpz_class &denominator,
                                           mpz_class &reducedNumerator) {
  mpz_class divisor;
  mpz_gcd(divisor.get_mpz_t(), numerator.get_mpz_t(), denominator.get_mpz_t());
  reducedNumerator = numerator / divisor;
  return denominator / divisor;
}

int main(int argc, char **argv) {
  if (argc < 4) {
    printf("usage: delta311 N claimNumerator/claimDenominator windowFactor [budgetBits] [threads] [bitmapLimit]\n");
    return 1;
  }
  Problem problem;
  problem.n = atoi(argv[1]);
  string claimText = argv[2];
  size_t slash = claimText.find('/');
  mpz_class claimNumerator(claimText.substr(0, slash)), claimDenominator(claimText.substr(slash + 1));
  double windowFactor = atof(argv[3]);
  double budgetBits = argc > 4 ? atof(argv[4]) : 44;
  int threads = argc > 5 ? atoi(argv[5]) : 6;
  double bitmapLimit = argc > 6 ? atof(argv[6]) : 8e9;
  bool evaluateAll = argc > 7 && string(argv[7]) == "all";
  omp_set_num_threads(threads);
  int n = problem.n;
  problem.primes = primesUpTo(n);
  problem.fullScale = smoothScale(problem.primes, n, n);
  mpz_class claimProduct = claimNumerator * problem.fullScale;
  if (claimProduct % claimDenominator != 0) printf("WARNING claim times L is not an integer\n");
  problem.claimScaled = claimProduct / claimDenominator;
  mpz_class windowNumerator = (mpz_class)(long)(windowFactor * 1000000);
  problem.windowLimit = problem.claimScaled * windowNumerator / 1000000;
  printf("N %d\nL %s\nclaim*L %s\nwindow |D| <= %s\n", n, problem.fullScale.get_str().c_str(),
         problem.claimScaled.get_str().c_str(), problem.windowLimit.get_str().c_str());
  for (int p : problem.primes) {
    ResidueSet set = topLayerResidues(p, n, problem.fullScale);
    if ((int)set.residues.size() < p) problem.restricted.push_back(set);
  }
  problem.bitmapPrime = 2;
  for (int p : problem.primes)
    if (smoothScale(problem.primes, n, p).get_d() <= bitmapLimit) problem.bitmapPrime = p;
  problem.bitmapScale = smoothScale(problem.primes, n, problem.bitmapPrime);
  mpz_class capExact = problem.bitmapScale * (problem.fullScale + problem.windowLimit) / problem.fullScale;
  problem.bitmapCap = capExact.get_si();
  for (int m = 1; m <= n; m++)
    if (largestPrimeFactor(m) <= problem.bitmapPrime) {
      mpz_class value = problem.bitmapScale / m;
      problem.bitmapItems.push_back(value.get_si());
    }
  for (int i = (int)problem.primes.size() - 1; i >= 0; i--) {
    int p = problem.primes[i];
    if (p <= problem.bitmapPrime) break;
    problem.levels.push_back(buildLevel(p, n, problem.primes));
  }
  problem.bottomPrime = 1;
  for (int p : problem.primes) {
    if (p > problem.bitmapPrime) break;
    double scale = smoothScale(problem.primes, n, p).get_d();
    long smoothCount = 0;
    for (int m = 1; m <= n; m++)
      if (largestPrimeFactor(m) <= p) smoothCount++;
    if (scale <= 4e8 && (smoothCount + 1) * scale / 8 <= 6e9) problem.bottomPrime = p;
  }
  for (int i = (int)problem.primes.size() - 1; i >= 0; i--) {
    int p = problem.primes[i];
    if (p > problem.bitmapPrime) continue;
    if (p <= problem.bottomPrime) break;
    problem.reconstructionLevels.push_back(buildLevel(p, n, problem.primes));
  }
  mpz_class bottomScale = smoothScale(problem.primes, n, problem.bottomPrime);
  mpz_class bottomCapExact = bottomScale * (problem.fullScale + problem.windowLimit) / problem.fullScale;
  problem.bottomCap = bottomCapExact.get_si();
  for (int m = 1; m <= n; m++)
    if (largestPrimeFactor(m) <= problem.bottomPrime) {
      problem.bottomElements.push_back(m);
      mpz_class value = bottomScale / m;
      problem.bottomValues.push_back(value.get_si());
    }
  printf("bitmap prime %d scale %s cap %ld items %zu; upper levels %zu; bottom prime %d cap %ld items %zu\n",
         problem.bitmapPrime, problem.bitmapScale.get_str().c_str(), problem.bitmapCap, problem.bitmapItems.size(),
         problem.levels.size(), problem.bottomPrime, problem.bottomCap, problem.bottomValues.size());
  for (Level &level : problem.levels)
    printf("  level p=%d power=%ld width=%zu big=%d\n", level.p, level.power, level.elements.size(), (int)level.big);
  fflush(stdout);
  long pairCount = 0, exactCount = 0;
  vector<mpz_class> survivors = stageOne(problem, budgetBits, pairCount, exactCount);
  printf("stage1 exact candidates in window %ld, after all residue filters %zu, time %.1f\n", exactCount,
         survivors.size(), elapsedSeconds());
  for (size_t i = 0; i < survivors.size() && (i < 50 || evaluateAll); i++)
    printf("  survivor %zu D=%s\n", i, survivors[i].get_str().c_str());
  fflush(stdout);
  problem.bitmap = buildBitmapParallel(problem.bitmapItems, problem.bitmapCap);
  printf("bitmap built time %.1f\n", elapsedSeconds());
  {
    vector<uint64_t> prefix((problem.bottomCap / 64) + 1, 0);
    prefix[0] = 1;
    problem.prefixBitmaps.push_back(prefix);
    for (long value : problem.bottomValues) {
      vector<uint64_t> next = problem.prefixBitmaps.back();
      if (value <= problem.bottomCap) {
        long wordShift = value / 64;
        int bitShift = value % 64;
        const vector<uint64_t> &previous = problem.prefixBitmaps.back();
        for (long i = (long)next.size() - 1; i >= wordShift; i--) {
          uint64_t shifted = previous[i - wordShift] << bitShift;
          if (bitShift && i - wordShift - 1 >= 0) shifted |= previous[i - wordShift - 1] >> (64 - bitShift);
          next[i] |= shifted;
        }
      }
      problem.prefixBitmaps.push_back(next);
    }
  }
  printf("prefix bitmaps built time %.1f\n", elapsedSeconds());
  fflush(stdout);
  bool foundMinimum = false;
  mpz_class minimum;
  for (size_t i = 0; i < survivors.size(); i++) {
    const mpz_class &d = survivors[i];
    double start = elapsedSeconds();
    SearchOutcome outcome = feasibility(problem, d, threads);
    printf("candidate D=%s |D|%sclaim*L feasible=%d leaves=%ld time %.1fs\n", d.get_str().c_str(),
           abs(d) < problem.claimScaled ? "<" : (abs(d) == problem.claimScaled ? "=" : ">"), (int)outcome.found,
           outcome.leaves, elapsedSeconds() - start);
    fflush(stdout);
    if (!outcome.found) continue;
    vector<int> witness;
    for (size_t level = 0; level < problem.levels.size(); level++)
      for (size_t b = 0; b < problem.levels[level].elements.size(); b++)
        if (outcome.masks[level] >> b & 1) witness.push_back(problem.levels[level].elements[b]);
    vector<int> smoothPart;
    if (!reconstructionSearch(problem, 0, outcome.bottomTarget, smoothPart)) fail("reconstruction failed");
    witness.insert(witness.end(), smoothPart.begin(), smoothPart.end());
    sort(witness.begin(), witness.end());
    mpz_class check = 0;
    for (int m : witness) check += problem.fullScale / m;
    mpz_class excess = check - problem.fullScale;
    bool distinct = adjacent_find(witness.begin(), witness.end()) == witness.end();
    printf("witness check: sum L/n - L = %s, equals D: %d, distinct %d, size %zu\n", excess.get_str().c_str(),
           (int)(excess == d), (int)distinct, witness.size());
    if (excess != d || !distinct) fail("witness does not reproduce D");
    printf("witness:");
    for (int m : witness) printf(" %d", m);
    printf("\n");
    if (!foundMinimum) {
      foundMinimum = true;
      minimum = abs(d);
    }
    if (!evaluateAll) break;
  }
  if (!foundMinimum) {
    printf("RESULT N=%d no feasible D with 0<|D|<=window\n", n);
    return 0;
  }
  mpz_class reducedNumerator;
  mpz_class reducedDenominator = reduceFractionDenominator(minimum, problem.fullScale, reducedNumerator);
  const char *verdict = minimum == problem.claimScaled ? "MATCHES_CLAIM"
                        : minimum < problem.claimScaled ? "SMALLER_THAN_CLAIM"
                                                        : "LARGER_THAN_CLAIM";
  printf("RESULT N=%d delta=%s/%s %s total time %.1f\n", n, reducedNumerator.get_str().c_str(),
         reducedDenominator.get_str().c_str(), verdict, elapsedSeconds());
  return 0;
}
