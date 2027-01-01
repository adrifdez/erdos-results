#include <primesieve.hpp>
#include <cstdint>
#include <cstdio>

int main() {
  const uint64_t B = 2957807053316399ULL;
  for (int j = 1; j <= 3; ++j) {
    uint64_t y = B >> (23 - j);
    printf("pi(Y_%d = %llu) = %llu\n", j, (unsigned long long)y,
           (unsigned long long)primesieve::count_primes(0, y));
  }
  return 0;
}
