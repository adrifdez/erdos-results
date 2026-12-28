#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

typedef unsigned __int128 u128;

enum {
    MAX_K = 15,
    MAX_DIAMETER = 126,
    TOP_COUNTER_VALUE = 15,
    UNREACHABLE = 1 << 20,
    MAX_THREADS = 64
};

typedef struct {
    u128 lo, hi;
} Bits256;

typedef struct {
    Bits256 sums;
    u128 halves;
    u128 placed;
    int loss;
    int last;
    int hi;
} Node;

typedef struct {
    u128 c0, c1, c2, c3;
} Planes;

typedef struct {
    int loss_floor[MAX_K + 1][MAX_DIAMETER + 2];
} DollTable;

typedef struct {
    int k, diameter, threshold, split_depth, collecting;
    const DollTable *doll;
    int *prefixes;
    size_t prefix_count, prefix_capacity;
    uint64_t nodes;
    uint64_t weighted_count;
    int has_witness;
    int witness[MAX_K];
    int path[MAX_K];
    Node stack[MAX_K + 1];
} Search;

typedef struct {
    uint64_t weighted_count;
    uint64_t nodes;
    int has_witness;
    int witness[MAX_K];
} TaskResult;

typedef struct {
    int k, diameter, threshold, split_depth;
    const DollTable *doll;
    const int *prefixes;
    size_t prefix_count;
    TaskResult *results;
    size_t next_task;
} SharedWork;

typedef struct {
    uint64_t weighted_count;
    uint64_t nodes;
    int has_witness;
    int witness[MAX_K];
    double cpu_seconds, wall_seconds;
} ThresholdOutcome;

typedef struct {
    int known;
    int solved;
    int loss;
    int sumset_size;
    uint64_t weighted_count;
    uint64_t nodes;
    double cpu_seconds, wall_seconds;
    int refuted_up_to;
    int witness[MAX_K];
} DiameterRecord;

typedef struct {
    int k;
    int last_diameter;
    int saturated;
    DiameterRecord rows[MAX_DIAMETER + 1];
} Column;

static int thread_count = 8;

static int full_sumset_size(int k) { return k * (k + 1) / 2; }

static u128 bit128(int i) { return (u128)1 << i; }

static u128 range_mask(int lo, int hi) {
    if (lo > hi) return 0;
    u128 upper = hi >= 127 ? ~(u128)0 : bit128(hi + 1) - 1;
    u128 lower = bit128(lo) - 1;
    return upper & ~lower;
}

static int popcount128(u128 x) {
    return __builtin_popcountll((uint64_t)x) + __builtin_popcountll((uint64_t)(x >> 64));
}

static int lowest_bit128(u128 x) {
    uint64_t lo = (uint64_t)x;
    if (lo) return __builtin_ctzll(lo);
    return 64 + __builtin_ctzll((uint64_t)(x >> 64));
}

static u128 window128(Bits256 s, int a) {
    if (a == 0) return s.lo;
    return (s.lo >> a) | (s.hi << (128 - a));
}

static Bits256 shifted_up(u128 x, int a) {
    Bits256 r;
    if (a == 0) {
        r.lo = x;
        r.hi = 0;
        return r;
    }
    r.lo = x << a;
    r.hi = x >> (128 - a);
    return r;
}

static void planes_add(Planes *p, u128 m) {
    u128 t = p->c0 & m;
    p->c0 ^= m;
    m = t;
    t = p->c1 & m;
    p->c1 ^= m;
    m = t;
    t = p->c2 & m;
    p->c2 ^= m;
    m = t;
    p->c3 ^= m;
}

static u128 planes_equal(const Planes *p, int v) {
    u128 m = (v & 1) ? p->c0 : ~p->c0;
    m &= (v & 2) ? p->c1 : ~p->c1;
    m &= (v & 4) ? p->c2 : ~p->c2;
    m &= (v & 8) ? p->c3 : ~p->c3;
    return m;
}

static int planes_value(const Planes *p, int x) {
    return (int)((p->c0 >> x) & 1) | ((int)((p->c1 >> x) & 1) << 1) | ((int)((p->c2 >> x) & 1) << 2) |
           ((int)((p->c3 >> x) & 1) << 3);
}

