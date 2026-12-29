#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static int subsets_of_size(int n, int k, uint32_t *out)
{
    int count = 0;
    for (uint32_t s = 0; s < (1u << n); s++)
        if (__builtin_popcount(s) == k) out[count++] = s;
    return count;
}

int main(int argc, char **argv)
{
    if (argc < 5) {
        fprintf(stderr, "usage: brute p q m nmax\n");
        return 2;
    }
    int p = atoi(argv[1]), q = atoi(argv[2]), m = atoi(argv[3]), nmax = atoi(argv[4]);
    if (nmax > 8 || p < 2 || m < 1) {
        fprintf(stderr, "need nmax <= 8\n");
        return 2;
    }
    static uint32_t psets[256], csets[256];
    for (int n = 1; n <= nmax; n++) {
        int np = n >= p ? subsets_of_size(n, p, psets) : 0;
        int nc = n >= m + 1 ? subsets_of_size(n, m + 1, csets) : 0;
        int ne = n * (n - 1) / 2;
        int ei[28], ej[28], k = 0;
        for (int j = 1; j < n; j++)
            for (int i = 0; i < j; i++) {
                ei[k] = i;
                ej[k] = j;
                k++;
            }
        unsigned long long count = 0;
        for (uint64_t code = 0; code < (1ull << ne); code++) {
            uint32_t a[8] = {0};
            for (int e = 0; e < ne; e++)
                if ((code >> e) & 1) {
                    a[ei[e]] |= 1u << ej[e];
                    a[ej[e]] |= 1u << ei[e];
                }
            int ok = 1;
            for (int t = 0; t < nc && ok; t++) {
                uint32_t s = csets[t];
                int deg = 0;
                for (int v = 0; v < n; v++)
                    if ((s >> v) & 1) deg += __builtin_popcount(a[v] & s);
                if (deg == (m + 1) * m) ok = 0;
            }
            for (int t = 0; t < np && ok; t++) {
                uint32_t s = psets[t];
                int deg = 0;
                for (int v = 0; v < n; v++)
                    if ((s >> v) & 1) deg += __builtin_popcount(a[v] & s);
                if (deg / 2 < q) ok = 0;
            }
            count += ok;
        }
        printf("%d %llu\n", n, count);
        fflush(stdout);
    }
    return 0;
}
