#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { MAX_MARK_COUNT = 64, MAX_RULER_LENGTH = 4000000 };

typedef struct {
    int mark_count;
    int64_t ratio_numerator;
    int64_t ratio_denominator;
    int strict;
    int part_index;
    int part_total;
    int prefix_depth;
    int count_all;
    int gap_sum_rule;
    int verbose;
} Settings;

static Settings settings;
static int64_t envelope[MAX_MARK_COUNT + 1];
static int position_cap[MAX_MARK_COUNT + 1];
static int marks[MAX_MARK_COUNT + 1];
static int first_solution[MAX_MARK_COUNT + 1];
static uint64_t *used_words;
static int difference_limit;
static uint64_t nodes_by_depth[MAX_MARK_COUNT + 1];
static uint64_t prefix_ticket;
static uint64_t prefixes_owned;
static uint64_t solution_count;
static int search_finished;

static int64_t floor_division(int64_t dividend, int64_t divisor)
{
    int64_t quotient = dividend / divisor;
    if (dividend % divisor != 0 && dividend < 0) quotient--;
    return quotient;
}

static int64_t triangular(int64_t count)
{
    return count * (count + 1) / 2;
}

static void explore(int depth);

static inline uint64_t difference_bit(int difference)
{
    return (used_words[difference >> 6] >> (difference & 63)) & 1;
}

static inline void set_difference(int difference)
{
    used_words[difference >> 6] |= 1ULL << (difference & 63);
}

static inline void clear_difference(int difference)
{
    used_words[difference >> 6] &= ~(1ULL << (difference & 63));
}

static int gap_sum_rule_holds(int depth)
{
    int remaining = settings.mark_count - depth;
    int64_t reach = marks[depth];
    int gap = 0;
    for (int step = 1; step <= remaining; step++) {
        do {
            gap++;
        } while (gap <= difference_limit && difference_bit(gap));
        reach += gap;
        if (reach > position_cap[depth + step]) return 0;
    }
    return 1;
}

static void enter(int depth)
{
    if (depth == settings.prefix_depth) {
        uint64_t ticket = prefix_ticket++;
        if (ticket % (uint64_t)settings.part_total != (uint64_t)settings.part_index) return;
        prefixes_owned++;
    }
    if (depth >= settings.prefix_depth || settings.part_index == 0) nodes_by_depth[depth]++;
    if (depth == settings.mark_count) {
        if (solution_count == 0) memcpy(first_solution, marks, sizeof marks);
        solution_count++;
        if (!settings.count_all) search_finished = 1;
        return;
    }
    if (settings.gap_sum_rule && !gap_sum_rule_holds(depth)) return;
    explore(depth + 1);
}

static inline int older_differences_free(int candidate, int depth)
{
    int index = depth - 2;
    for (; index >= 2; index -= 3) {
        uint64_t hit = difference_bit(candidate - marks[index]) | difference_bit(candidate - marks[index - 1]) |
                       difference_bit(candidate - marks[index - 2]);
        if (hit) return 0;
    }
    for (; index >= 0; index--)
        if (difference_bit(candidate - marks[index])) return 0;
    return 1;
}

static void explore(int depth)
{
    int previous_mark = marks[depth - 1];
    int max_gap = position_cap[depth] - previous_mark;
    if (max_gap < 1) return;
    int last_word = max_gap >> 6;
    for (int word_index = 0; word_index <= last_word && !search_finished; word_index++) {
        uint64_t free_gaps = ~used_words[word_index];
        if (word_index == last_word) free_gaps &= ~0ULL >> (63 - (max_gap & 63));
        while (free_gaps && !search_finished) {
            int candidate = previous_mark + (word_index << 6) + __builtin_ctzll(free_gaps);
            free_gaps &= free_gaps - 1;
            if (!older_differences_free(candidate, depth)) continue;
            for (int index = 0; index < depth; index++) set_difference(candidate - marks[index]);
            marks[depth] = candidate;
            enter(depth);
            for (int index = 0; index < depth; index++) clear_difference(candidate - marks[index]);
        }
    }
}

static void usage_and_exit(const char *program)
{
    fprintf(stderr,
            "usage: %s N NUM/DEN strict|nonstrict [-p I/P] [-d DEPTH] [-c] [-g] [-v]\n"
            "  -p I/P   run part I (0-based) of P parts\n"
            "  -d DEPTH prefix depth that defines the parts (default 8, clamped to N)\n"
            "  -c       count every ruler instead of stopping at the first\n"
            "  -g       add the unused-gap-sum rule\n"
            "  -v       print nodes per depth\n",
            program);
    exit(2);
}

