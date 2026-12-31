#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_T 128
#define MAX_PRIMES 40
#define MAX_BASE 8
#define MAX_PATTERNS 4096
#define MAX_OPTIONS 1024

static int t;
static int bound;
static int use_dominance = 1;
static int use_square_options = 0;
static int use_lookahead = 1;
static int base_primes[MAX_BASE];
static int base_exponent[MAX_BASE];
static int base_modulus[MAX_BASE];
static int base_count;
static int large_primes[MAX_PRIMES];
static int large_count;
static int option_count[MAX_PRIMES];
static short option_offset[MAX_PRIMES][MAX_OPTIONS];
static short option_square[MAX_PRIMES][MAX_OPTIONS];

static int pattern_count[MAX_BASE];
static unsigned char patterns[MAX_BASE][MAX_PATTERNS][MAX_T];
static int pattern_residue[MAX_BASE][MAX_PATTERNS];
static int chosen_pattern[MAX_BASE];

static long long bases_total;
static long long solve_nodes;
static int found;

static int is_prime(int value) {
    if (value < 2) return 0;
    for (int d = 2; d * d <= value; d++)
        if (value % d == 0) return 0;
    return 1;
}

static int truncated_valuation(int p, int exponent_cap, long long value) {
    int level = 0;
    while (level < exponent_cap && value % p == 0) {
        value /= p;
        level++;
    }
    return level;
}

static void build_patterns(int index) {
    int p = base_primes[index];
    int cap = base_exponent[index];
    int modulus = base_modulus[index];
    static unsigned char candidate[MAX_PATTERNS][MAX_T];
    static int candidate_residue[MAX_PATTERNS];
    int candidate_count = 0;
    for (int residue = 0; residue < modulus; residue++) {
        unsigned char row[MAX_T];
        for (int j = 0; j < t; j++) row[j] = (unsigned char)truncated_valuation(p, cap, (long long)residue + j);
        int duplicate = 0;
        for (int k = 0; k < candidate_count && !duplicate; k++)
            if (memcmp(candidate[k], row, (size_t)t) == 0) duplicate = 1;
        if (duplicate) continue;
        memcpy(candidate[candidate_count], row, (size_t)t);
        candidate_residue[candidate_count] = residue;
        candidate_count++;
    }
    int kept = 0;
    for (int k = 0; k < candidate_count; k++) {
        int top_position = -1;
        for (int j = 0; j < t; j++)
            if (candidate[k][j] == cap) top_position = j;
        int dominated = 0;
        if (use_dominance && top_position >= 0) {
            unsigned char lowered[MAX_T];
            memcpy(lowered, candidate[k], (size_t)t);
            lowered[top_position] = (unsigned char)(cap - 1);
            for (int other = 0; other < candidate_count && !dominated; other++)
                if (memcmp(candidate[other], lowered, (size_t)t) == 0) dominated = 1;
        }
        if (dominated) continue;
        memcpy(patterns[index][kept], candidate[k], (size_t)t);
        pattern_residue[index][kept] = candidate_residue[k];
        kept++;
    }
    pattern_count[index] = kept;
}

static void build_large_options(void) {
    for (int i = 0; i < large_count; i++) {
        int q = large_primes[i];
        int count = 0;
        for (int offset = 0; offset < q; offset++) {
            option_offset[i][count] = (short)offset;
            option_square[i][count] = -1;
            count++;
            if (!use_square_options) continue;
            for (int j = offset; j < t; j += q) {
                option_offset[i][count] = (short)offset;
                option_square[i][count] = (short)j;
                count++;
            }
        }
        option_count[i] = count;
    }
}

static int level_at(int j, int offset, int square_position, int q) {
    if (j == square_position) return 2;
    return ((j - offset) % q == 0 && j >= offset) ? 1 : 0;
}

