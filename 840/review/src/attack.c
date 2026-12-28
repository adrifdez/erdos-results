#define _GNU_SOURCE
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_MARKS = 16, MAX_DIAM = 160, SUM_SPACE = 2 * MAX_DIAM + 2 };

typedef struct {
    uint64_t state;
} Random;

static uint64_t next_random(Random *r) {
    r->state ^= r->state << 13;
    r->state ^= r->state >> 7;
    r->state ^= r->state << 17;
    return r->state;
}

static int random_below(Random *r, int n) { return (int)(next_random(r) % (uint64_t)n); }

static double random_unit(Random *r) { return (double)(next_random(r) >> 11) * (1.0 / 9007199254740992.0); }

static int sumset_size(const int *set, int size) {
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

static int compare_ints(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

typedef struct {
    int marks;
    int diameter;
    int elements[MAX_MARKS];
    uint8_t used[MAX_DIAM + 1];
    int count[SUM_SPACE];
    int distinct;
} Annealer;

static void add_sum(Annealer *a, int t) {
    if (a->count[t]++ == 0) a->distinct++;
}

static void remove_sum(Annealer *a, int t) {
    if (--a->count[t] == 0) a->distinct--;
}

static void rebuild(Annealer *a) {
    memset(a->count, 0, sizeof a->count);
    a->distinct = 0;
    for (int i = 0; i < a->marks; i++)
        for (int j = i; j < a->marks; j++) add_sum(a, a->elements[i] + a->elements[j]);
}

static int move_delta(Annealer *a, int index, int to) {
    int from = a->elements[index];
    int before = a->distinct;
    for (int j = 0; j < a->marks; j++) {
        if (j == index) continue;
        remove_sum(a, from + a->elements[j]);
    }
    remove_sum(a, 2 * from);
    for (int j = 0; j < a->marks; j++) {
        if (j == index) continue;
        add_sum(a, to + a->elements[j]);
    }
    add_sum(a, 2 * to);
    a->elements[index] = to;
    return a->distinct - before;
}

static void random_start(Annealer *a, Random *r) {
    memset(a->used, 0, sizeof a->used);
    a->elements[0] = 0;
    a->elements[1] = a->diameter;
    a->used[0] = a->used[a->diameter] = 1;
    for (int i = 2; i < a->marks; i++) {
        int x;
        do x = 1 + random_below(r, a->diameter - 1);
        while (a->used[x]);
        a->used[x] = 1;
        a->elements[i] = x;
    }
    rebuild(a);
}

static void print_set(const char *tag, int marks, int diameter, const int *elements, int size) {
    int sorted[MAX_MARKS];
    memcpy(sorted, elements, sizeof(int) * (size_t)marks);
    qsort(sorted, (size_t)marks, sizeof(int), compare_ints);
    printf("%s k=%d D=%d sumset=%d set=", tag, marks, diameter, size);
    for (int i = 0; i < marks; i++) printf("%s%d", i ? "," : "", sorted[i]);
    printf("\n");
}

static int anneal(int marks, int diameter, int target, long iterations, int restarts, uint64_t seed) {
    Annealer a;
    memset(&a, 0, sizeof a);
    a.marks = marks;
    a.diameter = diameter;
    Random r = {seed * 0x9E3779B97F4A7C15ull + 12345};
    int best = -1;
    int best_set[MAX_MARKS];
    for (int restart = 0; restart < restarts; restart++) {
        random_start(&a, &r);
        if (a.distinct > best) {
            best = a.distinct;
            memcpy(best_set, a.elements, sizeof best_set);
        }
        double hot = 2.5, cold = 0.15;
        for (long step = 0; step < iterations; step++) {
            double temperature = hot * pow(cold / hot, (double)step / (double)iterations);
            int index = 2 + random_below(&r, marks - 2);
            int from = a.elements[index];
            int to;
            if (random_below(&r, 3) == 0) {
                to = from + (random_below(&r, 2) ? 1 : -1) * (1 + random_below(&r, 3));
            } else {
                to = 1 + random_below(&r, diameter - 1);
            }
            if (to <= 0 || to >= diameter || a.used[to]) continue;
            int delta = move_delta(&a, index, to);
            if (delta >= 0 || random_unit(&r) < exp(delta / temperature)) {
                a.used[from] = 0;
                a.used[to] = 1;
                if (a.distinct > best) {
                    best = a.distinct;
                    memcpy(best_set, a.elements, sizeof best_set);
                    if (best >= target) {
                        int check = sumset_size(best_set, marks);
                        print_set(check >= target ? "BEATS" : "BUG", marks, diameter, best_set, check);
                    }
                }
            } else {
                move_delta(&a, index, from);
            }
        }
    }
    int check = sumset_size(best_set, marks);
    if (check != best) {
        fprintf(stderr, "incremental sumset disagrees\n");
        return 2;
    }
    print_set(best >= target ? "best-beats" : "best", marks, diameter, best_set, best);
    return 0;
}

static void symmetric_scan(int marks, int dmin, int dmax) {
    for (int diameter = dmin; diameter <= dmax; diameter++) {
        int pairs = (marks - 2) / 2;
        int middle = (marks - 2) % 2;
        if (middle && diameter % 2) {
            printf("sym k=%d D=%d none\n", marks, diameter);
            continue;
        }
        int half_top = (diameter - 1) / 2;
        int choose[MAX_MARKS];
        int best = -1;
        long long count = 0;
        int best_set[MAX_MARKS];
        if (pairs > half_top) {
            printf("sym k=%d D=%d none\n", marks, diameter);
            continue;
        }
        for (int i = 0; i < pairs; i++) choose[i] = i + 1;
        for (;;) {
            int set[MAX_MARKS];
            int n = 0;
            set[n++] = 0;
            set[n++] = diameter;
            for (int i = 0; i < pairs; i++) {
                set[n++] = choose[i];
                set[n++] = diameter - choose[i];
            }
            if (middle) set[n++] = diameter / 2;
            int size = sumset_size(set, n);
            if (size > best) {
                best = size;
                count = 1;
                memcpy(best_set, set, sizeof set);
            } else if (size == best) {
                count++;
            }
            int i = pairs - 1;
            while (i >= 0 && choose[i] == half_top - (pairs - 1 - i)) i--;
            if (i < 0) break;
            choose[i]++;
            for (int j = i + 1; j < pairs; j++) choose[j] = choose[j - 1] + 1;
        }
        print_set("sym", marks, diameter, best_set, best);
        printf("symcount k=%d D=%d count=%lld\n", marks, diameter, count);
    }
}

static void moved_rulers(int marks, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "cannot open %s\n", path);
        exit(2);
    }
    int best[2 * MAX_DIAM + 1];
    int best_set[2 * MAX_DIAM + 1][MAX_MARKS];
    for (int d = 0; d <= 2 * MAX_DIAM; d++) best[d] = -1;
    int ruler[MAX_MARKS];
    long rulers = 0;
    while (1) {
        int ok = 1;
        for (int i = 0; i < marks; i++)
            if (fscanf(f, "%d", &ruler[i]) != 1) ok = 0;
        if (!ok) break;
        rulers++;
        int length = 0;
        for (int i = 0; i < marks; i++)
            if (ruler[i] > length) length = ruler[i];
        uint8_t present[MAX_DIAM + 1];
        memset(present, 0, sizeof present);
        for (int i = 0; i < marks; i++) present[ruler[i]] = 1;
        for (int i = 0; i < marks; i++) {
            for (int p = 0; p <= length; p++) {
                if (present[p]) continue;
                int set[MAX_MARKS];
                memcpy(set, ruler, sizeof(int) * (size_t)marks);
                set[i] = p;
                int lo = set[0], hi = set[0];
                for (int j = 1; j < marks; j++) {
                    if (set[j] < lo) lo = set[j];
                    if (set[j] > hi) hi = set[j];
                }
                for (int j = 0; j < marks; j++) set[j] -= lo;
                int d = hi - lo;
                int size = sumset_size(set, marks);
                if (size > best[d]) {
                    best[d] = size;
                    memcpy(best_set[d], set, sizeof(int) * (size_t)marks);
                }
            }
        }
    }
    fclose(f);
    printf("moved rulers=%ld\n", rulers);
    for (int d = 0; d <= MAX_DIAM; d++)
        if (best[d] >= 0) print_set("moved", marks, d, best_set[d], best[d]);
}

int main(int argc, char **argv) {
    if (argc >= 8 && strcmp(argv[1], "anneal") == 0) {
        return anneal(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atol(argv[5]), atoi(argv[6]),
                      (uint64_t)atoll(argv[7]));
    }
    if (argc >= 5 && strcmp(argv[1], "symmetric") == 0) {
        symmetric_scan(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
        return 0;
    }
    if (argc >= 4 && strcmp(argv[1], "moved") == 0) {
        moved_rulers(atoi(argv[2]), argv[3]);
        return 0;
    }
    fprintf(stderr,
            "usage:\n  attack anneal K D TARGET ITERATIONS RESTARTS SEED\n  attack symmetric K DMIN DMAX\n"
            "  attack moved K RULERS_FILE\n");
    return 2;
}