static void die(const char *message) {
    fprintf(stderr, "s840: %s\n", message);
    exit(2);
}

static int place(const Node *from, Node *to, int x) {
    Bits256 added = shifted_up(from->placed | bit128(x), x);
    int collisions = popcount128(added.lo & from->sums.lo) + popcount128(added.hi & from->sums.hi);
    u128 fresh_lo = added.lo & ~from->sums.lo;
    u128 fresh_hi = added.hi & ~from->sums.hi;
    u128 halves = from->halves;
    while (fresh_lo) {
        int t = lowest_bit128(fresh_lo);
        fresh_lo &= fresh_lo - 1;
        if (!(t & 1)) halves |= bit128(t >> 1);
    }
    while (fresh_hi) {
        int t = 128 + lowest_bit128(fresh_hi);
        fresh_hi &= fresh_hi - 1;
        if (!(t & 1)) halves |= bit128(t >> 1);
    }
    to->sums.lo = from->sums.lo | added.lo;
    to->sums.hi = from->sums.hi | added.hi;
    to->halves = halves;
    to->placed = from->placed | bit128(x);
    to->loss = from->loss + collisions;
    to->last = x;
    to->hi = from->hi;
    return collisions;
}

static void build_root(Node *root, int diameter) {
    Node empty;
    memset(&empty, 0, sizeof empty);
    Node with_zero;
    place(&empty, &with_zero, 0);
    place(&with_zero, root, diameter);
    root->last = 0;
    root->hi = diameter - 1;
}

static int smallest_sum(const u128 *by_value, int top_value, u128 region, int need, int cap) {
    int sum = 0;
    for (int v = 0; v <= top_value; v++) {
        int available = popcount128(by_value[v] & region);
        if (available >= need) return sum + need * v;
        sum += available * v;
        need -= available;
        if (sum + need * (v + 1) > cap) return cap + 1;
    }
    return cap + 1;
}

static void push_prefix(Search *s, int length) {
    if (s->prefix_count == s->prefix_capacity) {
        s->prefix_capacity = s->prefix_capacity ? 2 * s->prefix_capacity : 4096;
        s->prefixes = realloc(s->prefixes, s->prefix_capacity * (size_t)length * sizeof(int));
        if (!s->prefixes) die("out of memory");
    }
    memcpy(s->prefixes + s->prefix_count * (size_t)length, s->path, (size_t)length * sizeof(int));
    s->prefix_count++;
}

static void record_witness(Search *s, int depth, int x) {
    s->witness[0] = 0;
    for (int i = 0; i < depth; i++) s->witness[i + 1] = s->path[i];
    s->witness[depth + 1] = x;
    s->witness[depth + 2] = s->diameter;
    s->has_witness = 1;
}

static void finish_leaves(Search *s, int depth, const u128 *by_value, int top_value, int first, int region_top) {
    u128 feasible = 0;
    for (int v = 0; v <= top_value; v++) feasible |= by_value[v];
    if (!feasible) return;
    const Node *node = &s->stack[depth];
    int self_mirror = depth == 0 ? (s->diameter % 2 == 0 ? s->diameter / 2 : -1) : node->hi;
    uint64_t total = 2 * (uint64_t)popcount128(feasible);
    if (self_mirror >= first && self_mirror <= region_top && ((feasible >> self_mirror) & 1)) total -= 1;
    s->weighted_count += total;
    if (!s->has_witness) record_witness(s, depth, lowest_bit128(feasible));
}

