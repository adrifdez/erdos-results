#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define MAXW 32
#define MAXN 400
#define MAXK 160

typedef uint64_t word;

typedef struct {
    word b[MAXW];
    word d[MAXW];
    word drev[MAXW];
    word f[MAXW];
    int list[MAXK];
    int k;
} state;

static int N, M, W, TOP;
static long long P, Q;
static int strict_mode;
static int L[MAXN + 1];
static int split_depth = -1;
static long long jobs = 1, job_id = 0;
static long long piece_counter = 0;
static long long nodes = 0, pruned = 0, pair_conflicts = 0, found = 0, owned_pieces = 0;
static long long node_limit = -1;
static long long recheck_failures = 0;
static int stop_at_first = 0;
static int max_depth_seen = 0;
static int broken_mode = 0;
static int smallest_first = 0;
static int quiet_found = 0;

static inline int getbit(const word *a, int i) { return (int)((a[i >> 6] >> (i & 63)) & 1u); }
static inline void setbit(word *a, int i) { a[i >> 6] |= (word)1 << (i & 63); }

static inline word wshl(const word *a, int s, int i) {
    int j = i - (s >> 6), bs = s & 63;
    if (j < 0) return 0;
    word v = a[j] << bs;
    if (bs && j > 0) v |= a[j - 1] >> (64 - bs);
    return v;
}

static inline word wshr(const word *a, int s, int i) {
    int j = i + (s >> 6), bs = s & 63;
    if (j >= W) return 0;
    word v = a[j] >> bs;
    if (bs && j + 1 < W) v |= a[j + 1] << (64 - bs);
    return v;
}

static inline word mask_upto(int t, int i) {
    if (t < 0) return 0;
    int lo = i * 64;
    if (lo > t) return 0;
    if (lo + 63 <= t) return ~(word)0;
    return ((word)1 << (t - lo + 1)) - 1;
}

static void or_shl(word *out, const word *in, int s) {
    for (int i = W - 1; i >= 0; i--) out[i] |= wshl(in, s, i);
}

static void or_shr(word *out, const word *in, int s) {
    for (int i = 0; i < W; i++) out[i] |= wshr(in, s, i);
}

static void add_mark(state *st, int m) {
    int new_diffs[MAXK];
    int nd = 0;
    for (int j = 0; j < st->k; j++) {
        int y = st->list[j];
        int e = m > y ? m - y : y - m;
        setbit(st->d, e);
        setbit(st->drev, TOP - e);
        new_diffs[nd++] = e;
    }
    setbit(st->f, m);
    or_shl(st->f, st->d, m);
    or_shr(st->f, st->drev, TOP - m);
    if (broken_mode != 2) {
        for (int j = 0; j < nd; j++) {
            or_shl(st->f, st->b, new_diffs[j]);
            or_shr(st->f, st->b, new_diffs[j]);
        }
    }
    if (broken_mode != 1) {
        for (int j = 0; j < st->k; j++) {
            int y = st->list[j];
            if (((m + y) & 1) == 0) setbit(st->f, (m + y) / 2);
        }
    }
    if (broken_mode != 3) {
        for (int e = 1; e <= N; e++) {
            if (m + e <= M && m + e > L[e]) setbit(st->f, m + e);
            if (m - e >= 0 && m > L[e]) setbit(st->f, m - e);
        }
    }
    setbit(st->b, m);
    st->list[st->k++] = m;
    int last = M >> 6;
    st->f[last] &= mask_upto(M, last);
    for (int i = last + 1; i < W; i++) st->f[i] = 0;
}

static int count_options(const state *st, int d) {
    int lim = L[d];
    int count = 0;
    int top_word = lim >> 6;
    for (int i = 0; i <= top_word; i++) {
        word m1 = mask_upto(lim, i);
        word m2 = mask_upto(lim - d, i);
        word g = ~st->f[i];
        word bl = wshl(st->b, d, i);
        word t1 = bl & g & m1;
        word t2 = wshr(st->b, d, i) & g & m2;
        word t3 = broken_mode == 4 ? 0 : g & ~wshr(st->f, d, i) & ~bl & ~wshr(st->b, 2 * d, i) & m2;
        count += __builtin_popcountll(t1) + __builtin_popcountll(t2) + __builtin_popcountll(t3);
    }
    return count;
}

