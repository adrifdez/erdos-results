#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static uint64_t gcd64(uint64_t a, uint64_t b) {
    while (b) { uint64_t t = a % b; a = b; b = t; }
    return a;
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: brute N [nrandom seed]\n"); return 1; }
    int N = atoi(argv[1]);
    int nrand = argc > 2 ? atoi(argv[2]) : 0;
    unsigned seed = argc > 3 ? (unsigned)atoi(argv[3]) : 1;
    if (N > 26) { fprintf(stderr, "N too big\n"); return 1; }
    uint64_t L = 1;
    for (int x = 1; x <= N; x++) L = L / gcd64(L, x) * x;
    uint64_t W[32];
    for (int x = 1; x <= N; x++) W[x - 1] = L / x;
    size_t M = (size_t)1 << N;
    uint64_t *sum = malloc(M * sizeof(uint64_t));
    uint8_t *bad = malloc(M);
    sum[0] = 0;
    bad[0] = 0;
    long long nrel = 0;
    int best = 0;
    uint32_t bestmask = 0;
    for (size_t m = 1; m < M; m++) {
        int low = __builtin_ctzll(m);
        sum[m] = sum[m & (m - 1)] + W[low];
        int isrel = (sum[m] == 2 * W[low]) && __builtin_popcountll(m) >= 3;
        if (isrel) nrel++;
        uint8_t b = (uint8_t)isrel;
        if (!b) {
            size_t mm = m;
            while (mm) {
                int i = __builtin_ctzll(mm);
                mm &= mm - 1;
                if (bad[m ^ ((size_t)1 << i)]) { b = 1; break; }
            }
        }
        bad[m] = b;
        if (!b && __builtin_popcountll(m) > best) { best = __builtin_popcountll(m); bestmask = (uint32_t)m; }
    }
    printf("N %d relations %lld f %d witness", N, nrel, best);
    for (int i = 0; i < N; i++) if (bestmask >> i & 1) printf(" %d", i + 1);
    printf("\n");
    if (nrand) {
        srand(seed);
        char fn1[64], fn2[64];
        snprintf(fn1, sizeof fn1, "rand_%d.sets", N);
        snprintf(fn2, sizeof fn2, "rand_%d.labels", N);
        FILE *f1 = fopen(fn1, "w"), *f2 = fopen(fn2, "w");
        for (int t = 0; t < nrand; t++) {
            size_t m = 0;
            int dens = 40 + rand() % 55;
            for (int i = 0; i < N; i++) if (rand() % 100 < dens) m |= (size_t)1 << i;
            if (!m) m = 1;
            for (int i = 0; i < N; i++) if (m >> i & 1) fprintf(f1, "%d ", i + 1);
            fprintf(f1, "\n");
            fprintf(f2, "%d %s\n", t, bad[m] ? "NOTFREE" : "FREE");
        }
        fclose(f1);
        fclose(f2);
    }
    return 0;
}