static void expand(Search *s, int depth) {
    const Node *node = &s->stack[depth];
    s->nodes++;
    int remaining = s->k - 2 - depth;
    int slack = s->threshold - node->loss;
    int first = node->last + 1;
    int region_top = depth == 0 ? (remaining == 1 ? s->diameter / 2 : s->diameter - 1) : node->hi;
    if (first > region_top || slack < 0) return;
    u128 region = range_mask(first, region_top);
    Planes planes = {0, 0, 0, 0};
    u128 elements = node->placed;
    while (elements) {
        int a = lowest_bit128(elements);
        elements &= elements - 1;
        planes_add(&planes, window128(node->sums, a) & region);
    }
    planes_add(&planes, node->halves & region);
    int top_value = slack < TOP_COUNTER_VALUE ? slack : TOP_COUNTER_VALUE;
    u128 by_value[TOP_COUNTER_VALUE + 1];
    for (int v = 0; v <= top_value; v++) by_value[v] = planes_equal(&planes, v) & region;
    if (remaining == 1) {
        finish_leaves(s, depth, by_value, top_value, first, region_top);
        return;
    }
    for (int x = first; x <= region_top; x++) {
        int child_top = depth == 0 ? s->diameter - x : node->hi;
        int room = child_top - x;
        if (room < remaining - 1) break;
        int future_floor = s->doll->loss_floor[remaining - 1][room];
        if (future_floor > slack) break;
        int cap = slack - future_floor;
        int future_min = smallest_sum(by_value, top_value, range_mask(x + 1, child_top), remaining - 1, cap);
        if (future_min > cap) break;
        int cost = planes_value(&planes, x);
        if (cost + future_min > cap) continue;
        Node *child = &s->stack[depth + 1];
        if (place(node, child, x) != cost) die("incremental collision count disagrees with the counters");
        child->hi = child_top;
        s->path[depth] = x;
        if (s->collecting && depth + 1 == s->split_depth) {
            push_prefix(s, s->split_depth);
            continue;
        }
        expand(s, depth + 1);
    }
}

static void init_search(Search *s, int k, int diameter, int threshold, const DollTable *doll) {
    memset(s, 0, sizeof *s);
    s->k = k;
    s->diameter = diameter;
    s->threshold = threshold;
    s->doll = doll;
    build_root(&s->stack[0], diameter);
}

static void *worker(void *argument) {
    SharedWork *work = argument;
    Search *s = malloc(sizeof *s);
    if (!s) die("out of memory");
    for (;;) {
        size_t task = __atomic_fetch_add(&work->next_task, 1, __ATOMIC_RELAXED);
        if (task >= work->prefix_count) break;
        init_search(s, work->k, work->diameter, work->threshold, work->doll);
        const int *prefix = work->prefixes + task * (size_t)work->split_depth;
        for (int i = 0; i < work->split_depth; i++) {
            place(&s->stack[i], &s->stack[i + 1], prefix[i]);
            s->stack[i + 1].hi = i == 0 ? work->diameter - prefix[0] : s->stack[i].hi;
            s->path[i] = prefix[i];
        }
        expand(s, work->split_depth);
        TaskResult *result = &work->results[task];
        result->weighted_count = s->weighted_count;
        result->nodes = s->nodes;
        result->has_witness = s->has_witness;
        memcpy(result->witness, s->witness, sizeof result->witness);
    }
    free(s);
    return NULL;
}

static double cpu_now(void) {
    struct timespec t;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}

static double wall_now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}

static int choose_split_depth(int k) {
    int interior = k - 2;
    if (interior <= 2) return 0;
    int depth = interior - 1;
    return depth < 3 ? depth : 3;
}

