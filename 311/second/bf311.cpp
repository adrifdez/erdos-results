#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <numeric>

int main(int argc, char** argv) {
  int lastN = argc > 1 ? atoi(argv[1]) : 26;
  for (int n = 1; n <= lastN; ++n) {
    int64_t lcm = 1;
    for (int k = 1; k <= n; ++k) lcm = std::lcm(lcm, static_cast<int64_t>(k));
    int64_t terms[64];
    for (int k = 1; k <= n; ++k) terms[k - 1] = lcm / k;
    int64_t best = -1;
    int64_t sum = 0;
    uint64_t subsets = uint64_t(1) << n;
    uint64_t previousGray = 0;
    for (uint64_t index = 1; index < subsets; ++index) {
      uint64_t gray = index ^ (index >> 1);
      uint64_t changed = gray ^ previousGray;
      int bit = __builtin_ctzll(changed);
      if (gray & changed) sum += terms[bit];
      else sum -= terms[bit];
      previousGray = gray;
      int64_t difference = sum - lcm;
      int64_t magnitude = difference < 0 ? -difference : difference;
      if (magnitude != 0 && (best < 0 || magnitude < best)) best = magnitude;
    }
    int64_t emptyMagnitude = lcm;
    if (best < 0 || emptyMagnitude < best) best = emptyMagnitude;
    int64_t divisor = std::gcd(best, lcm);
    printf("%d %lld/%lld\n", n, static_cast<long long>(best / divisor), static_cast<long long>(lcm / divisor));
    fflush(stdout);
  }
  return 0;
}
