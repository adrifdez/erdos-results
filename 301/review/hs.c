#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

typedef unsigned __int128 u128;

#define MAXV 128
#define MAXDEPTH 64

static int nv;
static int vert_of[MAXV];
static int idx_of[1024];
static u128 *orig;
static int norig;
static long long nodes;
static int split_depth, job_index, job_count;
static long long split_counter;
static u128 *stackbuf[MAXDEPTH + 2];
static int found_H[MAXV], nfound;
static u128 chosen_path;

static inline int popc(u128 x) {
    return __builtin_popcountll((uint64_t)x) + __builtin_popcountll((uint64_t)(x >> 64));
}

static inline int lowbit(u128 x) {
    uint64_t lo = (uint64_t)x;
    if (lo) return __builtin_ctzll(lo);
    return 64 + __builtin_ctzll((uint64_t)(x >> 64));
}

static int search(const u128 *E, int m, int b, int depth) {
    nodes++;
    if (m == 0) return 1;
    if (b == 0) return 0;
    u128 used = 0;
    int lb = 0;
    int best = -1, bestpc = 1 << 30;
    for (int i = 0; i < m; i++) {
        u128 e = E[i];
        if (!(e & used)) {
            used |= e;
            if (++lb > b) return 0;
        }
        int pc = popc(e);
        if (pc < bestpc) { bestpc = pc; best = i; }
    }
    if (depth == split_depth) {
        long long c = split_counter++;
        if (c % job_count != job_index) return 0;
    }
    u128 rem = E[best];
    int deg[MAXV];
    int order[MAXV], no = 0;
    while (rem) {
        int v = lowbit(rem);
        rem &= rem - 1;
        order[no++] = v;
        deg[v] = 0;
    }
    for (int i = 0; i < m; i++)
        for (int j = 0; j < no; j++)
            if ((E[i] >> order[j]) & 1) deg[order[j]]++;
    for (int i = 1; i < no; i++) {
        int v = order[i], j = i;
        while (j > 0 && deg[order[j - 1]] < deg[v]) { order[j] = order[j - 1]; j--; }
        order[j] = v;
    }
    u128 excl = 0;
    u128 *child = stackbuf[depth + 1];
    for (int j = 0; j < no; j++) {
        int v = order[j];
        u128 vb = (u128)1 << v;
        int cm = 0, dead = 0;
        u128 keep = ~excl;
        for (int i = 0; i < m; i++) {
            u128 e = E[i];
            if (e & vb) continue;
            e &= keep;
            if (!e) { dead = 1; break; }
            child[cm++] = e;
        }
        if (!dead) {
            if (search(child, cm, b - 1, depth + 1)) {
                found_H[nfound++] = v;
                return 1;
            }
        }
        excl |= vb;
    }
    return 0;
}

static int cmp_pc(const void *a, const void *b) {
    int pa = popc(*(const u128 *)a), pb = popc(*(const u128 *)b);
    return pa - pb;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: hs N K pool [split_depth job_index job_count]\n");
        return 1;
    }
    int N = atoi(argv[1]);
    int K = atoi(argv[2]);
    split_depth = argc > 4 ? atoi(argv[4]) : -1;
    job_index = argc > 5 ? atoi(argv[5]) : 0;
    job_count = argc > 6 ? atoi(argv[6]) : 1;
    FILE *f = fopen(argv[3], "r");
    if (!f) { perror("pool"); return 1; }
    memset(idx_of, -1, sizeof idx_of);
    int cap = 1 << 16;
    orig = malloc(sizeof(u128) * cap);
    char line[1 << 14];
    while (fgets(line, sizeof line, f)) {
        u128 e = 0;
        char *p = line, *q;
        int any = 0;
        for (;;) {
            long v = strtol(p, &q, 10);
            if (q == p) break;
            p = q;
            if (v < 1 || v > N || v >= 1024) { fprintf(stderr, "vertex out of range\n"); return 2; }
            if (idx_of[v] < 0) {
                if (nv >= MAXV) { fprintf(stderr, "too many vertices\n"); return 2; }
                idx_of[v] = nv;
                vert_of[nv] = (int)v;
                nv++;
            }
            e |= (u128)1 << idx_of[v];
            any = 1;
        }
        if (!any) continue;
        if (norig == cap) { cap *= 2; orig = realloc(orig, sizeof(u128) * cap); }
        orig[norig++] = e;
    }
    fclose(f);
    u128 *E = malloc(sizeof(u128) * norig);
    memcpy(E, orig, sizeof(u128) * norig);
    qsort(E, norig, sizeof(u128), cmp_pc);
    int m = 0;
    for (int i = 0; i < norig; i++) {
        int sup = 0;
        for (int j = 0; j < m; j++)
            if ((E[j] & E[i]) == E[j]) { sup = 1; break; }
        if (!sup) E[m++] = E[i];
    }
    for (int d = 0; d <= MAXDEPTH + 1; d++) stackbuf[d] = malloc(sizeof(u128) * (m + 1));
    clock_t t0 = clock();
    int r = (K >= 0) ? search(E, m, K, 0) : 0;
    double secs = (double)(clock() - t0) / CLOCKS_PER_SEC;
    if (r) {
        u128 H = 0;
        for (int i = 0; i < nfound; i++) H |= (u128)1 << found_H[i];
        int ok = popc(H) <= K;
        for (int i = 0; i < norig; i++) if (!(orig[i] & H)) ok = 0;
        printf("FOUND size %d verified %s H", popc(H), ok ? "yes" : "NO");
        for (int i = 0; i < nfound; i++) printf(" %d", vert_of[found_H[i]]);
        printf("\n");
    } else {
        printf("NONE\n");
    }
    printf("N %d K %d lines %d minimal %d vertices %d nodes %lld secs %.2f split %d job %d/%d splitnodes %lld\n",
           N, K, norig, m, nv, nodes, secs, split_depth, job_index, job_count, split_counter);
    return r ? 10 : 20;
}
