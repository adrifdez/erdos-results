#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>

#define W 5
#define MAXN (64 * W)
#define MAXK 64

typedef struct { uint64_t w[W]; } bits;

static int target_n, budget_k;
static bits cover_of[MAXN];
static bits cands_of[MAXN];
static bits universe;
static int q_lower[MAXN + 1];
static int use_packing = 0, use_counting = 1, use_dominance = 0, use_prefix = 1, use_lagrange = 1, use_caps = 1;
static int lagrange_rounds = 20;
static int use_fixing = 1;
static int tie_to_largest = 0, ascending_options = 0;
static int threshold_count = 0;
static int threshold_at[MAXK + 2];
static int threshold_total[MAXK + 2];
static int broken_variant = 0;
static int split_depth = 6;
static int thread_count = 1;

static atomic_long next_ticket;
static atomic_long frontier_finished;
static long long progress_every = 0;
static struct timespec start_time;
static atomic_int solution_found;
static pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;
static int global_solution[MAXK];
static int global_solution_size = -1;

typedef struct {
    long long nodes;
    long long frontier_seen;
    long long ticket;
    long long frontier_done;
    int chosen[MAXK];
    int depth;
    int counting_only;
    long long weights[MAXK + 2][MAXN];
    int weights_valid[MAXK + 2];
} worker;

static inline int bit_test(const bits *b, int i) { return (b->w[i >> 6] >> (i & 63)) & 1; }
static inline void bit_set(bits *b, int i) { b->w[i >> 6] |= 1ULL << (i & 63); }
static inline void bit_clear(bits *b, int i) { b->w[i >> 6] &= ~(1ULL << (i & 63)); }
static inline int bits_empty(const bits *b) { uint64_t acc = 0; for (int i = 0; i < W; i++) acc |= b->w[i]; return acc == 0; }
static inline int bits_count(const bits *b) { int c = 0; for (int i = 0; i < W; i++) c += __builtin_popcountll(b->w[i]); return c; }
static inline int and_count(const bits *a, const bits *b) { int c = 0; for (int i = 0; i < W; i++) c += __builtin_popcountll(a->w[i] & b->w[i]); return c; }
static inline int and_empty(const bits *a, const bits *b) { uint64_t acc = 0; for (int i = 0; i < W; i++) acc |= a->w[i] & b->w[i]; return acc == 0; }

#define FOR_EACH_BIT(setptr, var, ...) \
    for (int fe_word = 0; fe_word < W; fe_word++) { \
        uint64_t fe_rest = (setptr)->w[fe_word]; \
        while (fe_rest) { \
            int var = fe_word * 64 + __builtin_ctzll(fe_rest); \
            fe_rest &= fe_rest - 1; \
            __VA_ARGS__ \
        } \
    }

static void build_tables(int n)
{
    memset(cover_of, 0, sizeof cover_of);
    memset(cands_of, 0, sizeof cands_of);
    memset(&universe, 0, sizeof universe);
    for (int d = 0; d <= n; d++) {
        bit_set(&universe, d);
        for (int m = 0; d + m * m <= n; m++) {
            if (broken_variant == 1 && m == 7) continue;
            bit_set(&cover_of[d], d + m * m);
            bit_set(&cands_of[d + m * m], d);
        }
    }
}

static int prefix_bound_ok(const worker *wk)
{
    int sorted_desc[MAXK];
    int depth = wk->depth;
    for (int i = 0; i < depth; i++) {
        int v = wk->chosen[i], j = i;
        while (j > 0 && sorted_desc[j - 1] < v) { sorted_desc[j] = sorted_desc[j - 1]; j--; }
        sorted_desc[j] = v;
    }
    for (int j = 1; j <= depth; j++) {
        int e = sorted_desc[j - 1];
        int below = depth - j;
        int need_below = e >= 1 ? q_lower[broken_variant == 3 ? e : e - 1] : 0;
        if (need_below < below) need_below = below;
        if (need_below + j > budget_k) return 0;
    }
    return 1;
}


static int level_of(int d)
{
    int level = 0;
    while (level < threshold_count && threshold_at[level] < d) level++;
    return level;
}

static int compute_limits(const worker *wk, int budget, int *limit)
{
    for (int j = 0; j < threshold_count; j++) {
        int above = 0;
        for (int i = 0; i < wk->depth; i++) if (wk->chosen[i] > threshold_at[j]) above++;
        limit[j] = threshold_total[j] - above;
        if (limit[j] < 0) return 0;
        if (limit[j] > budget) limit[j] = budget;
    }
    return 1;
}