static int split_classes(const int *cls, int class_count, int q, int offset, int square_position, int *new_cls) {
    int group_id[MAX_T][3];
    for (int c = 0; c < class_count; c++) group_id[c][0] = group_id[c][1] = group_id[c][2] = -1;
    int next_id = class_count;
    int used_original[MAX_T];
    for (int c = 0; c < class_count; c++) used_original[c] = 0;
    for (int j = 0; j < t; j++) {
        int c = cls[j];
        int level = level_at(j, offset, square_position, q);
        if (group_id[c][level] < 0) {
            if (!used_original[c]) {
                group_id[c][level] = c;
                used_original[c] = 1;
            } else {
                group_id[c][level] = next_id++;
            }
        }
        if (new_cls) new_cls[j] = group_id[c][level];
    }
    return next_id;
}

static int option_cost(const int *cls, const int *size, int q, int offset, int square_position) {
    static int level_one_hits[MAX_T];
    static int level_two_hits[MAX_T];
    int touched[MAX_T];
    int touched_count = 0;
    for (int j = offset; j < t; j += q) {
        int c = cls[j];
        if (level_one_hits[c] == 0 && level_two_hits[c] == 0) touched[touched_count++] = c;
        if (j == square_position)
            level_two_hits[c]++;
        else
            level_one_hits[c]++;
    }
    int cost = 0;
    for (int k = 0; k < touched_count; k++) {
        int c = touched[k];
        int groups = (size[c] - level_one_hits[c] - level_two_hits[c] > 0) + (level_one_hits[c] > 0) + (level_two_hits[c] > 0);
        cost += groups - 1;
        level_one_hits[c] = 0;
        level_two_hits[c] = 0;
    }
    return cost;
}

static void report_solution(const int *chosen_options, int class_count) {
    printf("FOUND t=%d b=%d f=%d base:", t, bound, class_count);
    for (int i = 0; i < base_count; i++)
        printf(" %d^%d:%d", base_primes[i], base_exponent[i], pattern_residue[i][chosen_pattern[i]]);
    printf(" large:");
    for (int i = 0; i < large_count; i++) {
        int k = chosen_options[i];
        printf(" %d:%d", large_primes[i], option_offset[i][k]);
        if (option_square[i][k] >= 0) printf("sq%d", option_square[i][k]);
    }
    printf("\n");
    fflush(stdout);
}

static void solve(const int *cls, int class_count, const unsigned char *active_in, const int *chosen_in) {
    if (found) return;
    solve_nodes++;
    unsigned char active[MAX_PRIMES];
    int chosen[MAX_PRIMES];
    memcpy(active, active_in, (size_t)large_count);
    memcpy(chosen, chosen_in, sizeof(int) * (size_t)large_count);
    int slack = bound - class_count;
    int size[MAX_T];
    for (int c = 0; c < class_count; c++) size[c] = 0;
    for (int j = 0; j < t; j++) size[cls[j]]++;
    int branch_prime = -1;
    int branch_viable = 1 << 30;
    int largest_min_cost = 0;
    int remaining = 0;
    for (int i = 0; i < large_count; i++) {
        if (!active[i]) continue;
        int q = large_primes[i];
        int min_cost = 1 << 30;
        int min_option = -1;
        int viable = 0;
        for (int k = 0; k < option_count[i]; k++) {
            int cost = option_cost(cls, size, q, option_offset[i][k], option_square[i][k]);
            if (cost < min_cost) {
                min_cost = cost;
                min_option = k;
            }
            if (cost <= slack) viable++;
        }
        if (min_cost == 0) {
            active[i] = 0;
            chosen[i] = min_option;
            continue;
        }
        remaining++;
        if (min_cost > largest_min_cost) largest_min_cost = min_cost;
        if (viable < branch_viable) {
            branch_viable = viable;
            branch_prime = i;
        }
    }
    if (remaining == 0) {
        report_solution(chosen, class_count);
        found = 1;
        return;
    }
    if (use_lookahead && largest_min_cost > slack) return;
    if (branch_viable == 0) return;
    int i = branch_prime;
    int q = large_primes[i];
    active[i] = 0;
    for (int k = 0; k < option_count[i]; k++) {
        int new_cls[MAX_T];
        int expected = class_count + option_cost(cls, size, q, option_offset[i][k], option_square[i][k]);
        if (expected > bound) continue;
        int new_count = split_classes(cls, class_count, q, option_offset[i][k], option_square[i][k], new_cls);
        if (new_count != expected) {
            fprintf(stderr, "cost mismatch\n");
            exit(4);
        }
        if (new_count == class_count) continue;
        chosen[i] = k;
        solve(new_cls, new_count, active, chosen);
        if (found) return;
    }
}

