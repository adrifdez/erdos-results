#include <stdio.h>
#include <stdlib.h>

static int n, length;
static int marks[64], count;
static int diff_used[1024];
static int covered;
static long best_num = 0, best_den = 0;
static int best[64], best_count;
static long long rulers;

static void evaluate(void) {
  rulers++;
  if (covered != n) return;
  long num = 0, den = 1;
  for (int i = 0; i < count; i++)
    for (int j = i + 1; j < count; j++) {
      int gap = marks[j] - marks[i];
      if (gap > n) continue;
      long a = marks[j] + 1;
      if (a * den > num * gap) {
        num = a;
        den = gap;
      }
    }
  if (best_den == 0 || num * best_den < best_num * den) {
    best_num = num;
    best_den = den;
    best_count = count;
    for (int i = 0; i < count; i++) best[i] = marks[i];
  }
}

static void grow(int from) {
  evaluate();
  for (int x = from; x <= length; x++) {
    int ok = 1;
    for (int i = 0; i < count && ok; i++)
      if (diff_used[x - marks[i]]) ok = 0;
    if (!ok) continue;
    for (int i = 0; i < count; i++) {
      diff_used[x - marks[i]] = 1;
      if (x - marks[i] <= n) covered++;
    }
    marks[count++] = x;
    grow(x + 1);
    count--;
    for (int i = 0; i < count; i++) {
      diff_used[x - marks[i]] = 0;
      if (x - marks[i] <= n) covered--;
    }
  }
}

static long gcd(long a, long b) { return b ? gcd(b, a % b) : a; }

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "usage: %s N L\n", argv[0]);
    return 1;
  }
  n = atoi(argv[1]);
  length = atoi(argv[2]);
  if (n < 1 || length < n || length >= 1000) return 1;
  marks[count++] = 0;
  grow(1);
  if (!best_den) {
    printf("BRUTE N=%d L=%d rulers %lld no_covering_ruler\n", n, length, rulers);
    return 0;
  }
  long g = gcd(best_num, best_den);
  int certified = best_num * n - best_den <= (long)length * best_den;
  printf("BRUTE N=%d L=%d rulers %lld min=%ld/%ld certified=%d marks=[", n, length, rulers, best_num / g, best_den / g,
         certified);
  for (int i = 0; i < best_count; i++) printf("%s%d", i ? ", " : "", best[i]);
  printf("]\n");
  return 0;
}
