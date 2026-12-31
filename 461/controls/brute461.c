#include <stdio.h>
#include <stdlib.h>

static int is_prime(int x) {
  if (x < 2) return 0;
  for (int d = 2; d * d <= x; d++)
    if (x % d == 0) return 0;
  return 1;
}

int main(int argc, char **argv) {
  if (argc < 4) {
    fprintf(stderr, "usage: %s t lo hi\n", argv[0]);
    return 1;
  }
  int t = atoi(argv[1]);
  unsigned long long lo = strtoull(argv[2], NULL, 10), hi = strtoull(argv[3], NULL, 10);
  int primes[64], np = 0;
  for (int p = 2; p < t; p++)
    if (is_prime(p)) primes[np++] = p;
  int best = t + 1;
  unsigned long long best_count = 0, first_best = 0;
  unsigned long long smooth[256];
  for (unsigned long long n = lo; n < hi; n++) {
    int distinct = 0;
    for (int i = 1; i <= t; i++) {
      unsigned long long x = n + (unsigned long long)i, s = 1;
      for (int k = 0; k < np; k++)
        while (x % (unsigned long long)primes[k] == 0) {
          x /= (unsigned long long)primes[k];
          s *= (unsigned long long)primes[k];
        }
      int seen = 0;
      for (int j = 0; j < distinct && !seen; j++) seen = smooth[j] == s;
      if (!seen) smooth[distinct++] = s;
    }
    if (distinct < best) {
      best = distinct;
      best_count = 0;
      first_best = n;
    }
    if (distinct == best) best_count++;
  }
  printf("t=%d range=[%llu,%llu) min=%d count=%llu first=%llu\n", t, lo, hi, best, best_count, first_best);
  return 0;
}
