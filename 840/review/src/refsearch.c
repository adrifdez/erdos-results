#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum {
    MAX_MARKS = 16,
    MAX_DIAM = 120,
    SUM_SPACE = 256,
    MAX_LOSS = 128,
    NO_ROOM = 1000000,
    MAX_THREADS = 64
};

typedef struct {
    int marks;
    int diameter;
    int limit;
    int bound_level;
    int symmetric;
    int split_depth;
    int verify;
    int threads;
    int lambda[MAX_MARKS + 1][MAX_DIAM + 2];
} Problem;

typedef struct {
    uint64_t count[MAX_LOSS + 1];
    int has_witness[MAX_LOSS + 1];
    int witness[MAX_LOSS + 1][MAX_MARKS];
    uint64_t nodes;
    uint64_t leaves_checked;
    uint64_t verify_failures;
} Tally;

typedef struct {
    const Problem *problem;
    int elements[MAX_MARKS];
    uint8_t sums[MAX_MARKS][SUM_SPACE];
    Tally tally;
    int collecting;
    int *tasks;
    size_t task_count;
    size_t task_capacity;
} Walker;

typedef struct {
    const Problem *problem;
    const int *tasks;
    size_t task_count;
    size_t next;
    size_t finished;
    Tally *tallies;
} Pool;

static int pair_total(int marks) { return marks * (marks + 1) / 2; }

static double wall_seconds(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}

static double cpu_seconds(void) {
    struct timespec t;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}

static void fail(const char *message) {
    fprintf(stderr, "refsearch: %s\n", message);
    exit(2);
}

static int sumset_size_direct(const int *set, int size) {
    uint8_t seen[SUM_SPACE];
    memset(seen, 0, sizeof seen);
    int distinct = 0;
    for (int i = 0; i < size; i++)
        for (int j = i; j < size; j++) {
            int t = set[i] + set[j];
            if (!seen[t]) {
                seen[t] = 1;
                distinct++;
            }
        }
    return distinct;
}

static int lexicographically_smaller(const int *a, const int *b, int size) {
    for (int i = 0; i < size; i++) {
        if (a[i] != b[i]) return a[i] < b[i];
    }
    return 0;
}

static void record_leaf(Walker *w, int depth, int last_mark, int loss, uint64_t weight) {
    const Problem *p = w->problem;
    int set[MAX_MARKS];
    set[0] = 0;
    for (int i = 0; i < depth; i++) set[i + 1] = w->elements[2 + i];
    set[depth + 1] = last_mark;
    set[depth + 2] = p->diameter;
    if (p->verify == 1) {
        w->tally.leaves_checked++;
        int size = sumset_size_direct(set, p->marks);
        if (pair_total(p->marks) - size != loss) w->tally.verify_failures++;
    }
    if (p->verify == 2) {
        flockfile(stdout);
        printf("set %d", loss);
        for (int i = 0; i < p->marks; i++) printf(" %d", set[i]);
        printf("\n");
        funlockfile(stdout);
    }
    w->tally.count[loss] += weight;
    if (!w->tally.has_witness[loss] || lexicographically_smaller(set, w->tally.witness[loss], p->marks)) {
        w->tally.has_witness[loss] = 1;
        memcpy(w->tally.witness[loss], set, sizeof set);
    }
}

static int sum_of_smallest(const int *histogram, int cap, int need) {
    int total = 0;
    for (int v = 0; v <= cap && need > 0; v++) {
        int take = histogram[v] < need ? histogram[v] : need;
        total += take * v;
        need -= take;
    }
    return need > 0 ? NO_ROOM : total;
}

static void push_task(Walker *w, int depth) {
    if (w->task_count == w->task_capacity) {
        w->task_capacity = w->task_capacity ? 2 * w->task_capacity : 1024;
        w->tasks = realloc(w->tasks, w->task_capacity * MAX_MARKS * sizeof(int));
        if (!w->tasks) fail("out of memory");
    }
    int *slot = w->tasks + w->task_count * MAX_MARKS;
    slot[0] = depth;
    for (int i = 0; i < depth; i++) slot[1 + i] = w->elements[2 + i];
    w->task_count++;
}

static void add_mark(Walker *w, int depth, int x) {
    int placed = depth + 2;
    uint8_t *next = w->sums[depth + 1];
    memcpy(next, w->sums[depth], SUM_SPACE);
    for (int i = 0; i < placed; i++) next[x + w->elements[i]] = 1;
    next[2 * x] = 1;
    w->elements[placed] = x;
}

