#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_T 128
#define MAX_PRIMES 40
#define MAX_BASE 8
#define MAX_PATTERNS 4096

static int t;
static int bound;
static int base_primes[MAX_BASE];
static int base_exponent[MAX_BASE];
static int base_modulus[MAX_BASE];
static int base_count;
static int large_primes[MAX_PRIMES];
static int large_count;

static int pattern_count[MAX_BASE];
static unsigned char patterns[MAX_BASE][MAX_PATTERNS][MAX_T];
static int pattern_residue[MAX_BASE][MAX_PATTERNS];
static int chosen_pattern[MAX_BASE];

static long long bases_total;
static long long bases_surviving;
static long long solve_nodes;
static int found;
static int stop_at_first = 1;
static long long solutions_found;

static int hit_count_scratch[MAX_T];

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
        int top_positions = 0;
        for (int j = 0; j < t; j++)
            if (candidate[k][j] == cap) {
                top_position = j;
                top_positions++;
            }
        if (top_positions > 1) {
            fprintf(stderr, "unexpected: two top-level positions for p=%d\n", p);
            exit(2);
        }
        int dominated = 0;
        if (top_position >= 0) {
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

static int offset_cost(const int *cls, const int *size, int q, int offset) {
    int touched[MAX_T];
    int touched_count = 0;
    for (int j = offset; j < t; j += q) {
        int c = cls[j];
        if (hit_count_scratch[c] == 0) touched[touched_count++] = c;
        hit_count_scratch[c]++;
    }
    int cost = 0;
    for (int k = 0; k < touched_count; k++) {
        int c = touched[k];
        if (hit_count_scratch[c] < size[c]) cost++;
        hit_count_scratch[c] = 0;
    }
    return cost;
}

static int refine(const int *cls, int class_count, int q, int offset, int *new_cls) {
    int new_id_for_class[MAX_T];
    int hits_in_class[MAX_T];
    int size_of_class[MAX_T];
    for (int c = 0; c < class_count; c++) {
        new_id_for_class[c] = -1;
        hits_in_class[c] = 0;
        size_of_class[c] = 0;
    }
    for (int j = 0; j < t; j++) size_of_class[cls[j]]++;
    for (int j = offset; j < t; j += q) hits_in_class[cls[j]]++;
    int next_id = class_count;
    for (int c = 0; c < class_count; c++)
        if (hits_in_class[c] > 0 && hits_in_class[c] < size_of_class[c]) new_id_for_class[c] = next_id++;
    memcpy(new_cls, cls, sizeof(int) * (size_t)t);
    for (int j = offset; j < t; j += q)
        if (new_id_for_class[cls[j]] >= 0) new_cls[j] = new_id_for_class[cls[j]];
    return next_id;
}

static void report_solution(const int *offsets, int class_count) {
    printf("FOUND t=%d b=%d f=%d base:", t, bound, class_count);
    for (int i = 0; i < base_count; i++)
        printf(" %d^%d:%d", base_primes[i], base_exponent[i], pattern_residue[i][chosen_pattern[i]]);
    printf(" large:");
    for (int i = 0; i < large_count; i++) printf(" %d:%d", large_primes[i], offsets[i]);
    printf("\n");
    fflush(stdout);
}

static void solve(const int *cls, int class_count, const unsigned char *active_in, const int *offsets_in) {
    if (found && stop_at_first) return;
    solve_nodes++;
    unsigned char active[MAX_PRIMES];
    int offsets[MAX_PRIMES];
    memcpy(active, active_in, (size_t)large_count);
    memcpy(offsets, offsets_in, sizeof(int) * (size_t)large_count);
    int size[MAX_T];
    for (int c = 0; c < class_count; c++) size[c] = 0;
    for (int j = 0; j < t; j++) size[cls[j]]++;
    int slack = bound - class_count;
    int best_branch_prime = -1;
    int best_branch_options = 1 << 30;
    int largest_min_cost = 0;
    static int cost_table_storage[64][MAX_PRIMES][MAX_T];
    static int depth_counter = 0;
    int depth = depth_counter++;
    if (depth >= 64) {
        fprintf(stderr, "depth overflow\n");
        exit(3);
    }
    int (*cost_table)[MAX_T] = cost_table_storage[depth];
    int remaining = 0;
    for (int i = 0; i < large_count; i++) {
        if (!active[i]) continue;
        int q = large_primes[i];
        int min_cost = 1 << 30;
        int min_offset = -1;
        int viable = 0;
        for (int offset = 0; offset < q; offset++) {
            int cost = offset_cost(cls, size, q, offset);
            cost_table[i][offset] = cost;
            if (cost < min_cost) {
                min_cost = cost;
                min_offset = offset;
            }
            if (cost <= slack) viable++;
        }
        if (min_cost == 0) {
            active[i] = 0;
            offsets[i] = min_offset;
            continue;
        }
        remaining++;
        if (min_cost > largest_min_cost) largest_min_cost = min_cost;
        if (viable < best_branch_options) {
            best_branch_options = viable;
            best_branch_prime = i;
        }
    }
    if (remaining == 0) {
        solutions_found++;
        if (!found) report_solution(offsets, class_count);
        found = 1;
        depth_counter--;
        return;
    }
    if (largest_min_cost > slack || best_branch_options == 0) {
        depth_counter--;
        return;
    }
    int i = best_branch_prime;
    int q = large_primes[i];
    active[i] = 0;
    for (int target_cost = 1; target_cost <= slack; target_cost++) {
        for (int offset = 0; offset < q; offset++) {
            if (cost_table[i][offset] != target_cost) continue;
            int new_cls[MAX_T];
            int new_count = refine(cls, class_count, q, offset, new_cls);
            if (new_count != class_count + target_cost) {
                fprintf(stderr, "cost mismatch\n");
                exit(4);
            }
            offsets[i] = offset;
            solve(new_cls, new_count, active, offsets);
            if (found && stop_at_first) {
                depth_counter--;
                return;
            }
        }
    }
    depth_counter--;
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
        int id = ids[j];
        if (stamp_of_id[id] != stamp) {
            stamp_of_id[id] = stamp;
            class_of_id[id] = class_count++;
        }
        cls[j] = class_of_id[id];
    }
    if (class_count > bound) return;
    bases_surviving++;
    unsigned char active[MAX_PRIMES];
    int offsets[MAX_PRIMES];
    for (int i = 0; i < large_count; i++) {
        active[i] = 1;
        offsets[i] = -1;
    }
    solve(cls, class_count, active, offsets);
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

static void enumerate_bases(int index, const int *ids) {
    if (found && stop_at_first) return;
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
        if (found && stop_at_first) return;
    }
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s t b [all]\n", argv[0]);
        return 1;
    }
    t = atoi(argv[1]);
    bound = atoi(argv[2]);
    if (argc > 3 && strcmp(argv[3], "all") == 0) stop_at_first = 0;
    if (t < 2 || t > MAX_T - 1) return 1;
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
    long long id_space = 1;
    for (int i = 0; i < base_count; i++) {
        id_space *= base_exponent[i] + 1;
        build_patterns(i);
    }
    if (id_space > (1 << 16)) {
        fprintf(stderr, "id space too large\n");
        return 1;
    }
    fprintf(stderr, "t=%d b=%d base:", t, bound);
    for (int i = 0; i < base_count; i++)
        fprintf(stderr, " %d^%d(%d patterns)", base_primes[i], base_exponent[i], pattern_count[i]);
    fprintf(stderr, " large:%d primes\n", large_count);
    int ids[MAX_T];
    for (int j = 0; j < t; j++) ids[j] = 0;
    enumerate_bases(0, ids);
    if (!found) printf("NONE t=%d b=%d\n", t, bound);
    printf("STATS t=%d b=%d bases_total=%lld bases_surviving=%lld solve_nodes=%lld solutions=%lld\n", t, bound,
           bases_total, bases_surviving, solve_nodes, solutions_found);
    return 0;
}
