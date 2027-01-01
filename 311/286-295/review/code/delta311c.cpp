#include <gmp.h>
#include <gmpxx.h>
#include <omp.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <parallel/algorithm>
#include <string>
#include <vector>

using namespace std;

static const int LIMBS = 6;

struct Wide {
  uint64_t limb[LIMBS];
};

struct StoredEntry {
  Wide value;
  uint32_t code;
};

static chrono::steady_clock::time_point startTime = chrono::steady_clock::now();

static double seconds() { return chrono::duration<double>(chrono::steady_clock::now() - startTime).count(); }

[[noreturn]] static void abortRun(const string &reason) {
  printf("FATAL %s\n", reason.c_str());
  fflush(stdout);
  exit(3);
}

static inline int compareWide(const Wide &a, const Wide &b) {
  for (int i = LIMBS - 1; i >= 0; i--)
    if (a.limb[i] != b.limb[i]) return a.limb[i] < b.limb[i] ? -1 : 1;
  return 0;
}

static inline Wide plusWide(const Wide &a, const Wide &b) {
  Wide result;
  unsigned __int128 carry = 0;
  for (int i = 0; i < LIMBS; i++) {
    carry += (unsigned __int128)a.limb[i] + b.limb[i];
    result.limb[i] = (uint64_t)carry;
    carry >>= 64;
  }
  return result;
}

static inline Wide minusWide(const Wide &a, const Wide &b) {
  Wide result;
  uint64_t borrow = 0;
  for (int i = 0; i < LIMBS; i++) {
    uint64_t lhs = a.limb[i];
    uint64_t rhs = b.limb[i];
    uint64_t difference = lhs - rhs - borrow;
    borrow = (lhs < rhs || (lhs == rhs && borrow)) ? 1 : 0;
    result.limb[i] = difference;
  }
  return result;
}

static inline Wide plusModulo(const Wide &a, const Wide &b, const Wide &modulus) {
  Wide sum = plusWide(a, b);
  if (compareWide(sum, modulus) >= 0) sum = minusWide(sum, modulus);
  return sum;
}

static Wide wideFrom(const mpz_class &value) {
  if (value < 0) abortRun("negative value in wideFrom");
  if (mpz_sizeinbase(value.get_mpz_t(), 2) > 64 * LIMBS - 2) abortRun("value too wide");
  Wide result;
  memset(result.limb, 0, sizeof(result.limb));
  size_t written = 0;
  mpz_export(result.limb, &written, -1, sizeof(uint64_t), 0, 0, value.get_mpz_t());
  return result;
}

static mpz_class mpzFrom(const Wide &value) {
  mpz_class result;
  mpz_import(result.get_mpz_t(), LIMBS, -1, sizeof(uint64_t), 0, 0, value.limb);
  return result;
}

static inline uint64_t residueOf(const Wide &value, uint64_t p) {
  return mpn_mod_1((const mp_limb_t *)value.limb, LIMBS, p);
}

static inline uint64_t topBits(const Wide &value, int shift) {
  int word = shift / 64;
  int bit = shift % 64;
  uint64_t low = value.limb[word] >> bit;
  if (bit != 0 && word + 1 < LIMBS) low |= value.limb[word + 1] << (64 - bit);
  return low;
}

struct Restriction {
  int p;
  vector<char> allowed;
  vector<int> residues;
  double enumerationBits;
  double filterBits;
};

static vector<int> sievePrimes(int limit) {
  vector<char> marked(limit + 1, 0);
  vector<int> primes;
  for (int i = 2; i <= limit; i++) {
    if (marked[i]) continue;
    primes.push_back(i);
    for (long j = (long)i * i; j <= limit; j += i) marked[j] = 1;
  }
  return primes;
}