static void walk(Walker *w, int depth, int last, int top, int loss) {
    const Problem *p = w->problem;
    w->tally.nodes++;
    int remaining = p->marks - 2 - depth;
    int slack = p->limit - loss;
    int lo = last + 1;
    if (slack < 0 || top - lo + 1 < remaining) return;
    const uint8_t *s = w->sums[depth];
    int placed = depth + 2;
    uint8_t cost[SUM_SPACE];
    for (int x = lo; x <= top; x++) cost[x] = s[2 * x];
    for (int i = 0; i < placed; i++) {
        const uint8_t *shifted = s + w->elements[i];
        for (int x = lo; x <= top; x++) cost[x] += shifted[x];
    }
    if (remaining == 1) {
        for (int x = lo; x <= top; x++) {
            if (cost[x] > slack) continue;
            if (p->symmetric && depth == 0 && x > p->diameter - x) continue;
            uint64_t weight = 1;
            if (p->symmetric) {
                int second = depth == 0 ? x : w->elements[2];
                weight = second < p->diameter - x ? 2 : 1;
            }
            record_leaf(w, depth, x, loss + cost[x], weight);
        }
        return;
    }
    int need = remaining - 1;
    int cap = slack + 1;
    int suffix_min[SUM_SPACE];
    int variable_top = p->symmetric && depth == 0;
    if (p->bound_level >= 1 && !variable_top) {
        int histogram[MAX_LOSS + 2];
        memset(histogram, 0, sizeof(int) * (size_t)(cap + 1));
        for (int x = top; x >= lo; x--) {
            suffix_min[x] = sum_of_smallest(histogram, cap, need);
            histogram[cost[x] < cap ? cost[x] : cap]++;
        }
    }
    for (int x = lo; x <= top; x++) {
        int child_top = variable_top ? p->diameter - x : top;
        int room = child_top - x;
        if (room < need) break;
        int future = 0;
        if (p->bound_level >= 2) future += p->lambda[need][room];
        if (p->bound_level >= 1) {
            int smallest;
            if (variable_top) {
                int histogram[MAX_LOSS + 2];
                memset(histogram, 0, sizeof(int) * (size_t)(cap + 1));
                for (int y = x + 1; y <= child_top; y++) histogram[cost[y] < cap ? cost[y] : cap]++;
                smallest = sum_of_smallest(histogram, cap, need);
            } else {
                smallest = suffix_min[x];
            }
            future += smallest;
        }
        if (future > slack) break;
        if (cost[x] + future > slack) continue;
        add_mark(w, depth, x);
        if (w->collecting && depth + 1 == p->split_depth) {
            push_task(w, depth + 1);
            continue;
        }
        walk(w, depth + 1, x, child_top, loss + cost[x]);
    }
}

static void init_walker(Walker *w, const Problem *p) {
    memset(w, 0, sizeof *w);
    w->problem = p;
    w->elements[0] = 0;
    w->elements[1] = p->diameter;
    memset(w->sums[0], 0, SUM_SPACE);
    w->sums[0][0] = 1;
    w->sums[0][p->diameter] = 1;
    w->sums[0][2 * p->diameter] = 1;
}

static int replay(Walker *w, const int *task, int *last, int *top) {
    const Problem *p = w->problem;
    int depth = task[0];
    int loss = 0;
    *top = p->diameter - 1;
    *last = 0;
    for (int d = 0; d < depth; d++) {
        int x = task[1 + d];
        const uint8_t *s = w->sums[d];
        int increment = s[2 * x];
        for (int i = 0; i < d + 2; i++) increment += s[x + w->elements[i]];
        loss += increment;
        add_mark(w, d, x);
        if (p->symmetric && d == 0) *top = p->diameter - x;
        *last = x;
    }
    return loss;
}

static void *worker(void *argument) {
    Pool *pool = argument;
    Walker *w = malloc(sizeof *w);
    if (!w) fail("out of memory");
    init_walker(w, pool->problem);
    for (;;) {
        size_t index = __atomic_fetch_add(&pool->next, 1, __ATOMIC_RELAXED);
        if (index >= pool->task_count) break;
        const int *task = pool->tasks + index * MAX_MARKS;
        int last, top;
        int loss = replay(w, task, &last, &top);
        walk(w, task[0], last, top, loss);
    }
    size_t slot = __atomic_fetch_add(&pool->finished, 1, __ATOMIC_RELAXED);
    pool->tallies[slot] = w->tally;
    free(w);
    return NULL;
}