static void heap_sift_down(int *heap, int size, int pos, const long long *value)
{
    for (;;) {
        int left = 2 * pos + 1, best = pos;
        if (left < size && value[heap[left]] > value[heap[best]]) best = left;
        if (left + 1 < size && value[heap[left + 1]] > value[heap[best]]) best = left + 1;
        if (best == pos) return;
        int tmp = heap[pos]; heap[pos] = heap[best]; heap[best] = tmp;
        pos = best;
    }
}

static long long greedy_capped_value(int count, const long long *value, const int *level, int budget, const int *limit_in, int *picked, int *picked_len)
{
    int heap[MAXN];
    int limit[MAXK + 2];
    for (int j = 0; j < threshold_count; j++) limit[j] = use_caps ? limit_in[j] : budget;
    int size = 0;
    for (int i = 0; i < count; i++) if (value[i] > 0) heap[size++] = i;
    for (int i = size / 2 - 1; i >= 0; i--) heap_sift_down(heap, size, i, value);
    long long sum = 0;
    int taken = 0;
    *picked_len = 0;
    while (size > 0 && taken < budget) {
        int c = heap[0];
        heap[0] = heap[--size];
        heap_sift_down(heap, size, 0, value);
        int ok = 1;
        for (int j = 0; j < level[c]; j++) if (limit[j] <= 0) { ok = 0; break; }
        if (!ok) continue;
        for (int j = 0; j < level[c]; j++) limit[j]--;
        sum += value[c];
        taken++;
        picked[(*picked_len)++] = c;
    }
    return sum;
}

static int lagrange_prunes(worker *wk, const bits *uncovered, bits *allowed, int budget, const int *limit)
{
    int cand_of_index[MAXN];
    int u_list[MAXN];
    int adj[MAXN][20];
    int adj_len[MAXN];
    int level[MAXN];
    long long weight[MAXN];
    long long value[MAXN];
    int picked[MAXN];
    int hits[MAXN];
    int u_index[MAXN];
    int nu = 0, nc = 0;
    int depth = wk->depth;
    const long long *inherited = (depth > 0 && wk->weights_valid[depth - 1]) ? wk->weights[depth - 1] : NULL;
    FOR_EACH_BIT(uncovered, y, {
        u_index[y] = nu;
        u_list[nu] = y;
        weight[nu] = inherited ? inherited[y] : 1024;
        nu++;
    });
    FOR_EACH_BIT(allowed, d, {
        int len = 0;
        for (int m = 0; d + m * m <= target_n; m++) {
            int y = d + m * m;
            if (bit_test(uncovered, y) && bit_test(&cover_of[d], y)) adj[nc][len++] = u_index[y];
        }
        if (len == 0) continue;
        adj_len[nc] = len;
        level[nc] = level_of(d);
        cand_of_index[nc] = d;
        nc++;
    });
    long long step = inherited ? 256 : 512;
    int pruned = 0;
    for (int round = 0; round < lagrange_rounds; round++) {
        long long supply = 0;
        for (int i = 0; i < nu; i++) supply += weight[i];
        for (int c = 0; c < nc; c++) {
            long long s = 0;
            for (int t = 0; t < adj_len[c]; t++) s += weight[adj[c][t]];
            value[c] = s;
        }
        int picked_len;
        long long best = greedy_capped_value(nc, value, level, budget, limit, picked, &picked_len);
        if (broken_variant == 7 ? supply >= best : supply > best) { pruned = 1; break; }
        for (int i = 0; i < nu; i++) hits[i] = 0;
        for (int p = 0; p < picked_len; p++) {
            int c = picked[p];
            for (int t = 0; t < adj_len[c]; t++) hits[adj[c][t]]++;
        }
        for (int i = 0; i < nu; i++) {
            long long w = weight[i] + step * (1 - hits[i]);
            weight[i] = w < 0 ? 0 : w;
        }
        step = step * 3 / 4;
        if (step < 1) step = 1;
    }
    if (!pruned && use_fixing) {
        long long supply = 0;
        for (int i = 0; i < nu; i++) supply += weight[i];
        for (int c = 0; c < nc; c++) {
            long long s = 0;
            for (int t = 0; t < adj_len[c]; t++) s += weight[adj[c][t]];
            value[c] = s;
        }
        long long top_values[MAXK + 2];
        int top_len = 0;
        for (int c = 0; c < nc; c++) {
            long long v = value[c];
            if (top_len < budget) {
                int j = top_len++;
                while (j > 0 && top_values[j - 1] < v) { top_values[j] = top_values[j - 1]; j--; }
                top_values[j] = v;
            } else if (v > top_values[budget - 1]) {
                int j = budget - 1;
                while (j > 0 && top_values[j - 1] < v) { top_values[j] = top_values[j - 1]; j--; }
                top_values[j] = v;
            }
        }
        long long rest = 0;
        for (int j = 0; j < top_len - 1; j++) rest += top_values[j];
        long long margin = broken_variant == 8 ? -1 : 0;
        for (int c = 0; c < nc; c++) {
            if (supply > value[c] + rest + margin) bit_clear(allowed, cand_of_index[c]);
        }
    }
    if (!pruned) {
        long long *store = wk->weights[depth];
        for (int i = 0; i < nu; i++) store[u_list[i]] = weight[i];
        wk->weights_valid[depth] = 1;
    }
    return pruned;
}

