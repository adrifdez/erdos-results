#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAXN 32

static int n, target_edges, kmax;
static uint32_t adj[MAXN];
static int pair_u[MAXN * MAXN], pair_v[MAXN * MAXN], pair_count;

static uint64_t rng_state;

static uint64_t next_random(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static double uniform(void) { return (next_random() >> 11) * (1.0 / 9007199254740992.0); }

static int has_edge(int u, int v) { return adj[u] >> v & 1; }

static void toggle(int u, int v) {
    adj[u] ^= 1u << v;
    adj[v] ^= 1u << u;
}

static int penalty(void) {
    int total = 0;
    for (int p = 0; p < pair_count; p++) {
        int u = pair_u[p], v = pair_v[p];
        if (!has_edge(u, v)) continue;
        int t = __builtin_popcount(adj[u] & adj[v]);
        if (t == 0) total += 2;
        else if (t > kmax) total += 2 * (t - kmax);
    }
    return total;
}

static int edge_count(void) {
    int total = 0;
    for (int u = 0; u < n; u++) total += __builtin_popcount(adj[u]);
    return total / 2;
}

static void random_graph(void) {
    memset(adj, 0, sizeof adj);
    int placed = 0;
    while (placed < target_edges) {
        int p = next_random() % pair_count;
        if (!has_edge(pair_u[p], pair_v[p])) {
            toggle(pair_u[p], pair_v[p]);
            placed++;
        }
    }
}

static void print_graph(FILE *out) {
    fprintf(out, "%d %d\n", n, edge_count());
    for (int p = 0; p < pair_count; p++)
        if (has_edge(pair_u[p], pair_v[p])) fprintf(out, "%d %d\n", pair_u[p], pair_v[p]);
    fflush(out);
}

int main(int argc, char **argv) {
    if (argc < 7) {
        fprintf(stderr, "usage: anneal n m k seed seconds restart_steps\n");
        return 1;
    }
    n = atoi(argv[1]);
    target_edges = atoi(argv[2]);
    kmax = atoi(argv[3]);
    rng_state = strtoull(argv[4], NULL, 10) * 0x9E3779B97F4A7C15ull + 1;
    double seconds = atof(argv[5]);
    long restart_steps = atol(argv[6]);
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++) { pair_u[pair_count] = u; pair_v[pair_count] = v; pair_count++; }
    time_t start = time(NULL);
    long restarts = 0, best_overall = 1 << 30;
    long long total_steps = 0;
    while (difftime(time(NULL), start) < seconds) {
        random_graph();
        restarts++;
        int current = penalty();
        int best = current;
        double temperature = 2.0;
        for (long step = 0; step < restart_steps; step++) {
            int a, b;
            do { a = next_random() % pair_count; } while (!has_edge(pair_u[a], pair_v[a]));
            do { b = next_random() % pair_count; } while (has_edge(pair_u[b], pair_v[b]));
            toggle(pair_u[a], pair_v[a]);
            toggle(pair_u[b], pair_v[b]);
            int candidate = penalty();
            int delta = candidate - current;
            if (delta <= 0 || uniform() < exp(-delta / temperature)) {
                current = candidate;
            } else {
                toggle(pair_u[a], pair_v[a]);
                toggle(pair_u[b], pair_v[b]);
            }
            if (current < best) best = current;
            if (current == 0) {
                printf("FOUND after restart %ld step %ld\n", restarts, step);
                print_graph(stdout);
                return 0;
            }
            temperature = 2.0 * (1.0 - (double)step / restart_steps) + 0.05;
        }
        total_steps += restart_steps;
        if (best < best_overall) best_overall = best;
    }
    printf("NOTFOUND n=%d m=%d k=%d restarts=%ld steps=%lld best_penalty=%ld\n", n, target_edges, kmax, restarts, total_steps, best_overall);
    return 0;
}