static ThresholdOutcome search_threshold(int k, int diameter, int threshold, const DollTable *doll) {
    ThresholdOutcome outcome;
    memset(&outcome, 0, sizeof outcome);
    double cpu_start = cpu_now(), wall_start = wall_now();
    Search *root = malloc(sizeof *root);
    if (!root) die("out of memory");
    init_search(root, k, diameter, threshold, doll);
    int split_depth = choose_split_depth(k);
    if (split_depth == 0 || thread_count == 1) {
        expand(root, 0);
        outcome.weighted_count = root->weighted_count;
        outcome.nodes = root->nodes;
        outcome.has_witness = root->has_witness;
        memcpy(outcome.witness, root->witness, sizeof outcome.witness);
    } else {
        root->split_depth = split_depth;
        root->collecting = 1;
        expand(root, 0);
        outcome.nodes = root->nodes;
        SharedWork work;
        memset(&work, 0, sizeof work);
        work.k = k;
        work.diameter = diameter;
        work.threshold = threshold;
        work.split_depth = split_depth;
        work.doll = doll;
        work.prefixes = root->prefixes;
        work.prefix_count = root->prefix_count;
        work.results = calloc(root->prefix_count ? root->prefix_count : 1, sizeof(TaskResult));
        if (!work.results) die("out of memory");
        pthread_t threads[MAX_THREADS];
        int started = 0;
        for (int i = 0; i < thread_count; i++) {
            if (pthread_create(&threads[i], NULL, worker, &work) != 0) die("cannot start thread");
            started++;
        }
        for (int i = 0; i < started; i++) pthread_join(threads[i], NULL);
        for (size_t task = 0; task < work.prefix_count; task++) {
            const TaskResult *result = &work.results[task];
            outcome.weighted_count += result->weighted_count;
            outcome.nodes += result->nodes;
            if (result->has_witness && !outcome.has_witness) {
                outcome.has_witness = 1;
                memcpy(outcome.witness, result->witness, sizeof outcome.witness);
            }
        }
        free(work.results);
        free(root->prefixes);
    }
    free(root);
    outcome.cpu_seconds = cpu_now() - cpu_start;
    outcome.wall_seconds = wall_now() - wall_start;
    return outcome;
}

static void doll_init_small(DollTable *doll) {
    for (int r = 0; r <= MAX_K; r++)
        for (int m = 0; m <= MAX_DIAMETER + 1; m++) doll->loss_floor[r][m] = m < r ? UNREACHABLE : 0;
}

static void doll_set_column(DollTable *doll, const Column *column) {
    int k = column->k;
    int best = 0;
    int contiguous = 1;
    for (int m = 0; m <= MAX_DIAMETER + 1; m++) {
        if (m < k) {
            doll->loss_floor[k][m] = UNREACHABLE;
            continue;
        }
        int diameter = m - 1;
        int known_row = contiguous && diameter <= column->last_diameter && column->rows[diameter].solved;
        if (!known_row && !(column->saturated && diameter > column->last_diameter)) contiguous = 0;
        if (known_row && column->rows[diameter].sumset_size > best) best = column->rows[diameter].sumset_size;
        doll->loss_floor[k][m] = contiguous ? full_sumset_size(k) - best : 0;
    }
}

static int sumset_size_of(const int *set, int size) {
    unsigned char seen[2 * MAX_DIAMETER + 2];
    memset(seen, 0, sizeof seen);
    int total = 0;
    for (int i = 0; i < size; i++)
        for (int j = i; j < size; j++) {
            int t = set[i] + set[j];
            if (!seen[t]) {
                seen[t] = 1;
                total++;
            }
        }
    return total;
}

static void flush_file(FILE *file, int durable) {
    fflush(file);
    if (durable) fsync(fileno(file));
}

static void checkpoint_path(char *buffer, size_t size, const char *directory, int k) {
    snprintf(buffer, size, "%s/k%d.ckpt", directory, k);
}

static int parse_checkpoint_line(const char *line, int k, Column *column) {
    char kind;
    int diameter, loss;
    unsigned long long nodes;
    double cpu, wall;
    int consumed = 0;
    if (sscanf(line, " %c %d %d %llu %lf %lf%n", &kind, &diameter, &loss, &nodes, &cpu, &wall, &consumed) != 6)
        return 0;
    if (diameter < k - 1 || diameter > MAX_DIAMETER || loss < 0) return 0;
    DiameterRecord *row = &column->rows[diameter];
    if (kind == 'R') {
        if (row->solved) return 0;
        row->known = 1;
        if (loss > row->refuted_up_to) row->refuted_up_to = loss;
        row->nodes += nodes;
        row->cpu_seconds += cpu;
        row->wall_seconds += wall;
        return 1;
    }
    if (kind != 'S') return 0;
    const char *rest = line + consumed;
    int sumset_size;
    unsigned long long weighted_count;
    int used;
    if (sscanf(rest, " %d %llu%n", &sumset_size, &weighted_count, &used) != 2) return 0;
    rest += used;
    int witness[MAX_K];
    for (int i = 0; i < k; i++) {
        if (sscanf(rest, " %d%n", &witness[i], &used) != 1) return 0;
        rest += used;
    }
    if (witness[0] != 0 || witness[k - 1] != diameter) return 0;
    for (int i = 1; i < k; i++)
        if (witness[i] <= witness[i - 1]) return 0;
    if (sumset_size_of(witness, k) != sumset_size || full_sumset_size(k) - sumset_size != loss) return 0;
    row->known = 1;
    row->solved = 1;
    row->loss = loss;
    row->sumset_size = sumset_size;
    row->weighted_count = weighted_count;
    row->nodes += nodes;
    row->cpu_seconds += cpu;
    row->wall_seconds += wall;
    memcpy(row->witness, witness, sizeof witness);
    return 1;
}