static void merge(Tally *into, const Tally *from, int marks) {
    into->nodes += from->nodes;
    into->leaves_checked += from->leaves_checked;
    into->verify_failures += from->verify_failures;
    for (int l = 0; l <= MAX_LOSS; l++) {
        into->count[l] += from->count[l];
        if (from->has_witness[l] &&
            (!into->has_witness[l] || lexicographically_smaller(from->witness[l], into->witness[l], marks))) {
            into->has_witness[l] = 1;
            memcpy(into->witness[l], from->witness[l], sizeof from->witness[l]);
        }
    }
}

static Tally run_cell(const Problem *p) {
    Tally total;
    memset(&total, 0, sizeof total);
    Walker *root = malloc(sizeof *root);
    if (!root) fail("out of memory");
    init_walker(root, p);
    int interior = p->marks - 2;
    if (p->threads <= 1 || p->split_depth <= 0 || p->split_depth >= interior) {
        walk(root, 0, 0, p->diameter - 1, 0);
        total = root->tally;
        free(root);
        return total;
    }
    root->collecting = 1;
    walk(root, 0, 0, p->diameter - 1, 0);
    merge(&total, &root->tally, p->marks);
    Pool pool;
    memset(&pool, 0, sizeof pool);
    pool.problem = p;
    pool.tasks = root->tasks;
    pool.task_count = root->task_count;
    pool.tallies = calloc(MAX_THREADS + 1, sizeof(Tally));
    if (!pool.tallies) fail("out of memory");
    pthread_t threads[MAX_THREADS];
    for (int i = 0; i < p->threads; i++)
        if (pthread_create(&threads[i], NULL, worker, &pool) != 0) fail("cannot start thread");
    for (int i = 0; i < p->threads; i++) pthread_join(threads[i], NULL);
    for (int i = 0; i < p->threads; i++) merge(&total, &pool.tallies[i], p->marks);
    free(pool.tallies);
    free(root->tasks);
    free(root);
    return total;
}

static void lambda_defaults(Problem *p) {
    for (int r = 0; r <= MAX_MARKS; r++)
        for (int m = 0; m <= MAX_DIAM + 1; m++) p->lambda[r][m] = m < r ? NO_ROOM : 0;
}

static void lambda_from_column(Problem *p, int r, const int *g_by_diameter, int last_diameter) {
    int best = -1;
    int saturated = 0;
    for (int m = 0; m <= MAX_DIAM + 1; m++) {
        if (m < r) {
            p->lambda[r][m] = NO_ROOM;
            continue;
        }
        int d = m - 1;
        if (d <= last_diameter && g_by_diameter[d] > best) best = g_by_diameter[d];
        if (best == pair_total(r)) saturated = 1;
        if (d <= last_diameter || saturated)
            p->lambda[r][m] = pair_total(r) - best;
        else
            p->lambda[r][m] = 0;
    }
}

static void load_columns(Problem *p, const char *path, int below_marks) {
    lambda_defaults(p);
    if (!path || strcmp(path, "-") == 0) return;
    FILE *f = fopen(path, "r");
    if (!f) fail("cannot open columns file");
    static int g[MAX_MARKS + 1][MAX_DIAM + 1];
    static int have[MAX_MARKS + 1][MAX_DIAM + 1];
    memset(have, 0, sizeof have);
    char line[4096];
    while (fgets(line, sizeof line, f)) {
        int r, d, value;
        if (sscanf(line, "%d %d %d", &r, &d, &value) != 3) continue;
        if (r < 3 || r > MAX_MARKS || d < r - 1 || d > MAX_DIAM) continue;
        g[r][d] = value;
        have[r][d] = 1;
    }
    fclose(f);
    for (int r = 3; r < below_marks && r <= MAX_MARKS; r++) {
        int last = r - 2;
        while (last + 1 <= MAX_DIAM && have[r][last + 1]) last++;
        if (last < r - 1) continue;
        lambda_from_column(p, r, g[r], last);
    }
}

