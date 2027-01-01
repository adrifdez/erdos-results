#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint64_t shiftMask[64];
static uint64_t target;
static int top;
static int chosen[64];
static int chosenCount;

static int extend(int from, int left, uint64_t acc) {
  if (acc == target) return 1;
  if (left == 0) return 0;
  for (int d = from; d <= top; d++) {
    chosen[chosenCount++] = d;
    if (extend(d + 1, left - 1, acc | shiftMask[d])) return 1;
    chosenCount--;
  }
  return 0;
}

int main(int argc, char** argv) {
  int nmax = argc > 1 ? atoi(argv[1]) : 40;
  if (nmax > 62) return 2;
  for (int n = 0; n <= nmax; n++) {
    top = n;
    target = (n == 63) ? ~0ULL : ((1ULL << (n + 1)) - 1);
    for (int d = 0; d <= n; d++) {
      shiftMask[d] = 0;
      for (int j = 0; d + j * j <= n; j++) shiftMask[d] |= 1ULL << (d + j * j);
    }
    for (int size = 0;; size++) {
      chosenCount = 0;
      if (extend(0, size, 0)) {
        printf("q %d %d ", n, size);
        for (int i = 0; i < chosenCount; i++) printf(i ? ",%d" : "%d", chosen[i]);
        printf("\n");
        fflush(stdout);
        break;
      }
    }
  }
  return 0;
}