static void load_checkpoint(const char *directory, int k, Column *column) {
    memset(column, 0, sizeof *column);
    column->k = k;
    column->last_diameter = -1;
    for (int d = 0; d <= MAX_DIAMETER; d++) column->rows[d].refuted_up_to = -1;
    char path[4096], temporary[4200];
    checkpoint_path(path, sizeof path, directory, k);
    FILE *file = fopen(path, "r");
    if (!file) return;
    snprintf(temporary, sizeof temporary, "%s.tmp", path);
    FILE *clean = fopen(temporary, "w");
    if (!clean) die("cannot rewrite checkpoint");
    char line[4096];
    while (fgets(line, sizeof line, file)) {
        size_t length = strlen(line);
        if (length == 0 || line[length - 1] != '\n') break;
        if (parse_checkpoint_line(line, k, column)) fputs(line, clean);
    }
    fclose(file);
    flush_file(clean, 1);
    fclose(clean);
    if (rename(temporary, path) != 0) die("cannot replace checkpoint");
}

static void append_checkpoint(const char *directory, int k, const char *line) {
    char path[4096];
    checkpoint_path(path, sizeof path, directory, k);
    FILE *file = fopen(path, "a");
    if (!file) die("cannot append to checkpoint");
    fputs(line, file);
    flush_file(file, 0);
    fclose(file);
}

static void write_column_files(const char *out_directory, const Column *column, int durable) {
    char path[4096], temporary[4200];
    snprintf(path, sizeof path, "%s/k%d.txt", out_directory, column->k);
    snprintf(temporary, sizeof temporary, "%s.tmp", path);
    FILE *file = fopen(temporary, "w");
    if (!file) die("cannot write out file");
    for (int d = column->k - 1; d <= column->last_diameter; d++) {
        const DiameterRecord *row = &column->rows[d];
        if (!row->solved) continue;
        fprintf(file, "%d %d", d, row->sumset_size);
        for (int i = 0; i < column->k; i++) fprintf(file, " %d", row->witness[i]);
        fprintf(file, " %llu\n", (unsigned long long)row->weighted_count);
    }
    flush_file(file, durable);
    fclose(file);
    if (rename(temporary, path) != 0) die("cannot replace out file");
    snprintf(path, sizeof path, "%s/stats_k%d.txt", out_directory, column->k);
    snprintf(temporary, sizeof temporary, "%s.tmp", path);
    file = fopen(temporary, "w");
    if (!file) die("cannot write stats file");
    fprintf(file, "D loss g count nodes cpu_seconds wall_seconds\n");
    for (int d = column->k - 1; d <= column->last_diameter; d++) {
        const DiameterRecord *row = &column->rows[d];
        if (!row->solved) continue;
        fprintf(file, "%d %d %d %llu %llu %.3f %.3f\n", d, row->loss, row->sumset_size,
                (unsigned long long)row->weighted_count, (unsigned long long)row->nodes, row->cpu_seconds,
                row->wall_seconds);
    }
    flush_file(file, durable);
    fclose(file);
    if (rename(temporary, path) != 0) die("cannot replace stats file");
}

static int trivial_loss_floor(int k, int diameter) {
    int floor_value = full_sumset_size(k) - (2 * diameter + 1);
    return floor_value > 0 ? floor_value : 0;
}