static void print_tally(const Problem *p, const Tally *t, double wall, double cpu) {
    int best = -1;
    for (int l = 0; l <= p->limit && l <= MAX_LOSS; l++)
        if (t->count[l]) {
            best = l;
            break;
        }
    printf("cell k=%d D=%d limit=%d bound=%d sym=%d nodes=%llu wall=%.2f cpu=%.2f", p->marks, p->diameter, p->limit,
           p->bound_level, p->symmetric, (unsigned long long)t->nodes, wall, cpu);
    if (best < 0) {
        printf(" result=none g_upper=%d\n", pair_total(p->marks) - p->limit - 1);
    } else {
        printf(" result=found minloss=%d g=%d count=%llu witness=", best, pair_total(p->marks) - best,
               (unsigned long long)t->count[best]);
        for (int i = 0; i < p->marks; i++) printf("%s%d", i ? "," : "", t->witness[best][i]);
        printf("\n");
    }
    printf("histogram");
    for (int l = 0; l <= p->limit && l <= MAX_LOSS; l++)
        if (t->count[l]) printf(" %d:%llu", l, (unsigned long long)t->count[l]);
    printf("\n");
    if (p->verify)
        printf("verify leaves=%llu failures=%llu\n", (unsigned long long)t->leaves_checked,
               (unsigned long long)t->verify_failures);
    fflush(stdout);
}

static void usage(void) {
    fprintf(stderr,
            "usage:\n"
            "  refsearch cell K D LIMIT BOUND SYM THREADS COLUMNS [VERIFY]\n"
            "  refsearch column R DMAX BOUND SYM THREADS COLUMNS\n");
    exit(2);
}

static int default_split(int marks) {
    int interior = marks - 2;
    if (interior <= 2) return 0;
    return interior - 1 < 3 ? interior - 1 : 3;
}

int main(int argc, char **argv) {
    if (argc < 2) usage();
    Problem *p = calloc(1, sizeof *p);
    if (!p) fail("out of memory");
    if (strcmp(argv[1], "cell") == 0) {
        if (argc < 9) usage();
        p->marks = atoi(argv[2]);
        p->diameter = atoi(argv[3]);
        p->limit = atoi(argv[4]);
        p->bound_level = atoi(argv[5]);
        p->symmetric = atoi(argv[6]);
        p->threads = atoi(argv[7]);
        p->verify = argc >= 10 ? atoi(argv[9]) : 0;
        if (p->marks < 3 || p->marks > MAX_MARKS || p->diameter < p->marks - 1 || p->diameter > MAX_DIAM) usage();
        if (p->limit < 0 || p->limit >= MAX_LOSS || p->threads < 1 || p->threads > MAX_THREADS) usage();
        load_columns(p, argv[8], p->marks);
        p->split_depth = default_split(p->marks);
        double w0 = wall_seconds(), c0 = cpu_seconds();
        Tally t = run_cell(p);
        print_tally(p, &t, wall_seconds() - w0, cpu_seconds() - c0);
        return t.verify_failures ? 1 : 0;
    }
    if (strcmp(argv[1], "column") == 0) {
        if (argc < 8) usage();
        int r = atoi(argv[2]);
        int dmax = atoi(argv[3]);
        p->bound_level = atoi(argv[4]);
        p->symmetric = atoi(argv[5]);
        p->threads = atoi(argv[6]);
        p->marks = r;
        if (r < 3 || r > MAX_MARKS || dmax > MAX_DIAM) usage();
        load_columns(p, argv[7], r);
        p->split_depth = default_split(r);
        for (int d = r - 1; d <= dmax; d++) {
            p->diameter = d;
            int floor_loss = pair_total(r) - (2 * d + 1);
            if (floor_loss < 0) floor_loss = 0;
            double w0 = wall_seconds(), c0 = cpu_seconds();
            uint64_t nodes = 0;
            for (int limit = floor_loss;; limit++) {
                if (limit >= MAX_LOSS) fail("loss limit exceeded");
                p->limit = limit;
                Tally t = run_cell(p);
                nodes += t.nodes;
                if (t.count[limit] == 0) {
                    for (int l = 0; l < limit; l++)
                        if (t.count[l]) fail("found a set below a refuted limit");
                    continue;
                }
                for (int l = 0; l < limit; l++)
                    if (t.count[l]) fail("found a set below a refuted limit");
                int size = sumset_size_direct(t.witness[limit], r);
                if (pair_total(r) - size != limit) fail("witness does not match its loss");
                printf("%d %d %d %llu", r, d, size, (unsigned long long)t.count[limit]);
                for (int i = 0; i < r; i++) printf(" %d", t.witness[limit][i]);
                printf(" nodes=%llu wall=%.2f cpu=%.2f\n", (unsigned long long)nodes, wall_seconds() - w0,
                       cpu_seconds() - c0);
                fflush(stdout);
                if (limit == 0) return 0;
                break;
            }
        }
        return 0;
    }
    usage();
    return 0;
}
