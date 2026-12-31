#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#ifndef MUT
#define MUT 0
#endif

#define MAXN 48
#define MAXW 48
#define PAD (MAXW + 2)
#define ROW (PAD + MAXW + PAD)

typedef uint64_t u64;

static int n, W;
static long long U[MAXN + 2];
static u64 distrow[MAXN + 1][ROW], listrow[MAXN + 1][ROW], comprow[MAXN + 1][ROW];
static int live_words[MAXN + 1];
static int markpos[MAXN + 1];
static int stop_at_first, split_depth, parts, part, use_leaf_check, print_limit, split_by_key;
static unsigned long long nodes, leaves_skipped, solutions, prefixes_total, prefixes_mine;
static unsigned long long depth_nodes[MAXN + 2];
static int stopped;
static struct timespec start_time;
static unsigned long long next_report = 1ULL << 34;

static double elapsed(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (now.tv_sec - start_time.tv_sec) + 1e-9 * (now.tv_nsec - start_time.tv_nsec);
}

static inline int words_for(long long pos)
{
    return (int)(pos >> 6) + 1;
}

static void report_solution(void)
{
    solutions++;
    if (solutions <= (unsigned long long)print_limit) {
        printf("RULER");
        for (int i = 0; i <= n; i++) printf(" %d", markpos[i]);
        printf("\n");
        fflush(stdout);
    }
    if (stop_at_first) stopped = 1;
}

static inline int child_has_free_gap(const u64 *list, const u64 *dist, const u64 *comp, int s, long long gmax)
{
    if (gmax < 1) return 0;
    const int ws = s >> 6, bs = s & 63, rs = 63 - bs;
    const int last = (int)(gmax >> 6);
    for (int i = 0; i <= last; i++) {
        u64 c = (comp[i + ws] >> bs) | ((comp[i + ws + 1] << 1) << rs);
        u64 l = (list[i - ws] << bs) | ((list[i - ws - 1] >> 1) >> rs);
#if MUT == 3
        u64 blocked = c;
#else
        u64 blocked = c | dist[i] | l;
#endif
        u64 freebits = ~blocked;
        if (i == 0) freebits &= ~1ULL;
        if (i == last) {
#if MUT == 2
            int top = (int)((gmax - 1) & 63);
            if (gmax - 1 < ((long long)last << 6)) top = -1;
#else
            int top = (int)(gmax & 63);
#endif
            freebits = top < 0 ? 0 : (top == 63 ? freebits : freebits & ((2ULL << top) - 1));
        }
        if (freebits) return 1;
    }
    return 0;
}

static unsigned long long prefix_key(int k)
{
    unsigned long long h = 0;
#if MUT == 7
    for (int i = 1; i < k; i++) h = h * 1000003ULL + (unsigned long long)markpos[i];
#else
    for (int i = 1; i <= k; i++) h = h * 1000003ULL + (unsigned long long)markpos[i];
#endif
    return h;
}