static void record_solution(const worker *wk)
{
    pthread_mutex_lock(&print_lock);
    if (global_solution_size < 0) {
        global_solution_size = wk->depth;
        memcpy(global_solution, wk->chosen, sizeof(int) * wk->depth);
    }
    pthread_mutex_unlock(&print_lock);
    atomic_store(&solution_found, 1);
}

static int search(worker *wk, const bits *covered, const bits *allowed_in, int used);

static int explore(worker *wk, const bits *covered, const bits *allowed_in, int used)
{
    if (atomic_load_explicit(&solution_found, memory_order_relaxed)) return 1;
    if (wk->depth == split_depth && thread_count > 0) {
        long long index = wk->frontier_seen++;
        if (wk->counting_only) return 0;
        if (index != wk->ticket) return 0;
        int r = search(wk, covered, allowed_in, used);
        wk->frontier_done++;
        long long finished = atomic_fetch_add(&frontier_finished, 1) + 1;
        if (progress_every > 0 && finished % progress_every == 0) {
            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);
            fprintf(stderr, "progress %lld frontier nodes finished, %.1f s\n", finished, (now.tv_sec - start_time.tv_sec) + 1e-9 * (now.tv_nsec - start_time.tv_nsec));
        }
        wk->ticket = atomic_fetch_add(&next_ticket, 1);
        return r;
    }
    return search(wk, covered, allowed_in, used);
}

static int pick_branch_element(const bits *uncovered, const bits *allowed, int *best_u)
{
    int best_c = 1 << 30;
    *best_u = -1;
    FOR_EACH_BIT(uncovered, u, {
        int c = and_count(allowed, &cands_of[u]);
        if (c == 0) return 0;
        if (c < best_c || (tie_to_largest && c == best_c)) { best_c = c; *best_u = u; }
    });
    return 1;
}

static int packing_prunes(const bits *uncovered, const bits *allowed, int budget)
{
    int bucket_head[32], bucket_next[MAXN];
    for (int c = 0; c < 32; c++) bucket_head[c] = -1;
    FOR_EACH_BIT(uncovered, u, {
        int c = and_count(allowed, &cands_of[u]);
        if (c > 31) c = 31;
        bucket_next[u] = bucket_head[c];
        bucket_head[c] = u;
    });
    bits taken;
    memset(&taken, 0, sizeof taken);
    int packed = 0;
    for (int c = 1; c < 32; c++) {
        for (int u = bucket_head[c]; u >= 0; u = bucket_next[u]) {
            bits opts;
            for (int i = 0; i < W; i++) opts.w[i] = allowed->w[i] & cands_of[u].w[i];
            if (and_empty(&opts, &taken)) {
                packed++;
                for (int i = 0; i < W; i++) taken.w[i] |= opts.w[i];
            }
        }
    }
    int limit = broken_variant == 2 ? budget - 1 : budget;
    return packed > limit;
}

static int counting_prunes(const bits *uncovered, const bits *allowed, int budget, int *gain_of)
{
    int hist[64];
    memset(hist, 0, sizeof hist);
    int top = 0;
    FOR_EACH_BIT(allowed, d, {
        int g = and_count(uncovered, &cover_of[d]);
        gain_of[d] = g;
        hist[g]++;
        if (g > top) top = g;
    });
    int uncovered_total = bits_count(uncovered);
    int sum = 0, taken_count = 0;
    for (int g = top; g > 0 && taken_count < budget; g--) {
        int take = hist[g];
        if (take > budget - taken_count) take = budget - taken_count;
        sum += take * g;
        taken_count += take;
    }
    return sum < uncovered_total || (broken_variant == 5 && sum == uncovered_total);
}

