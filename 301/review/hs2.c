#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

typedef unsigned __int128 u128;

#define MAXV 128

static int nv;
static int label[MAXV];
static long long nodes;
static u128 **levels;
static int maxlevel;
static u128 witness;
static int split_level = -1, split_job = 0, split_jobs = 1;
static long long split_seen;

static inline int popc(u128 x) {
    return __builtin_popcountll((uint64_t)x) + __builtin_popcountll((uint64_t)(x >> 64));
}

static inline int bit_index(u128 x) {
    uint64_t lo = (uint64_t)x;
    return lo ? __builtin_ctzll(lo) : 64 + __builtin_ctzll((uint64_t)(x >> 64));
}

static int degree_bound(const u128 *E, int m, int *deg) {
    int d[MAXV], k = 0;
    for (int v = 0; v < nv; v++)
        if (deg[v]) d[k++] = deg[v];
    for (int i = 1; i < k; i++) {
        int x = d[i], j = i;
        while (j > 0 && d[j - 1] < x) { d[j] = d[j - 1]; j--; }
        d[j] = x;
    }
    long covered = 0;
    for (int t = 0; t < k; t++) {
        covered += d[t];
        if (covered >= m) return t + 1;
    }
    (void)E;
    return k + 1;
}

static int packing_bound(const u128 *E, int m) {
    u128 used = 0;
    int lb = 0;
    for (int i = 0; i < m; i++)
        if (!(E[i] & used)) { used |= E[i]; lb++; }
    return lb;
}

static int solve(const u128 *E, int m, int budget, u128 inH, int level) {
    nodes++;
    if (m == 0) { witness = inH; return 1; }
    if (budget <= 0) return 0;
    if (level == split_level && split_seen++ % split_jobs != split_job) return 0;
    u128 forced = 0;
    for (int i = 0; i < m; i++)
        if (popc(E[i]) == 1) forced |= E[i];
    if (forced) {
        int f = popc(forced);
        if (f > budget) return 0;
        u128 *next = levels[level + 1];
        int nm = 0;
        for (int i = 0; i < m; i++)
            if (!(E[i] & forced)) next[nm++] = E[i];
        return solve(next, nm, budget - f, inH | forced, level + 1);
    }
    if (packing_bound(E, m) > budget) return 0;
    int deg[MAXV];
    memset(deg, 0, sizeof deg);
    for (int i = 0; i < m; i++) {
        u128 e = E[i];
        while (e) {
            int v = bit_index(e);
            e &= e - 1;
            deg[v]++;
        }
    }
    if (degree_bound(E, m, deg) > budget) return 0;
    int smallest = 0;
    for (int i = 1; i < m; i++)
        if (popc(E[i]) < popc(E[smallest])) smallest = i;
    int best = -1;
    for (u128 c = E[smallest]; c; c &= c - 1) {
        int v = bit_index(c);
        if (best < 0 || deg[v] > deg[best]) best = v;
    }
    u128 vb = (u128)1 << best;
    u128 *next = levels[level + 1];
    int nm = 0;
    for (int i = 0; i < m; i++)
        if (!(E[i] & vb)) next[nm++] = E[i];
    if (solve(next, nm, budget - 1, inH | vb, level + 1)) return 1;
    nm = 0;
    for (int i = 0; i < m; i++) {
        u128 e = E[i] & ~vb;
        if (!e) return 0;
        next[nm++] = e;
    }
    return solve(next, nm, budget, inH, level + 1);
}

static int by_size(const void *a, const void *b) {
    return popc(*(const u128 *)a) - popc(*(const u128 *)b);
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: hs2 N K pool\n"); return 1; }
    int N = atoi(argv[1]), K = atoi(argv[2]);
    if (argc > 6) { split_level = atoi(argv[4]); split_job = atoi(argv[5]); split_jobs = atoi(argv[6]); }
    int index_of[1024];
    memset(index_of, -1, sizeof index_of);
    FILE *f = fopen(argv[3], "r");
    if (!f) { perror("pool"); return 1; }
    int cap = 1024, m = 0;
    u128 *E = malloc(cap * sizeof(u128));
    char buf[1 << 14];
    while (fgets(buf, sizeof buf, f)) {
        u128 e = 0;
        char *p = buf, *q;
        long v;
        while ((v = strtol(p, &q, 10)), q != p) {
            p = q;
            if (v < 1 || v > N || v > 1023) { fprintf(stderr, "bad vertex\n"); return 2; }
            if (index_of[v] < 0) {
                if (nv == MAXV) { fprintf(stderr, "too many vertices\n"); return 2; }
                index_of[v] = nv;
                label[nv++] = (int)v;
            }
            e |= (u128)1 << index_of[v];
        }
        if (!e) continue;
        if (m == cap) { cap *= 2; E = realloc(E, cap * sizeof(u128)); }
        E[m++] = e;
    }
    fclose(f);
    u128 *orig = malloc(sizeof(u128) * (m + 1));
    memcpy(orig, E, sizeof(u128) * m);
    int morig = m;
    qsort(E, m, sizeof(u128), by_size);
    maxlevel = 2 * nv + 4;
    levels = malloc(sizeof(u128 *) * (maxlevel + 2));
    for (int i = 0; i <= maxlevel + 1; i++) levels[i] = malloc(sizeof(u128) * (m + 1));
    clock_t t0 = clock();
    int r = solve(E, m, K, 0, 0);
    double secs = (double)(clock() - t0) / CLOCKS_PER_SEC;
    if (r) {
        int ok = popc(witness) <= K;
        for (int i = 0; i < morig; i++) if (!(orig[i] & witness)) ok = 0;
        printf("FOUND size %d verified %s H", popc(witness), ok ? "yes" : "NO");
        for (int v = 0; v < nv; v++) if ((witness >> v) & 1) printf(" %d", label[v]);
        printf("\n");
    } else {
        printf("NONE\n");
    }
    printf("N %d K %d lines %d vertices %d nodes %lld secs %.2f split %d job %d/%d splitnodes %lld\n", N, K, m, nv, nodes, secs, split_level, split_job, split_jobs, split_seen);
    return r ? 10 : 20;
}