static int independent_score_ok(const state *st, long long *num, long long *den) {
    static int larger_of[4096];
    int marks[MAXK] = {0};
    int k = st->k;
    *num = 0;
    *den = 1;
    if (k < 1) return 0;
    for (int i = 0; i < k; i++) marks[i] = st->list[i];
    for (int i = 1; i < k; i++) {
        int v = marks[i], j = i - 1;
        while (j >= 0 && marks[j] > v) { marks[j + 1] = marks[j]; j--; }
        marks[j + 1] = v;
    }
    if (marks[0] != 0) return 0;
    for (int e = 0; e < 4096; e++) larger_of[e] = -1;
    for (int i = 0; i < k; i++)
        for (int j = i + 1; j < k; j++) {
            int e = marks[j] - marks[i];
            if (e <= 0 || larger_of[e] >= 0) return 0;
            larger_of[e] = marks[j];
        }
    long long bn = 0, bd = 1;
    for (int e = 1; e <= N; e++) {
        if (larger_of[e] < 0) return 0;
        long long hn = larger_of[e] + 1;
        if (hn * bd > bn * e) { bn = hn; bd = e; }
    }
    *num = bn;
    *den = bd;
    if (strict_mode) return bn * Q < P * bd;
    return bn * Q <= P * bd;
}

static void report_found(const state *st) {
    long long num, den;
    int ok = independent_score_ok(st, &num, &den);
    found++;
    if (!ok) recheck_failures++;
    if (quiet_found && ok) return;
    int marks[MAXK];
    for (int i = 0; i < st->k; i++) marks[i] = st->list[i];
    for (int i = 1; i < st->k; i++) {
        int v = marks[i], j = i - 1;
        while (j >= 0 && marks[j] > v) { marks[j + 1] = marks[j]; j--; }
        marks[j + 1] = v;
    }
    printf("FOUND recheck=%s score=%lld/%lld marks:", ok ? "ok" : "FAILED", num, den);
    for (int i = 0; i < st->k; i++) printf(" %d", marks[i]);
    printf("\n");
    fflush(stdout);
}

static void search(const state *st, int depth) {
    nodes++;
    if (depth > max_depth_seen) max_depth_seen = depth;
    if (depth == split_depth) {
        long long idx = piece_counter++;
        if (idx % jobs != job_id) return;
        owned_pieces++;
    }
    if (node_limit >= 0 && nodes > node_limit) return;
    int best_d = -1, best_c = 1 << 30;
    for (int d = 1; d <= N; d++) {
        if (getbit(st->d, d)) continue;
        int c = count_options(st, d);
        if (c == 0) { pruned++; return; }
        if (smallest_first) {
            if (best_d < 0) { best_d = d; best_c = c; }
            continue;
        }
        if (c < best_c) {
            best_c = c;
            best_d = d;
            if (c == 1) break;
        }
    }
    if (best_d < 0) {
        report_found(st);
        if (stop_at_first) {
            printf("STOP after first found, nodes=%lld\n", nodes);
            exit(0);
        }
        return;
    }
    int d = best_d, lim = L[d];
    int top_word = lim >> 6;
    word t1[MAXW], t2[MAXW], t3[MAXW];
    for (int i = 0; i <= top_word; i++) {
        word m1 = mask_upto(lim, i);
        word m2 = mask_upto(lim - d, i);
        word g = ~st->f[i];
        word bl = wshl(st->b, d, i);
        t1[i] = bl & g & m1;
        t2[i] = wshr(st->b, d, i) & g & m2;
        t3[i] = broken_mode == 4 ? 0 : g & ~wshr(st->f, d, i) & ~bl & ~wshr(st->b, 2 * d, i) & m2;
    }
    state child;
    for (int i = 0; i <= top_word; i++) {
        word t = t1[i];
        while (t) {
            int pos = i * 64 + __builtin_ctzll(t);
            t &= t - 1;
            child = *st;
            add_mark(&child, pos);
            search(&child, depth + 1);
        }
    }
    for (int i = 0; i <= top_word; i++) {
        word t = t2[i];
        while (t) {
            int pos = i * 64 + __builtin_ctzll(t);
            t &= t - 1;
            child = *st;
            add_mark(&child, pos);
            search(&child, depth + 1);
        }
    }
    for (int i = 0; i <= top_word; i++) {
        word t = t3[i];
        while (t) {
            int a = i * 64 + __builtin_ctzll(t);
            t &= t - 1;
            child = *st;
            add_mark(&child, a);
            if (getbit(child.f, a + d)) { pair_conflicts++; continue; }
            add_mark(&child, a + d);
            search(&child, depth + 1);
        }
    }
}