static int search(worker *wk, const bits *covered, const bits *allowed_in, int used)
{
    if (wk->counting_only || wk->depth >= split_depth) wk->nodes++;
    if (use_prefix && !prefix_bound_ok(wk)) return 0;
    bits uncovered;
    for (int i = 0; i < W; i++) uncovered.w[i] = universe.w[i] & ~covered->w[i];
    if (bits_empty(&uncovered)) {
        if (used <= budget_k) { record_solution(wk); return 1; }
        return 0;
    }
    int budget = budget_k - used;
    if (budget <= 0) return 0;
    bits allowed = *allowed_in;
    if (use_dominance) {
        FOR_EACH_BIT(allowed_in, d, {
            bits hit;
            for (int i = 0; i < W; i++) hit.w[i] = uncovered.w[i] & cover_of[d].w[i];
            if (bits_empty(&hit)) { bit_clear(&allowed, d); continue; }
            bits common = broken_variant == 6 ? universe : allowed;
            bit_clear(&common, d);
            int alive = 1;
            FOR_EACH_BIT(&hit, y, {
                if (alive) {
                    for (int i = 0; i < W; i++) common.w[i] &= cands_of[y].w[i];
                    if (bits_empty(&common)) alive = 0;
                }
            });
            if (alive) bit_clear(&allowed, d);
        });
    }
    int best_u;
    if (!pick_branch_element(&uncovered, &allowed, &best_u)) return 0;
    if (use_packing && packing_prunes(&uncovered, &allowed, budget)) return 0;
    int gain_of[MAXN];
    if (use_counting) {
        if (counting_prunes(&uncovered, &allowed, budget, gain_of)) return 0;
    } else {
        FOR_EACH_BIT(&allowed, d, { gain_of[d] = and_count(&uncovered, &cover_of[d]); });
    }
    wk->weights_valid[wk->depth] = 0;
    if (use_lagrange || use_caps) {
        int limit[MAXK + 2];
        if (!compute_limits(wk, budget, limit)) return 0;
        if (use_lagrange) {
            bits before = allowed;
            if (lagrange_prunes(wk, &uncovered, &allowed, budget, limit)) return 0;
            if (memcmp(&before, &allowed, sizeof allowed) != 0 && !pick_branch_element(&uncovered, &allowed, &best_u)) return 0;
        }
    }
    int order[MAXN], order_len = 0;
    bits options;
    for (int i = 0; i < W; i++) options.w[i] = allowed.w[i] & cands_of[best_u].w[i];
    FOR_EACH_BIT(&options, d, {
        int g = ascending_options ? -gain_of[d] : gain_of[d], j = order_len++;
        while (j > 0) {
            int prev = order[j - 1];
            int pg = ascending_options ? -gain_of[prev] : gain_of[prev];
            if (!(pg < g || (pg == g && prev < d))) break;
            order[j] = prev;
            j--;
        }
        order[j] = d;
    });
    if (broken_variant == 4 && order_len > 1) order_len--;
    for (int t = 0; t < order_len; t++) {
        int d = order[t];
        bits next_cov;
        for (int i = 0; i < W; i++) next_cov.w[i] = covered->w[i] | cover_of[d].w[i];
        bits next_allowed = allowed;
        bit_clear(&next_allowed, d);
        wk->chosen[wk->depth++] = d;
        int r = explore(wk, &next_cov, &next_allowed, used + 1);
        wk->depth--;
        if (r) return 1;
        bit_clear(&allowed, d);
    }
    return 0;
}

static void *worker_main(void *arg)
{
    worker *wk = (worker *)arg;
    bits covered, allowed;
    memset(&covered, 0, sizeof covered);
    allowed = universe;
    wk->ticket = atomic_fetch_add(&next_ticket, 1);
    explore(wk, &covered, &allowed, 0);
    return NULL;
}

