#include <gmpxx.h>
#include <omp.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace std;
typedef __int128 i128;
typedef unsigned __int128 u128;

static mpz_class toMpz(i128 value) {
  bool negative = value < 0;
  u128 magnitude = negative ? (u128)(-value) : (u128)value;
  mpz_class result = (unsigned long)(magnitude >> 64);
  result <<= 64;
  result += (unsigned long)(magnitude & (u128)0xFFFFFFFFFFFFFFFFULL);
  if (negative) result = -result;
  return result;
}

static i128 lcmUpTo(int n) {
  i128 result = 1;
  for (int m = 2; m <= n; m++) {
    i128 a = result, b = m;
    while (b != 0) {
      i128 t = a % b;
      a = b;
      b = t;
    }
    result = result / a * m;
  }
  return result;
}

static void subsetSums(const vector<i128> &values, vector<pair<i128, uint32_t>> &out) {
  size_t count = values.size();
  out.assign((size_t)1 << count, {0, 0});
  for (size_t mask = 1; mask < out.size(); mask++) {
    out[mask].first = out[mask & (mask - 1)].first + values[__builtin_ctzl(mask)];
    out[mask].second = (uint32_t)mask;
  }
}

int main(int argc, char **argv) {
  int n = atoi(argv[1]);
  int threads = argc > 2 ? atoi(argv[2]) : 6;
  long listLimit = argc > 3 ? atol(argv[3]) : -1;
  omp_set_num_threads(threads);
  i128 scale = lcmUpTo(n);
  vector<int> firstHalf, secondHalf;
  for (int m = 1; m <= n; m++) (m % 2 == 1 ? firstHalf : secondHalf).push_back(m);
  vector<i128> firstValues, secondValues;
  for (int m : firstHalf) firstValues.push_back(scale / m);
  for (int m : secondHalf) secondValues.push_back(scale / m);
  vector<pair<i128, uint32_t>> firstSums, secondSums;
  subsetSums(firstValues, firstSums);
  subsetSums(secondValues, secondSums);
  sort(secondSums.begin(), secondSums.end());
  vector<i128> sortedSecond(secondSums.size());
  for (size_t i = 0; i < secondSums.size(); i++) sortedSecond[i] = secondSums[i].first;
  if (listLimit >= 0) {
    vector<i128> achieved;
#pragma omp parallel
    {
      vector<i128> local;
#pragma omp for schedule(static)
      for (size_t i = 0; i < firstSums.size(); i++) {
        i128 target = scale - firstSums[i].first;
        size_t start = lower_bound(sortedSecond.begin(), sortedSecond.end(), target - listLimit) - sortedSecond.begin();
        for (size_t j = start; j < sortedSecond.size() && sortedSecond[j] <= target + listLimit; j++) {
          i128 excess = sortedSecond[j] - target;
          if (excess != 0) local.push_back(excess);
        }
      }
#pragma omp critical
      achieved.insert(achieved.end(), local.begin(), local.end());
    }
    sort(achieved.begin(), achieved.end());
    achieved.erase(unique(achieved.begin(), achieved.end()), achieved.end());
    printf("BRUTELIST N=%d count=%zu\n", n, achieved.size());
    for (i128 value : achieved) printf("ACHIEVED %s\n", toMpz(value).get_str().c_str());
    return 0;
  }
  i128 bestGap = -1;
  i128 bestSigned = 0;
  uint32_t bestFirst = 0, bestSecond = 0;
#pragma omp parallel
  {
    i128 localGap = -1, localSigned = 0;
    uint32_t localFirst = 0, localSecond = 0;
#pragma omp for schedule(static)
    for (size_t i = 0; i < firstSums.size(); i++) {
      i128 target = scale - firstSums[i].first;
      size_t lower = lower_bound(sortedSecond.begin(), sortedSecond.end(), target) - sortedSecond.begin();
      size_t upper = upper_bound(sortedSecond.begin(), sortedSecond.end(), target) - sortedSecond.begin();
      if (upper < sortedSecond.size()) {
        i128 difference = sortedSecond[upper] - target;
        if (localGap < 0 || difference < localGap) {
          localGap = difference;
          localSigned = difference;
          localFirst = firstSums[i].second;
          localSecond = secondSums[upper].second;
        }
      }
      if (lower > 0) {
        i128 difference = target - sortedSecond[lower - 1];
        if (localGap < 0 || difference < localGap) {
          localGap = difference;
          localSigned = -difference;
          localFirst = firstSums[i].second;
          localSecond = secondSums[lower - 1].second;
        }
      }
    }
#pragma omp critical
    {
      if (localGap >= 0 && (bestGap < 0 || localGap < bestGap)) {
        bestGap = localGap;
        bestSigned = localSigned;
        bestFirst = localFirst;
        bestSecond = localSecond;
      }
    }
  }
  mpz_class gap = toMpz(bestGap), denominator = toMpz(scale), divisor;
  mpz_gcd(divisor.get_mpz_t(), gap.get_mpz_t(), denominator.get_mpz_t());
  printf("BRUTE N=%d delta=%s/%s side=%s witness:", n, mpz_class(gap / divisor).get_str().c_str(),
         mpz_class(denominator / divisor).get_str().c_str(), bestSigned > 0 ? "S>1" : "S<1");
  vector<int> witness;
  for (size_t b = 0; b < firstHalf.size(); b++)
    if (bestFirst >> b & 1) witness.push_back(firstHalf[b]);
  for (size_t b = 0; b < secondHalf.size(); b++)
    if (bestSecond >> b & 1) witness.push_back(secondHalf[b]);
  sort(witness.begin(), witness.end());
  for (int m : witness) printf(" %d", m);
  printf("\n");
  return 0;
}