static void solve_diameter(const char *checkpoint_directory, int k, int diameter, const DollTable *doll, DiameterRecord *row) {
    int threshold = trivial_loss_floor(k, diameter);
    if (row->refuted_up_to + 1 > threshold) threshold = row->refuted_up_to + 1;
    char line[4096];
    for (;;) {
        ThresholdOutcome outcome = search_threshold(k, diameter, threshold, doll);
        row->nodes += outcome.nodes;
        row->cpu_seconds += outcome.cpu_seconds;
        row->wall_seconds += outcome.wall_seconds;
        if (outcome.weighted_count == 0) {
            snprintf(line, sizeof line, "R %d %d %llu %.3f %.3f\n", diameter, threshold,
                     (unsigned long long)outcome.nodes, outcome.cpu_seconds, outcome.wall_seconds);
            append_checkpoint(checkpoint_directory, k, line);
            row->refuted_up_to = threshold;
            row->known = 1;
            threshold++;
            continue;
        }
        if (!outcome.has_witness) die("solutions counted without a witness");
        int size = sumset_size_of(outcome.witness, k);
        if (full_sumset_size(k) - size != threshold) die("witness loss differs from the threshold");
        row->known = 1;
        row->solved = 1;
        row->loss = threshold;
        row->sumset_size = size;
        row->weighted_count = outcome.weighted_count;
        memcpy(row->witness, outcome.witness, sizeof row->witness);
        int length = snprintf(line, sizeof line, "S %d %d %llu %.3f %.3f %d %llu", diameter, threshold,
                              (unsigned long long)outcome.nodes, outcome.cpu_seconds, outcome.wall_seconds, size,
                              (unsigned long long)outcome.weighted_count);
        for (int i = 0; i < k; i++) length += snprintf(line + length, sizeof line - (size_t)length, " %d", outcome.witness[i]);
        snprintf(line + length, sizeof line - (size_t)length, "\n");
        append_checkpoint(checkpoint_directory, k, line);
        return;
    }
}

static void solve_column(const char *checkpoint_directory, const char *out_directory, int k, int diameter_limit, DollTable *doll, Column *column) {
    load_checkpoint(checkpoint_directory, k, column);
    for (int d = k - 1; d <= diameter_limit; d++) {
        DiameterRecord *row = &column->rows[d];
        if (!row->solved) {
            solve_diameter(checkpoint_directory, k, d, doll, row);
            fprintf(stderr, "k=%d D=%d g=%d count=%llu nodes=%llu cpu=%.2f wall=%.2f\n", k, d, row->sumset_size,
                    (unsigned long long)row->weighted_count, (unsigned long long)row->nodes, row->cpu_seconds,
                    row->wall_seconds);
        }
        column->last_diameter = d;
        if (row->sumset_size == full_sumset_size(k)) {
            column->saturated = 1;
            break;
        }
        write_column_files(out_directory, column, 0);
    }
    write_column_files(out_directory, column, 1);
    doll_set_column(doll, column);
}

static void ensure_directory(const char *path) {
    char partial[4096];
    size_t length = strlen(path);
    if (length == 0 || length >= sizeof partial) die("bad directory name");
    for (size_t i = 1; i <= length; i++) {
        if (path[i] != '/' && path[i] != '\0') continue;
        memcpy(partial, path, i);
        partial[i] = '\0';
        if (mkdir(partial, 0755) != 0 && errno != EEXIST) die("cannot create directory");
    }
}

static void usage(void) {
    fprintf(stderr,
            "usage:\n"
            "  s840 columns KMAX CKPT_DIR OUT_DIR [THREADS] [k:DMAX ...]\n"
            "  s840 probe K D LOSS CKPT_DIR [THREADS]\n"
            "  s840 diameter K D CKPT_DIR [THREADS]\n");
    exit(2);
}

static int parse_threads(const char *text) {
    int value = atoi(text);
    if (value < 1 || value > MAX_THREADS) die("thread count out of range");
    return value;
}

static void build_doll_from_checkpoints(const char *checkpoint_directory, int below_k, DollTable *doll) {
    doll_init_small(doll);
    Column *column = malloc(sizeof *column);
    if (!column) die("out of memory");
    for (int r = 3; r < below_k; r++) {
        load_checkpoint(checkpoint_directory, r, column);
        int d = r - 1;
        while (d <= MAX_DIAMETER && column->rows[d].solved) {
            column->last_diameter = d;
            if (column->rows[d].sumset_size == full_sumset_size(r)) {
                column->saturated = 1;
                break;
            }
            d++;
        }
        doll_set_column(doll, column);
    }
    free(column);
}