int main(int argc, char **argv) {
  if (argc < 7) {
    printf("usage: delta311c N num/den windowFactor targetHitsLog2 maxEnumerationBits threads [ratio|prime] [none|skipN|shift]\n");
    return 1;
  }
  int n = atoi(argv[1]);
  string claimText = argv[2];
  size_t slash = claimText.find('/');
  if (slash == string::npos) abortRun("claim must be num/den");
  mpz_class claimNumerator(claimText.substr(0, slash)), claimDenominator(claimText.substr(slash + 1));
  string windowText = argv[3];
  mpz_class windowNumerator, windowDenominator = 1;
  size_t windowSlash = windowText.find('/');
  if (windowSlash == string::npos)
    windowNumerator = mpz_class(windowText);
  else {
    windowNumerator = mpz_class(windowText.substr(0, windowSlash));
    windowDenominator = mpz_class(windowText.substr(windowSlash + 1));
  }
  double targetHitsLog2 = atof(argv[4]);
  double maxEnumerationBits = atof(argv[5]);
  int threads = atoi(argv[6]);
  string rule = argc > 7 ? argv[7] : "ratio";
  string mutant = argc > 8 ? argv[8] : "none";
  omp_set_num_threads(threads);

  vector<int> primes = sievePrimes(n);
  mpz_class scale = 1;
  for (int p : primes) {
    long power = p;
    while (power * p <= n) power *= p;
    scale *= power;
  }
  mpz_class iteratedLcm = 1;
  for (int m = 1; m <= n; m++) mpz_lcm_ui(iteratedLcm.get_mpz_t(), iteratedLcm.get_mpz_t(), m);
  if (iteratedLcm != scale) abortRun("prime-power product differs from lcm(1..N)");

  mpz_class claimTimesScale = claimNumerator * scale;
  bool claimIntegral = claimTimesScale % claimDenominator == 0;
  mpz_class window = claimTimesScale * windowNumerator / (claimDenominator * windowDenominator);
  printf("N %d\nL %s\nclaim*L %s%s\nwindow |D| <= %s\nrule %s mutant %s threads %d\n", n, scale.get_str().c_str(),
         mpz_class(claimTimesScale / claimDenominator).get_str().c_str(), claimIntegral ? "" : " (claim*L not integral)",
         window.get_str().c_str(), rule.c_str(), mutant.c_str(), threads);

  vector<Restriction> restricted;
  for (int p : primes) {
    vector<char> allowed(p, 0);
    allowed[0] = 1;
    for (int m = 1; m <= n; m++) {
      if (mutant == "skipN" && m == n) continue;
      mpz_class quotient = scale / m;
      unsigned long step = mpz_fdiv_ui(quotient.get_mpz_t(), p);
      if (step == 0) continue;
      vector<char> next = allowed;
      for (int r = 0; r < p; r++)
        if (allowed[r]) next[(r + step) % p] = 1;
      allowed.swap(next);
    }
    Restriction restriction;
    restriction.p = p;
    for (int r = 0; r < p; r++)
      if (allowed[r]) restriction.residues.push_back(r);
    if ((int)restriction.residues.size() == p) continue;
    restriction.allowed = allowed;
    restriction.enumerationBits = log2((double)restriction.residues.size());
    restriction.filterBits = log2((double)p / restriction.residues.size());
    restricted.push_back(restriction);
  }
  if (mutant == "shift") {
    Restriction &largest = restricted.back();
    vector<char> shifted(largest.p, 0);
    for (int &r : largest.residues) {
      r = (r + 1) % largest.p;
      shifted[r] = 1;
    }
    sort(largest.residues.begin(), largest.residues.end());
    largest.allowed = shifted;
  }
  double totalFilterBits = 0;
  printf("restricted primes (%zu):", restricted.size());
  for (Restriction &restriction : restricted) {
    printf(" %d(%zu)", restriction.p, restriction.residues.size());
    totalFilterBits += restriction.filterBits;
  }
  double windowBits = log2(2 * window.get_d() + 1);
  printf("\ntotal filter bits %.2f window bits %.2f expected survivors %.3g\n", totalFilterBits, windowBits,
         exp2(windowBits - totalFilterBits));

  vector<int> order(restricted.size());
  for (size_t i = 0; i < order.size(); i++) order[i] = i;
  if (rule == "ratio") {
    sort(order.begin(), order.end(), [&](int a, int b) {
      double ka = restricted[a].filterBits / restricted[a].enumerationBits;
      double kb = restricted[b].filterBits / restricted[b].enumerationBits;
      if (ka != kb) return ka > kb;
      return restricted[a].p > restricted[b].p;
    });
  } else if (rule == "prime") {
    sort(order.begin(), order.end(), [&](int a, int b) {
      if (restricted[a].residues.size() != restricted[b].residues.size())
        return restricted[a].residues.size() < restricted[b].residues.size();
      return restricted[a].p > restricted[b].p;
    });
  } else {
    abortRun("unknown rule");
  }
  vector<int> enumerated, filterOnly;
  double enumerationBits = 0, enumeratedFilterBits = 0;
  mpz_class modulus = 1;
  for (int index : order) {
    Restriction &restriction = restricted[index];
    bool moduloTooSmall = modulus <= 2 * window + 1;
    bool hitsTooMany = windowBits - enumeratedFilterBits > targetHitsLog2;
    bool budgetLeft = enumerationBits + restriction.enumerationBits <= maxEnumerationBits;
    if (moduloTooSmall || (hitsTooMany && budgetLeft)) {
      enumerated.push_back(index);
      enumerationBits += restriction.enumerationBits;
      enumeratedFilterBits += restriction.filterBits;
      modulus *= restriction.p;
    } else {
      filterOnly.push_back(index);
    }
  }
  if (modulus <= 2 * window + 1) abortRun("product of restricted primes does not exceed window width");
  printf("enumerated primes:");
  for (int index : enumerated) printf(" %d(%zu)", restricted[index].p, restricted[index].residues.size());
  printf("\nfilter-only primes:");
  for (int index : filterOnly) printf(" %d(%zu)", restricted[index].p, restricted[index].residues.size());
  printf("\nenumeration bits %.2f modulus bits %.2f expected hits 2^%.2f\n", enumerationBits,
         log2(modulus.get_d()), windowBits - enumeratedFilterBits);
  fflush(stdout);

  Wide modulusWide = wideFrom(modulus);
  Wide windowWide = wideFrom(window);
  int modulusBitLength = mpz_sizeinbase(modulus.get_mpz_t(), 2);

  vector<int> enumeratedBySize = enumerated;
  sort(enumeratedBySize.begin(), enumeratedBySize.end(), [&](int a, int b) {
    if (restricted[a].residues.size() != restricted[b].residues.size())
      return restricted[a].residues.size() > restricted[b].residues.size();
    return restricted[a].p < restricted[b].p;
  });
  double storedTargetBits = min(25.0, floor(enumerationBits / 2));
  vector<int> storedHalf, streamedHalf;
  double storedBits = 0;
  for (int index : enumeratedBySize) {
    if (storedBits + restricted[index].enumerationBits <= storedTargetBits + 1e-9) {
      storedHalf.push_back(index);
      storedBits += restricted[index].enumerationBits;
    } else {
      streamedHalf.push_back(index);
    }
  }

  auto contributions = [&](int index) {
    Restriction &restriction = restricted[index];
    mpz_class cofactor = modulus / restriction.p;
    mpz_class inverse;
    mpz_class cofactorModP = cofactor % restriction.p;
    if (mpz_invert(inverse.get_mpz_t(), cofactorModP.get_mpz_t(), mpz_class(restriction.p).get_mpz_t()) == 0)
      abortRun("no inverse");
    mpz_class basis = cofactor * inverse % modulus;
    vector<Wide> values;
    for (int r : restriction.residues) values.push_back(wideFrom(basis * r % modulus));
    return values;
  };

  vector<vector<Wide>> storedContributions, streamedContributions;
  for (int index : storedHalf) storedContributions.push_back(contributions(index));
  for (int index : streamedHalf) streamedContributions.push_back(contributions(index));

  vector<StoredEntry> stored(1);
  memset(&stored[0], 0, sizeof(StoredEntry));
  for (size_t level = 0; level < storedHalf.size(); level++) {
    size_t radix = storedContributions[level].size();
    vector<StoredEntry> next(stored.size() * radix);
#pragma omp parallel for schedule(static)
    for (size_t i = 0; i < stored.size(); i++) {
      for (size_t digit = 0; digit < radix; digit++) {
        StoredEntry &entry = next[i * radix + digit];
        entry.value = plusModulo(stored[i].value, storedContributions[level][digit], modulusWide);
        entry.code = (uint32_t)(i * radix + digit);
      }
    }
    stored.swap(next);
  }
  if (stored.size() >= (1ULL << 32)) abortRun("stored half too large");
  __gnu_parallel::sort(stored.begin(), stored.end(),
                       [](const StoredEntry &a, const StoredEntry &b) { return compareWide(a.value, b.value) < 0; });
  int directoryBits = 1;
  while ((1ULL << directoryBits) < stored.size()) directoryBits++;
  int directoryShift = max(0, modulusBitLength - directoryBits);
  size_t directorySize = ((size_t)1 << (modulusBitLength - directoryShift)) + 1;
  vector<uint32_t> directory(directorySize + 1, (uint32_t)stored.size());
  {
    size_t position = 0;
    for (size_t bucket = 0; bucket <= directorySize; bucket++) {
      while (position < stored.size() && topBits(stored[position].value, directoryShift) < bucket) position++;
      directory[bucket] = (uint32_t)position;
    }
  }
  size_t streamedTotal = 1;
  for (auto &level : streamedContributions) streamedTotal *= level.size();
  printf("stored list %zu entries (%.1f bits), streamed list %zu tuples, directory 2^%d buckets, build time %.1f\n",
         stored.size(), storedBits, streamedTotal, modulusBitLength - directoryShift, seconds());
  fflush(stdout);

  vector<uint64_t> modulusResidue(restricted.size());
  for (size_t i = 0; i < restricted.size(); i++) modulusResidue[i] = residueOf(modulusWide, restricted[i].p);
  vector<int> filterOrder = filterOnly;
  sort(filterOrder.begin(), filterOrder.end(),
       [&](int a, int b) { return restricted[a].filterBits > restricted[b].filterBits; });

  size_t streamedLevels = streamedContributions.size();
  vector<size_t> streamedRadix(streamedLevels);
  for (size_t j = 0; j < streamedLevels; j++) streamedRadix[j] = streamedContributions[j].size();
  size_t chunk = 1 << 14;
  size_t chunkCount = (streamedTotal + chunk - 1) / chunk;

  long long totalHits = 0, zeroHits = 0, selfCheckFailures = 0;
  vector<mpz_class> survivors;
#pragma omp parallel
  {
    long long hits = 0, zeros = 0, failures = 0;
    vector<mpz_class> localSurvivors;
    vector<size_t> digits(streamedLevels);
    vector<Wide> prefix(streamedLevels + 1);
    vector<int> storedDigits(storedHalf.size());
#pragma omp for schedule(dynamic, 1)
    for (size_t c = 0; c < chunkCount; c++) {
      size_t first = c * chunk;
      size_t last = min(streamedTotal, first + chunk);
      size_t remainder = first;
      for (size_t j = streamedLevels; j-- > 0;) {
        digits[j] = remainder % streamedRadix[j];
        remainder /= streamedRadix[j];
      }
      memset(&prefix[0], 0, sizeof(Wide));
      for (size_t j = 0; j < streamedLevels; j++)
        prefix[j + 1] = plusModulo(prefix[j], streamedContributions[j][digits[j]], modulusWide);
      for (size_t tuple = first; tuple < last; tuple++) {
        if (tuple != first) {
          size_t j = streamedLevels;
          while (j-- > 0) {
            digits[j]++;
            if (digits[j] < streamedRadix[j]) break;
            digits[j] = 0;
          }
          for (size_t k = j; k < streamedLevels; k++)
            prefix[k + 1] = plusModulo(prefix[k], streamedContributions[k][digits[k]], modulusWide);
        }
        const Wide &x = prefix[streamedLevels];
        Wide zero;
        memset(zero.limb, 0, sizeof(zero.limb));
        Wide target = compareWide(x, zero) == 0 ? zero : minusWide(modulusWide, x);
        Wide ranges[2][2];
        int rangeCount = 0;
        if (compareWide(target, windowWide) >= 0) {
          Wide low = minusWide(target, windowWide);
          Wide high = plusWide(target, windowWide);
          if (compareWide(high, modulusWide) < 0) {
            ranges[0][0] = low;
            ranges[0][1] = high;
            rangeCount = 1;
          } else {
            Wide top = minusWide(modulusWide, Wide{{1, 0, 0, 0, 0, 0}});
            ranges[0][0] = low;
            ranges[0][1] = top;
            ranges[1][0] = zero;
            ranges[1][1] = minusWide(high, modulusWide);
            rangeCount = 2;
          }
        } else {
          Wide top = minusWide(modulusWide, Wide{{1, 0, 0, 0, 0, 0}});
          ranges[0][0] = minusWide(plusWide(target, modulusWide), windowWide);
          ranges[0][1] = top;
          ranges[1][0] = zero;
          ranges[1][1] = plusWide(target, windowWide);
          rangeCount = 2;
        }
        for (int q = 0; q < rangeCount; q++) {
          const Wide &low = ranges[q][0];
          const Wide &high = ranges[q][1];
          size_t position = directory[topBits(low, directoryShift)];
          while (position < stored.size() && compareWide(stored[position].value, low) < 0) position++;
          for (; position < stored.size() && compareWide(stored[position].value, high) <= 0; position++) {
            Wide sum = plusModulo(x, stored[position].value, modulusWide);
            bool positive;
            if (compareWide(sum, windowWide) <= 0)
              positive = true;
            else if (compareWide(plusWide(sum, windowWide), modulusWide) >= 0)
              positive = false;
            else {
              failures++;
              continue;
            }
            if (compareWide(sum, zero) == 0) {
              zeros++;
              continue;
            }
            hits++;
            auto residueOfD = [&](int index) {
              uint64_t p = restricted[index].p;
              uint64_t r = residueOf(sum, p);
              if (!positive) r = (r + p - modulusResidue[index]) % p;
              return r;
            };
            bool passes = true;
            for (int index : filterOrder) {
              if (!restricted[index].allowed[residueOfD(index)]) {
                passes = false;
                break;
              }
            }
            uint32_t code = stored[position].code;
            for (size_t j = storedHalf.size(); j-- > 0;) {
              storedDigits[j] = code % storedContributions[j].size();
              code /= storedContributions[j].size();
            }
            for (size_t j = 0; j < storedHalf.size(); j++) {
              int index = storedHalf[j];
              if ((int)residueOfD(index) != restricted[index].residues[storedDigits[j]]) failures++;
            }
            for (size_t j = 0; j < streamedLevels; j++) {
              int index = streamedHalf[j];
              if ((int)residueOfD(index) != restricted[index].residues[digits[j]]) failures++;
            }
            if (!passes) continue;
            mpz_class d = mpzFrom(sum);
            if (!positive) d -= modulus;
            localSurvivors.push_back(d);
          }
        }
      }
    }
#pragma omp critical
    {
      totalHits += hits;
      zeroHits += zeros;
      selfCheckFailures += failures;
      survivors.insert(survivors.end(), localSurvivors.begin(), localSurvivors.end());
    }
  }
  sort(survivors.begin(), survivors.end(), [](const mpz_class &a, const mpz_class &b) {
    int c = cmp(abs(a), abs(b));
    if (c != 0) return c < 0;
    return a < b;
  });
  size_t before = survivors.size();
  survivors.erase(unique(survivors.begin(), survivors.end()), survivors.end());
  long below = 0, atClaim = 0;
  string atSides;
  for (mpz_class &d : survivors) {
    if (abs(d) > window) abortRun("survivor outside window");
    for (Restriction &restriction : restricted)
      if (!restriction.allowed[mpz_fdiv_ui(d.get_mpz_t(), restriction.p)]) abortRun("survivor fails recheck");
    mpz_class lhs = abs(d) * claimDenominator;
    if (lhs < claimTimesScale) below++;
    if (lhs == claimTimesScale) {
      atClaim++;
      atSides += d > 0 ? "S>1;" : "S<1;";
    }
    printf("SURVIVOR %s\n", d.get_str().c_str());
  }
  string minimumSide = survivors.empty() ? "none" : (survivors[0] > 0 ? "S>1" : "S<1");
  string minimumRelation = "none";
  if (!survivors.empty()) {
    mpz_class lhs = abs(survivors[0]) * claimDenominator;
    minimumRelation = lhs < claimTimesScale ? "below" : (lhs == claimTimesScale ? "equal" : "above");
  }
  printf("hits %lld zero %lld selfcheck_failures %lld duplicates %zu time %.1f\n", totalHits, zeroHits,
         selfCheckFailures, before - survivors.size(), seconds());
  printf("RESULTC N=%d survivors=%zu below_claim=%ld at_claim=%ld at_sides=%s smallest_vs_claim=%s smallest_side=%s "
         "selfcheck_failures=%lld rule=%s mutant=%s time=%.1f\n",
         n, survivors.size(), below, atClaim, atSides.empty() ? "none" : atSides.c_str(), minimumRelation.c_str(),
         minimumSide.c_str(), selfCheckFailures, rule.c_str(), mutant.c_str(), seconds());
  return 0;
}