static void load_table(const char *path)
{
    for (int t = 0; t <= MAXN; t++) q_lower[t] = 1;
    if (!path) return;
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); exit(2); }
    int a_of[MAXK + 2];
    for (int k = 0; k < MAXK + 2; k++) a_of[k] = -1;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        int k, a;
        if (line[0] == '#') continue;
        if (sscanf(line, "%d %d", &k, &a) == 2 && k >= 1 && k < budget_k && k <= MAXK) a_of[k] = a;
    }
    fclose(f);
    int max_k = 0;
    while (max_k + 1 <= MAXK && a_of[max_k + 1] >= 0) max_k++;
    for (int k = 2; k <= max_k; k++) if (a_of[k] <= a_of[k - 1]) { fprintf(stderr, "table not increasing\n"); exit(2); }
    for (int t = 0; t <= MAXN; t++) {
        int q = max_k + 1;
        for (int k = max_k; k >= 1; k--) if (a_of[k] >= t) q = k;
        q_lower[t] = q;
    }
    threshold_count = 0;
    for (int k = 1; k <= max_k; k++) {
        threshold_at[threshold_count] = a_of[k] + 1;
        threshold_total[threshold_count] = budget_k - k - 1;
        threshold_count++;
    }
    fprintf(stderr, "table: a(1..%d) loaded, a(%d)=%d\n", max_k, max_k, max_k ? a_of[max_k] : -1);
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: bb N K [threads] [split_depth] [table|-] [flags]\n");
        return 2;
    }
    target_n = atoi(argv[1]);
    budget_k = atoi(argv[2]);
    if (argc > 3) thread_count = atoi(argv[3]);
    if (argc > 4) split_depth = atoi(argv[4]);
    const char *table = (argc > 5 && strcmp(argv[5], "-") != 0) ? argv[5] : NULL;
    if (argc > 6) {
        const char *flags = argv[6];
        if (strchr(flags, 'P')) use_packing = 1;
        if (strchr(flags, 'C')) use_counting = 0;
        if (strchr(flags, 'D')) use_dominance = 0;
        if (strchr(flags, 'Q')) use_prefix = 0;
        if (strchr(flags, 'L')) use_lagrange = 0;
        if (strchr(flags, 'K')) use_caps = 0;
        if (strchr(flags, 'M')) use_dominance = 1;
        if (strchr(flags, 'F')) use_fixing = 0;
        if (strchr(flags, 'T')) tie_to_largest = 1;
        if (strchr(flags, 'O')) ascending_options = 1;
        const char *progress = strchr(flags, 'p');
        if (progress) progress_every = atoll(progress + 1);
        const char *r = strchr(flags, 'r');
        if (r) lagrange_rounds = atoi(r + 1);
        const char *b = strchr(flags, 'b');
        if (b) broken_variant = atoi(b + 1);
    }
    if (target_n < 0 || target_n >= MAXN || budget_k < 1 || budget_k >= MAXK) { fprintf(stderr, "range\n"); return 2; }
    build_tables(target_n);
    load_table(table);
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    start_time = t0;
    worker *counter_ptr = calloc(1, sizeof(worker));
    counter_ptr->counting_only = 1;
    {
        bits covered, allowed;
        memset(&covered, 0, sizeof covered);
        allowed = universe;
        explore(counter_ptr, &covered, &allowed, 0);
    }
    long long frontier_total = counter_ptr->frontier_seen;
    int found_early = atomic_load(&solution_found);
    worker *workers = calloc(thread_count, sizeof(worker));
    pthread_t *threads = calloc(thread_count, sizeof(pthread_t));
    atomic_store(&next_ticket, 0);
    if (!found_early) {
        for (int i = 0; i < thread_count; i++) pthread_create(&threads[i], NULL, worker_main, &workers[i]);
        for (int i = 0; i < thread_count; i++) pthread_join(threads[i], NULL);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    long long nodes = counter_ptr->nodes, done = 0;
    for (int i = 0; i < thread_count; i++) { nodes += workers[i].nodes; done += workers[i].frontier_done; }
    double secs = (t1.tv_sec - t0.tv_sec) + 1e-9 * (t1.tv_nsec - t0.tv_nsec);
    if (global_solution_size >= 0) {
        int sorted[MAXK];
        int m = global_solution_size;
        memcpy(sorted, global_solution, sizeof(int) * m);
        for (int i = 1; i < m; i++) { int v = sorted[i], j = i; while (j > 0 && sorted[j - 1] > v) { sorted[j] = sorted[j - 1]; j--; } sorted[j] = v; }
        printf("N=%d K=%d FOUND size=%d set=", target_n, budget_k, m);
        for (int i = 0; i < m; i++) printf(i ? ",%d" : "%d", sorted[i]);
        printf(" nodes=%lld secs=%.3f\n", nodes, secs);
    } else {
        printf("N=%d K=%d NONE nodes=%lld frontier=%lld done=%lld secs=%.3f\n", target_n, budget_k, nodes, frontier_total, done, secs);
    }
    return 0;
}