static void print_outcome(int k, int diameter, int loss, const ThresholdOutcome *outcome) {
    printf("k=%d D=%d loss<=%d g>=%d count=%llu nodes=%llu cpu=%.3f wall=%.3f witness=", k, diameter, loss,
           full_sumset_size(k) - loss, (unsigned long long)outcome->weighted_count, (unsigned long long)outcome->nodes,
           outcome->cpu_seconds, outcome->wall_seconds);
    if (outcome->has_witness)
        for (int i = 0; i < k; i++) printf("%s%d", i ? "," : "", outcome->witness[i]);
    else
        printf("none");
    printf("\n");
}

int main(int argc, char **argv) {
    if (argc < 2) usage();
    DollTable *doll = malloc(sizeof *doll);
    if (!doll) die("out of memory");
    if (strcmp(argv[1], "columns") == 0) {
        if (argc < 5) usage();
        int kmax = atoi(argv[2]);
        if (kmax < 3 || kmax > MAX_K) die("KMAX out of range");
        const char *checkpoint_directory = argv[3];
        const char *out_directory = argv[4];
        if (argc >= 6) thread_count = parse_threads(argv[5]);
        int diameter_limits[MAX_K + 1];
        for (int k = 0; k <= MAX_K; k++) diameter_limits[k] = MAX_DIAMETER;
        for (int i = 6; i < argc; i++) {
            int k, limit;
            if (sscanf(argv[i], "%d:%d", &k, &limit) != 2 || k < 3 || k > MAX_K || limit < 0) usage();
            diameter_limits[k] = limit < MAX_DIAMETER ? limit : MAX_DIAMETER;
        }
        ensure_directory(checkpoint_directory);
        ensure_directory(out_directory);
        doll_init_small(doll);
        Column *column = malloc(sizeof *column);
        if (!column) die("out of memory");
        for (int k = 3; k <= kmax; k++) {
            solve_column(checkpoint_directory, out_directory, k, diameter_limits[k], doll, column);
            if (!column->saturated && diameter_limits[k] == MAX_DIAMETER) die("column did not saturate");
        }
        free(column);
        return 0;
    }
    if (strcmp(argv[1], "probe") == 0) {
        if (argc < 6) usage();
        int k = atoi(argv[2]), diameter = atoi(argv[3]), loss = atoi(argv[4]);
        if (k < 3 || k > MAX_K || diameter < k - 1 || diameter > MAX_DIAMETER || loss < 0) usage();
        if (argc >= 7) thread_count = parse_threads(argv[6]);
        build_doll_from_checkpoints(argv[5], k, doll);
        ThresholdOutcome outcome = search_threshold(k, diameter, loss, doll);
        print_outcome(k, diameter, loss, &outcome);
        return 0;
    }
    if (strcmp(argv[1], "diameter") == 0) {
        if (argc < 5) usage();
        int k = atoi(argv[2]), diameter = atoi(argv[3]);
        if (k < 3 || k > MAX_K || diameter < k - 1 || diameter > MAX_DIAMETER) usage();
        if (argc >= 6) thread_count = parse_threads(argv[5]);
        build_doll_from_checkpoints(argv[4], k, doll);
        double cpu_total = 0, wall_total = 0;
        uint64_t nodes_total = 0;
        for (int loss = trivial_loss_floor(k, diameter);; loss++) {
            ThresholdOutcome outcome = search_threshold(k, diameter, loss, doll);
            print_outcome(k, diameter, loss, &outcome);
            fflush(stdout);
            cpu_total += outcome.cpu_seconds;
            wall_total += outcome.wall_seconds;
            nodes_total += outcome.nodes;
            if (outcome.weighted_count) break;
        }
        printf("total k=%d D=%d nodes=%llu cpu=%.3f wall=%.3f\n", k, diameter, (unsigned long long)nodes_total, cpu_total,
               wall_total);
        return 0;
    }
    usage();
    return 0;
}
