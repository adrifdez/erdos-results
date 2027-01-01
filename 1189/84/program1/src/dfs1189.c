#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_PERIOD 5040
#define WORDS ((MAX_PERIOD + 63) / 64)
#define MAX_MODULI 40
#define MAX_MODULUS 128
#define MAX_PRIMES 6
#define MAX_LEVEL 8
#define MAX_NODES 1024

typedef struct {
    uint64_t w[WORDS];
} Bits;

static int period, count, words, moduli[MAX_MODULI], residue[MAX_MODULI];
static Bits *class_bits[MAX_MODULI];
static short mod_table[MAX_PERIOD][MAX_MODULI];
static int counts[MAX_MODULI][MAX_MODULUS];
static int prime_count, primes[MAX_PRIMES], top_level[MAX_PRIMES];
static int valuation[MAX_MODULI][MAX_PRIMES];
static int opened[MAX_PRIMES][MAX_LEVEL][MAX_NODES];
static int prime_power[MAX_PRIMES][MAX_LEVEL + 1];
static uint64_t nodes, node_limit;
static int aborted, use_symmetry = 1, use_need = 1;

static long gcd(long a, long b) {
    while (b) {
        long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static void apply(const Bits *add, int from, int delta) {
    for (int j = 0; j < words; j++) {
        uint64_t bits = add->w[j];
        while (bits) {
            int t = j * 64 + __builtin_ctzll(bits);
            bits &= bits - 1;
            for (int i = from; i < count; i++) counts[i][mod_table[t][i]] += delta;
        }
    }
}

static int best_count(int i) {
    int best = 0;
    for (int r = 0; r < moduli[i]; r++)
        if (counts[i][r] > best) best = counts[i][r];
    return best;
}

static void undo_open(int changed[][2], int changed_count) {
    for (int c = 0; c < changed_count; c++) opened[changed[c][0]][changed[c][1] >> 16][changed[c][1] & 0xffff]--;
}

static int canonical_open(int i, int a, int changed[][2], int *changed_count) {
    *changed_count = 0;
    for (int k = 0; k < prime_count; k++) {
        int p = primes[k];
        for (int l = 0; l < valuation[i][k]; l++) {
            int prefix = a % prime_power[k][l];
            int digit = (a / prime_power[k][l]) % p;
            int *slot = &opened[k][l][prefix];
            if (digit > *slot) {
                undo_open(changed, *changed_count);
                *changed_count = 0;
                return 0;
            }
            if (digit == *slot) {
                (*slot)++;
                changed[*changed_count][0] = k;
                changed[*changed_count][1] = (l << 16) | prefix;
                (*changed_count)++;
            }
        }
    }
    return 1;
}

static int search(int i, const Bits *uncovered_bits, int uncovered) {
    if (uncovered == 0) {
        for (int j = i; j < count; j++) residue[j] = 0;
        return 1;
    }
    if (i == count) return 0;
    nodes++;
    if (node_limit && nodes > node_limit) {
        aborted = 1;
        return 0;
    }
    int rest_best = 0;
    for (int j = i + 1; j < count; j++) rest_best += best_count(j);
    int need = use_need ? uncovered - rest_best : 1;
    if (need > best_count(i)) return 0;
    if (need < 1) need = 1;
    int m = moduli[i];
    int order[MAX_MODULUS], gain[MAX_MODULUS], n = 0;
    for (int a = 0; a < m; a++) {
        if (counts[i][a] < need) continue;
        order[n] = a;
        gain[n] = counts[i][a];
        n++;
    }
    for (int x = 1; x < n; x++)
        for (int y = x; y > 0 && gain[y] > gain[y - 1]; y--) {
            int t = gain[y];
            gain[y] = gain[y - 1];
            gain[y - 1] = t;
            t = order[y];
            order[y] = order[y - 1];
            order[y - 1] = t;
        }
    for (int x = 0; x < n; x++) {
        int a = order[x];
        int changed[MAX_PRIMES * MAX_LEVEL][2], changed_count = 0;
        if (use_symmetry && !canonical_open(i, a, changed, &changed_count)) continue;
        Bits next, add;
        for (int j = 0; j < words; j++) {
            add.w[j] = class_bits[i][a].w[j] & uncovered_bits->w[j];
            next.w[j] = uncovered_bits->w[j] & ~add.w[j];
        }
        residue[i] = a;
        apply(&add, i + 1, -1);
        int found = search(i + 1, &next, uncovered - gain[x]);
        apply(&add, i + 1, 1);
        undo_open(changed, changed_count);
        if (found) return 1;
        if (aborted) return 0;
    }
    return 0;
}

static int verify(void) {
    for (int t = 0; t < period; t++) {
        int hit = 0;
        for (int i = 0; i < count && !hit; i++) hit = (t % moduli[i]) == residue[i];
        if (!hit) return 0;
    }
    return 1;
}

int main(int argc, char **argv) {
    int arg = 1;
    while (arg < argc && argv[arg][0] == '-') {
        if (!strcmp(argv[arg], "-n")) node_limit = strtoull(argv[++arg], 0, 10);
        else if (!strcmp(argv[arg], "-nosym")) use_symmetry = 0;
        else if (!strcmp(argv[arg], "-noneed")) use_need = 0;
        else return 2;
        arg++;
    }
    period = 1;
    for (; arg < argc; arg++) {
        int m = atoi(argv[arg]);
        if (m < 2 || m > MAX_MODULUS || count == MAX_MODULI) return 2;
        for (int i = 0; i < count; i++)
            if (moduli[i] == m) return 2;
        moduli[count++] = m;
        period = (int)(period / gcd(period, m) * m);
        if (period > MAX_PERIOD) return 2;
    }
    if (count == 0) return 2;
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            if (moduli[j] < moduli[i]) {
                int t = moduli[i];
                moduli[i] = moduli[j];
                moduli[j] = t;
            }
    words = (period + 63) / 64;
    int rest = period;
    for (int p = 2; rest > 1; p++) {
        if (rest % p) continue;
        int e = 0;
        while (rest % p == 0) {
            rest /= p;
            e++;
        }
        if (prime_count == MAX_PRIMES || e > MAX_LEVEL) return 2;
        primes[prime_count] = p;
        top_level[prime_count] = e;
        prime_power[prime_count][0] = 1;
        for (int l = 1; l <= e; l++) prime_power[prime_count][l] = prime_power[prime_count][l - 1] * p;
        if (prime_power[prime_count][e - 1] > MAX_NODES) return 2;
        prime_count++;
    }
    for (int i = 0; i < count; i++)
        for (int k = 0; k < prime_count; k++) {
            int v = 0, m = moduli[i];
            while (m % primes[k] == 0) {
                m /= primes[k];
                v++;
            }
            valuation[i][k] = v;
        }
    for (int t = 0; t < period; t++)
        for (int i = 0; i < count; i++) mod_table[t][i] = (short)(t % moduli[i]);
    for (int i = 0; i < count; i++) {
        int m = moduli[i];
        class_bits[i] = calloc(m, sizeof(Bits));
        for (int t = 0; t < period; t++) class_bits[i][t % m].w[t / 64] |= 1ULL << (t % 64);
        for (int r = 0; r < m; r++) counts[i][r] = period / m;
    }
    Bits all;
    memset(&all, 0, sizeof all);
    for (int t = 0; t < period; t++) all.w[t / 64] |= 1ULL << (t % 64);
    clock_t start = clock();
    int found = search(0, &all, period);
    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    printf("moduli");
    for (int i = 0; i < count; i++) printf(" %d", moduli[i]);
    printf("\nperiod %d\nnodes %llu\nseconds %.2f\n", period, (unsigned long long)nodes, seconds);
    if (aborted) {
        printf("verdict ABORTED\n");
        return 3;
    }
    if (found) {
        if (!verify()) {
            printf("verdict ERROR\n");
            return 4;
        }
        printf("residues");
        for (int i = 0; i < count; i++) printf(" %d:%d", moduli[i], residue[i]);
        printf("\nverdict COVERS\n");
        return 0;
    }
    printf("verdict NO_COVER\n");
    return 1;
}