static void search(int k)
{
    if (k == split_depth && parts > 1) {
        unsigned long long id = prefixes_total++;
        if (split_by_key) id = prefix_key(k);
#if MUT == 6
        if ((int)(id % (unsigned long long)parts) != part || part == parts - 1) return;
#else
        if ((int)(id % (unsigned long long)parts) != part) return;
#endif
        prefixes_mine++;
    }
    if (k == n) {
        report_solution();
        return;
    }
    if (nodes >= next_report) {
        fprintf(stderr, "PROGRESS nodes=%llu time=%.1f prefixes=%llu\n", nodes, elapsed(), prefixes_total);
        next_report += 1ULL << 34;
    }
    const int p = markpos[k];
    const u64 *list = listrow[k] + PAD;
    const u64 *dist = distrow[k] + PAD;
    const u64 *comp = comprow[k] + PAD;
    u64 *nl = listrow[k + 1] + PAD;
    u64 *nd = distrow[k + 1] + PAD;
    u64 *nc = comprow[k + 1] + PAD;
    const long long smax = U[k + 1] - p;
#if MUT == 5
    int s = 2;
#else
    int s = 1;
#endif
    while (s <= smax) {
        int w = s >> 6;
        u64 freebits = ~comp[w];
        freebits &= ~0ULL << (s & 63);
        if (!freebits) {
            s = (w + 1) << 6;
            continue;
        }
        s = (w << 6) + __builtin_ctzll(freebits);
        if (s > smax) break;
        const int q = p + s;
        nodes++;
        depth_nodes[k + 1]++;
        markpos[k + 1] = q;
        if (use_leaf_check && k + 1 < n && !child_has_free_gap(list, dist, comp, s, U[k + 2] - q)) {
            leaves_skipped++;
            s++;
            continue;
        }
        const int wq = words_for(q);
        const int ws = s >> 6, bs = s & 63, rs = 63 - bs;
        for (int i = 0; i < wq; i++) {
            u64 shifted = (list[i - ws] << bs) | ((list[i - ws - 1] >> 1) >> rs);
            nl[i] = shifted;
            nd[i] = dist[i] | shifted;
        }
#if MUT != 4
        nl[0] |= 1ULL;
#endif
        for (int i = 0; i < wq; i++) {
            u64 shifted = (comp[i + ws] >> bs) | ((comp[i + ws + 1] << 1) << rs);
#if MUT == 3
            nc[i] = shifted;
#else
            nc[i] = shifted | nd[i];
#endif
        }
        for (int i = wq; i < live_words[k + 1]; i++) {
            nl[i] = 0;
            nd[i] = 0;
            nc[i] = 0;
        }
        live_words[k + 1] = wq;
        search(k + 1);
        if (stopped) return;
        s++;
    }
}

int main(int argc, char **argv)
{
    if (argc < 10) {
        fprintf(stderr, "usage: %s n num den strict first split_depth parts part leaf_check [print_limit] [split_by_key]\n", argv[0]);
        return 2;
    }
    n = atoi(argv[1]);
    long long num = atoll(argv[2]), den = atoll(argv[3]);
    int strict = atoi(argv[4]);
    stop_at_first = atoi(argv[5]);
    split_depth = atoi(argv[6]);
    parts = atoi(argv[7]);
    part = atoi(argv[8]);
    use_leaf_check = atoi(argv[9]);
    print_limit = argc > 10 ? atoi(argv[10]) : 5;
    split_by_key = argc > 11 ? atoi(argv[11]) : 0;
    if (n < 1 || n > MAXN || den <= 0 || num <= 0 || parts < 1 || part < 0 || part >= parts) return 2;
    for (int k = 1; k <= n; k++) {
        long long a = num * (long long)k * k;
        long long fl = a / den;
        long long ce = (a + den - 1) / den;
#if MUT == 1
        U[k] = fl;
        (void)ce;
        (void)strict;
#else
        U[k] = strict ? ce - 1 : fl;
#endif
    }
    W = words_for(U[n]);
    if (W + 1 > MAXW) return 3;
    memset(distrow, 0, sizeof distrow);
    memset(listrow, 0, sizeof listrow);
    memset(comprow, 0, sizeof comprow);
    memset(live_words, 0, sizeof live_words);
    markpos[0] = 0;
    listrow[0][PAD] = 1ULL;
    live_words[0] = 1;
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    search(0);
    printf("RESULT n=%d V=%lld/%lld strict=%d first=%d split=%d keysplit=%d parts=%d part=%d leafcheck=%d mut=%d nodes=%llu leaves_skipped=%llu solutions=%llu prefixes_total=%llu prefixes_mine=%llu complete=%d time=%.2f\n",
           n, num, den, strict, stop_at_first, split_depth, split_by_key, parts, part, use_leaf_check, MUT,
           nodes, leaves_skipped, solutions, prefixes_total, prefixes_mine, stopped ? 0 : 1, elapsed());
    printf("DEPTHS");
    for (int k = 1; k <= n; k++) printf(" %llu", depth_nodes[k]);
    printf("\n");
    fflush(stdout);
    return 0;
}
