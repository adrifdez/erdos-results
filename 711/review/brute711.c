#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int n, t;
static int nbr[64][160], deg[64];
static int owner[160], seen[160], stamp;

static int try_assign(int k) {
    for (int i = 0; i < deg[k]; i++) {
        int j = nbr[k][i];
        if (seen[j] == stamp) continue;
        seen[j] = stamp;
        if (owner[j] < 0 || try_assign(owner[j])) { owner[j] = k; return 1; }
    }
    return 0;
}

static unsigned long long lcm_upto(int m) {
    unsigned long long L = 1;
    for (int k = 2; k <= m; k++) {
        unsigned long long a = L, b = k;
        while (b) { unsigned long long r = a % b; a = b; b = r; }
        L = L / a * k;
    }
    return L;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: brute711 n t [lo hi] [-o file]\n"); return 1; }
    n = atoi(argv[1]);
    t = atoi(argv[2]);
    unsigned long long period = lcm_upto(n), lo = 0, hi = period;
    FILE *out = 0;
    int argi = 3;
    if (argc >= 5 && argv[3][0] != '-') { lo = strtoull(argv[3], 0, 10); hi = strtoull(argv[4], 0, 10); argi = 5; }
    for (; argi < argc; argi++) if (!strcmp(argv[argi], "-o")) out = fopen(argv[++argi], "w");
    if (hi > period) hi = period;
    unsigned long long count = 0;
    memset(seen, 0, sizeof seen);
    stamp = 0;
    for (unsigned long long a = lo; a < hi; a++) {
        for (int k = 1; k <= n; k++) {
            deg[k] = 0;
            int j0 = (int)((k - a % k) % k);
            for (int j = j0; j < t; j += k) nbr[k][deg[k]++] = j;
        }
        for (int j = 0; j < t; j++) owner[j] = -1;
        int good = 1;
        for (int k = n; k >= 1; k--) {
            stamp++;
            if (!try_assign(k)) { good = 0; break; }
        }
        if (!good) { count++; if (out) fprintf(out, "%llu\n", a); }
    }
    if (out) fclose(out);
    printf("brute n=%d t=%d period=%llu lo=%llu hi=%llu deficient=%llu\n", n, t, period, lo, hi, count);
    return 0;
}