static double cpu_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static double wall_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {
    if (argc < 5) {
        fprintf(stderr, "usage: %s N P Q strict|nonstrict [split_depth jobs job_id] [-first] [-limit n] [-broken k]\n", argv[0]);
        return 1;
    }
    N = atoi(argv[1]);
    P = atoll(argv[2]);
    Q = atoll(argv[3]);
    strict_mode = strcmp(argv[4], "strict") == 0;
    if (!strict_mode && strcmp(argv[4], "nonstrict") != 0) { fprintf(stderr, "mode?\n"); return 1; }
    int argi = 5;
    if (argc >= 8 && argv[5][0] != '-') {
        split_depth = atoi(argv[5]);
        jobs = atoll(argv[6]);
        job_id = atoll(argv[7]);
        argi = 8;
    }
    for (; argi < argc; argi++) {
        if (strcmp(argv[argi], "-first") == 0) stop_at_first = 1;
        else if (strcmp(argv[argi], "-smallest") == 0) smallest_first = 1;
        else if (strcmp(argv[argi], "-quiet") == 0) quiet_found = 1;
        else if (strcmp(argv[argi], "-limit") == 0 && argi + 1 < argc) node_limit = atoll(argv[++argi]);
        else if (strcmp(argv[argi], "-broken") == 0 && argi + 1 < argc) broken_mode = atoi(argv[++argi]);
        else { fprintf(stderr, "bad arg %s\n", argv[argi]); return 1; }
    }
    if (N < 1 || N > MAXN) { fprintf(stderr, "N out of range\n"); return 1; }
    for (int d = 1; d <= N; d++) {
        long long pd = P * d;
        long long bound = strict_mode ? (pd + Q - 1) / Q - 2 : pd / Q - 1;
        if (broken_mode == 5) bound += 1;
        L[d] = (int)bound;
    }
    M = L[N];
    W = M / 64 + 1;
    TOP = W * 64 - 1;
    if (W > MAXW) { fprintf(stderr, "M too large\n"); return 1; }
    double c0 = cpu_seconds(), w0 = wall_seconds();
    printf("N=%d R=%lld/%lld mode=%s M=%d W=%d split=%d jobs=%lld job=%lld broken=%d\n",
           N, P, Q, strict_mode ? "strict" : "nonstrict", M, W, split_depth, jobs, job_id, broken_mode);
    int impossible = 0;
    for (int d = 1; d <= N; d++) if (L[d] < d) impossible = 1;
    if (impossible) {
        printf("ROOT_IMPOSSIBLE some L(d)<d\n");
    } else {
        state root;
        memset(&root, 0, sizeof root);
        add_mark(&root, 0);
        search(&root, 0);
    }
    double c1 = cpu_seconds(), w1 = wall_seconds();
    printf("RESULT N=%d R=%lld/%lld mode=%s job=%lld/%lld found=%lld recheck_failures=%lld nodes=%lld pruned=%lld pair_conflicts=%lld pieces_total=%lld pieces_owned=%lld maxdepth=%d cpu=%.2f wall=%.2f limit_hit=%d\n",
           N, P, Q, strict_mode ? "strict" : "nonstrict", job_id, jobs, found, recheck_failures, nodes, pruned, pair_conflicts,
           piece_counter, owned_pieces, max_depth_seen, c1 - c0, w1 - w0, node_limit >= 0 && nodes > node_limit);
    return 0;
}