static int count_distinct(const int *ids) {
    static int stamp_of_id[1 << 16];
    static int stamp = 0;
    stamp++;
    int distinct = 0;
    for (int j = 0; j < t; j++)
        if (stamp_of_id[ids[j]] != stamp) {
            stamp_of_id[ids[j]] = stamp;
            distinct++;
        }
    return distinct;
}

static void finish_base(const int *ids) {
    bases_total++;
    static int class_of_id[1 << 16];
    static int stamp_of_id[1 << 16];
    static int stamp = 0;
    stamp++;
    int cls[MAX_T];
    int class_count = 0;
    for (int j = 0; j < t; j++) {
        if (stamp_of_id[ids[j]] != stamp) {
            stamp_of_id[ids[j]] = stamp;
            class_of_id[ids[j]] = class_count++;
        }
        cls[j] = class_of_id[ids[j]];
    }
    if (class_count > bound) return;
    unsigned char active[MAX_PRIMES];
    int chosen[MAX_PRIMES];
    for (int i = 0; i < large_count; i++) {
        active[i] = 1;
        chosen[i] = -1;
    }
    solve(cls, class_count, active, chosen);
}

static void enumerate_bases(int index, const int *ids) {
    if (found) return;
    if (index == base_count) {
        finish_base(ids);
        return;
    }
    int radix = base_exponent[index] + 1;
    for (int k = 0; k < pattern_count[index]; k++) {
        int next_ids[MAX_T];
        for (int j = 0; j < t; j++) next_ids[j] = ids[j] * radix + patterns[index][k][j];
        if (count_distinct(next_ids) > bound) continue;
        chosen_pattern[index] = k;
        enumerate_bases(index + 1, next_ids);
        if (found) return;
    }
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s t b [nodom] [squares] [nolook]\n", argv[0]);
        return 1;
    }
    t = atoi(argv[1]);
    bound = atoi(argv[2]);
    for (int k = 3; k < argc; k++) {
        if (strcmp(argv[k], "nodom") == 0) use_dominance = 0;
        if (strcmp(argv[k], "squares") == 0) use_square_options = 1;
        if (strcmp(argv[k], "nolook") == 0) use_lookahead = 0;
    }
    for (int p = 2; p < t; p++) {
        if (!is_prime(p)) continue;
        if (p * (p - 1) < t) {
            int exponent = 1;
            int power = p;
            while (power < t) {
                power *= p;
                exponent++;
            }
            base_primes[base_count] = p;
            base_exponent[base_count] = exponent;
            base_modulus[base_count] = power;
            base_count++;
        } else {
            large_primes[large_count++] = p;
        }
    }
    for (int i = 0; i < base_count; i++) build_patterns(i);
    build_large_options();
    fprintf(stderr, "t=%d b=%d dominance=%d squares=%d lookahead=%d base:", t, bound, use_dominance, use_square_options,
            use_lookahead);
    for (int i = 0; i < base_count; i++) fprintf(stderr, " %d(%d)", base_primes[i], pattern_count[i]);
    fprintf(stderr, "\n");
    int ids[MAX_T];
    for (int j = 0; j < t; j++) ids[j] = 0;
    enumerate_bases(0, ids);
    if (!found) printf("NONE t=%d b=%d\n", t, bound);
    printf("STATS t=%d b=%d dominance=%d squares=%d lookahead=%d bases=%lld nodes=%lld\n", t, bound, use_dominance,
           use_square_options, use_lookahead, bases_total, solve_nodes);
    return 0;
}
