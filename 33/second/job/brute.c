#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int N;
static uint64_t shiftMask[64];
static uint64_t full;
static int chosen[64];

static int pick(int start, int left, uint64_t acc) {
    if (left == 0) return acc == full;
    for (int d = start; d <= N - left + 1; d++) {
        chosen[left - 1] = d;
        if (pick(d + 1, left - 1, acc | shiftMask[d])) return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    int maxN = argc > 1 ? atoi(argv[1]) : 40;
    if (maxN > 62) return 1;
    for (N = 0; N <= maxN; N++) {
        full = (N == 63) ? ~0ULL : ((1ULL << (N + 1)) - 1);
        for (int d = 0; d <= N; d++) {
            shiftMask[d] = 0;
            for (int m = 0; d + m * m <= N; m++) shiftMask[d] |= 1ULL << (d + m * m);
        }
        for (int j = 1; j <= N + 1; j++) {
            if (pick(0, j, 0)) {
                printf("%d %d", N, j);
                for (int i = j - 1; i >= 0; i--) printf("%c%d", i == j - 1 ? ' ' : ',', chosen[i]);
                printf("\n");
                fflush(stdout);
                break;
            }
        }
    }
    return 0;
}