static void parse_arguments(int argc, char **argv)
{
    if (argc < 4) usage_and_exit(argv[0]);
    settings.mark_count = atoi(argv[1]);
    if (sscanf(argv[2], "%" SCNd64 "/%" SCNd64, &settings.ratio_numerator, &settings.ratio_denominator) != 2)
        usage_and_exit(argv[0]);
    if (strcmp(argv[3], "strict") == 0) settings.strict = 1;
    else if (strcmp(argv[3], "nonstrict") == 0) settings.strict = 0;
    else usage_and_exit(argv[0]);
    settings.part_index = 0;
    settings.part_total = 1;
    settings.prefix_depth = 8;
    for (int index = 4; index < argc; index++) {
        if (strcmp(argv[index], "-p") == 0 && index + 1 < argc) {
            if (sscanf(argv[++index], "%d/%d", &settings.part_index, &settings.part_total) != 2) usage_and_exit(argv[0]);
        } else if (strcmp(argv[index], "-d") == 0 && index + 1 < argc) {
            settings.prefix_depth = atoi(argv[++index]);
        } else if (strcmp(argv[index], "-c") == 0) {
            settings.count_all = 1;
        } else if (strcmp(argv[index], "-g") == 0) {
            settings.gap_sum_rule = 1;
        } else if (strcmp(argv[index], "-v") == 0) {
            settings.verbose = 1;
        } else {
            usage_and_exit(argv[0]);
        }
    }
    if (settings.mark_count < 1 || settings.mark_count > MAX_MARK_COUNT) usage_and_exit(argv[0]);
    if (settings.ratio_numerator < 1 || settings.ratio_denominator < 1) usage_and_exit(argv[0]);
    if (settings.ratio_numerator > INT64_MAX / ((int64_t)MAX_MARK_COUNT * MAX_MARK_COUNT)) usage_and_exit(argv[0]);
    if (settings.part_total < 1 || settings.part_index < 0 || settings.part_index >= settings.part_total)
        usage_and_exit(argv[0]);
    if (settings.prefix_depth < 1) usage_and_exit(argv[0]);
    if (settings.prefix_depth > settings.mark_count) settings.prefix_depth = settings.mark_count;
}

static void build_envelope(void)
{
    int count = settings.mark_count;
    for (int k = 1; k <= count; k++) {
        int64_t scaled = settings.ratio_numerator * (int64_t)k * k;
        envelope[k] = settings.strict ? floor_division(scaled - 1, settings.ratio_denominator)
                                      : floor_division(scaled, settings.ratio_denominator);
        if (envelope[k] > MAX_RULER_LENGTH) {
            fprintf(stderr, "envelope too large\n");
            exit(2);
        }
    }
    for (int k = 1; k <= count; k++) {
        int64_t cap = envelope[k];
        for (int j = k + 1; j <= count; j++) {
            int64_t through_j = envelope[j] - triangular(j - k);
            if (through_j < cap) cap = through_j;
        }
        position_cap[k] = (int)(cap < -1 ? -1 : cap);
    }
    difference_limit = position_cap[count] > 0 ? position_cap[count] : 0;
    used_words = calloc((size_t)(difference_limit >> 6) + 2, sizeof *used_words);
    if (!used_words) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    set_difference(0);
}

int main(int argc, char **argv)
{
    parse_arguments(argc, argv);
    build_envelope();
    struct timespec start_time, end_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    marks[0] = 0;
    explore(1);
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    double seconds = (double)(end_time.tv_sec - start_time.tv_sec) + 1e-9 * (double)(end_time.tv_nsec - start_time.tv_nsec);
    uint64_t total_nodes = 0;
    for (int depth = 1; depth <= settings.mark_count; depth++) total_nodes += nodes_by_depth[depth];
    if (settings.verbose) {
        printf("DEPTHS");
        for (int depth = 1; depth <= settings.mark_count; depth++) printf(" %" PRIu64, nodes_by_depth[depth]);
        printf("\n");
        printf("CAPS");
        for (int depth = 1; depth <= settings.mark_count; depth++) printf(" %d", position_cap[depth]);
        printf("\n");
    }
    printf("STATS prefix_depth=%d prefixes=%" PRIu64 " owned=%" PRIu64 " seconds=%.3f gap_sum_rule=%d complete=%d\n",
           settings.prefix_depth, prefix_ticket, prefixes_owned, seconds, settings.gap_sum_rule,
           settings.count_all || solution_count == 0);
    if (settings.count_all) printf("SOLUTIONS count=%" PRIu64 "\n", solution_count);
    printf("RESULT n=%d V=%" PRId64 "/%" PRId64 " mode=%s part=%d/%d verdict=%s nodes=%" PRIu64 "\n",
           settings.mark_count, settings.ratio_numerator, settings.ratio_denominator,
           settings.strict ? "strict" : "nonstrict", settings.part_index, settings.part_total,
           solution_count ? "FOUND" : "NONE", total_nodes);
    if (solution_count) {
        printf("RULER");
        for (int k = 0; k <= settings.mark_count; k++) printf(" %d", first_solution[k]);
        printf("\n");
    }
    free(used_words);
    return 0;
}
