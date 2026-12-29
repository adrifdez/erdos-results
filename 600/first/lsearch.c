#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#define MAXN 32

static int n, max_book, target;
static uint32_t adjacent[MAXN];
static uint64_t rng_state;

static uint64_t next_random(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static double uniform(void) { return (next_random() >> 11) * (1.0 / 9007199254740992.0); }

static int edge_penalty(int u, int v) {
    if (!(adjacent[u] >> v & 1)) return 0;
    int book = __builtin_popcount(adjacent[u] & adjacent[v]);
    if (book == 0) return 1;
    return book > max_book ? book - max_book : 0;
}

static int penalty_near(int u, int v) {
    int total = 0;
    uint32_t touched = adjacent[u] | adjacent[v] | (1u << u) | (1u << v);
    for (int a = 0; a < n; a++) {
        if (!(touched >> a & 1)) continue;
        uint32_t others = adjacent[a];
        while (others) {
            int b = __builtin_ctz(others);
            others &= others - 1;
            if (b <= a && (touched >> b & 1)) continue;
            total += edge_penalty(a, b);
        }
    }
    return total;
}

static int total_penalty(void) {
    int total = 0;
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++) total += edge_penalty(a, b);
    return total;
}

static int edge_total(void) {
    int total = 0;
    for (int a = 0; a < n; a++) total += __builtin_popcount(adjacent[a]);
    return total / 2;
}

static void toggle(int u, int v) {
    adjacent[u] ^= 1u << v;
    adjacent[v] ^= 1u << u;
}

int main(int argc, char **argv) {
    if (argc < 6) {
        fprintf(stderr, "usage: lsearch <n> <k> <target edges> <steps> <seed>\n");
        return 2;
    }
    n = atoi(argv[1]);
    max_book = atoi(argv[2]);
    target = atoi(argv[3]);
    long steps = atol(argv[4]);
    rng_state = 0x9E3779B97F4A7C15ull ^ (uint64_t)atoll(argv[5]) * 0x2545F4914F6CDD1Dull;
    if (!rng_state) rng_state = 1;
    int edges = 0, penalty = 0, best = -1;
    const double weight = 3.0;
    for (long step = 0; step < steps; step++) {
        double temperature = 0.25 + 1.5 * fabs(sin(step / 2.0e6));
        int u = next_random() % n, v = next_random() % n;
        if (u == v) continue;
        int before = penalty_near(u, v);
        toggle(u, v);
        int after = penalty_near(u, v);
        int new_edges = edges + ((adjacent[u] >> v & 1) ? 1 : -1);
        int new_penalty = penalty + after - before;
        double delta = (new_edges - weight * new_penalty) - (edges - weight * penalty);
        if (delta >= 0 || uniform() < exp(delta / temperature)) {
            edges = new_edges;
            penalty = new_penalty;
            if (penalty == 0 && edges > best) {
                if (total_penalty() != 0 || edge_total() != edges) {
                    fprintf(stderr, "internal inconsistency\n");
                    return 1;
                }
                best = edges;
                fprintf(stderr, "step %ld: valid graph with %d edges\n", step, edges);
                if (edges >= target) {
                    printf("n %d\n", n);
                    for (int a = 0; a < n; a++)
                        for (int b = a + 1; b < n; b++)
                            if (adjacent[a] >> b & 1) printf("%d %d\n", a, b);
                    return 0;
                }
            }
        } else {
            toggle(u, v);
        }
    }
    return 1;
}
