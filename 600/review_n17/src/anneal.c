#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <stdint.h>

#define MAXN 32

static int n, m, k_max;
static uint32_t adjacency[MAXN];
static uint64_t rng_state;

static uint64_t next_random(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static double uniform(void) { return (next_random() >> 11) * (1.0 / 9007199254740992.0); }

static int penalty(void) {
    int total = 0;
    for (int u = 0; u < n; u++) {
        uint32_t later = adjacency[u] & ~((2u << u) - 1);
        while (later) {
            int v = __builtin_ctz(later);
            later &= later - 1;
            int t = __builtin_popcount(adjacency[u] & adjacency[v]);
            if (t == 0) total += 2;
            else if (t > k_max) total += t - k_max;
        }
    }
    return total;
}

static void toggle(int u, int v) {
    adjacency[u] ^= 1u << v;
    adjacency[v] ^= 1u << u;
}

static void random_graph(void) {
    memset(adjacency, 0, sizeof adjacency);
    int placed = 0;
    while (placed < m) {
        int u = next_random() % n, v = next_random() % n;
        if (u == v || ((adjacency[u] >> v) & 1)) continue;
        toggle(u, v);
        placed++;
    }
}

static void pick_pair(int want_edge, int *u_out, int *v_out) {
    for (;;) {
        int u = next_random() % n, v = next_random() % n;
        if (u == v) continue;
        if ((int)((adjacency[u] >> v) & 1) == want_edge) { *u_out = u; *v_out = v; return; }
    }
}

int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "usage: anneal n m k seconds seed [out]\n"); return 2; }
    n = atoi(argv[1]); m = atoi(argv[2]); k_max = atoi(argv[3]);
    double seconds = atof(argv[4]);
    rng_state = 0x9E3779B97F4A7C15ull ^ (uint64_t)atoll(argv[5]) * 0x2545F4914F6CDD1Dull;
    const char *out = argc > 6 ? argv[6] : NULL;
    if (n > MAXN || m > n * (n - 1) / 2) return 2;
    time_t start = time(NULL);
    long restarts = 0, moves = 0;
    int best_overall = 1 << 30;
    while (difftime(time(NULL), start) < seconds) {
        random_graph();
        restarts++;
        int current = penalty();
        double temperature = 2.0;
        int best = current;
        long stale = 0;
        while (stale < 2000000 && current > 0) {
            int a, b, c, d;
            pick_pair(1, &a, &b);
            pick_pair(0, &c, &d);
            toggle(a, b);
            toggle(c, d);
            int proposal = penalty();
            moves++;
            int delta = proposal - current;
            if (delta <= 0 || uniform() < exp(-delta / temperature)) {
                current = proposal;
                if (current < best) { best = current; stale = 0; } else stale++;
            } else {
                toggle(a, b);
                toggle(c, d);
                stale++;
            }
            temperature *= 0.999995;
            if (temperature < 0.05) temperature = 0.6;
        }
        if (best < best_overall) best_overall = best;
        if (current == 0) {
            if (penalty() != 0) { fprintf(stderr, "internal error\n"); return 3; }
            printf("FOUND n=%d m=%d k=%d after %ld restarts %ld moves %.0fs\n", n, m, k_max, restarts, moves, difftime(time(NULL), start));
            if (out) {
                FILE *file = fopen(out, "w");
                fprintf(file, "%d %d\n", n, m);
                for (int u = 0; u < n; u++)
                    for (int v = u + 1; v < n; v++)
                        if ((adjacency[u] >> v) & 1) fprintf(file, "%d %d\n", u, v);
                fclose(file);
            }
            return 0;
        }
    }
    printf("NOT FOUND n=%d m=%d k=%d restarts=%ld moves=%ld best_penalty=%d seconds=%.0f\n", n, m, k_max, restarts, moves, best_overall, seconds);
    return 1;
}
