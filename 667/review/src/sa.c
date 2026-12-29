#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>

typedef uint64_t u64;
static int n, P, Q, M;
static u64 adj[64];
static u64 rng = 88172645463325252ULL;

static u64 xr(void) {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return rng;
}

static long count_cliques(u64 cand, int k, long cap) {
    if (k == 0) return 1;
    if (__builtin_popcountll(cand) < k) return 0;
    long c = 0;
    while (cand && c < cap) {
        int v = __builtin_ctzll(cand);
        cand &= cand - 1;
        c += count_cliques(cand & adj[v], k - 1, cap - c);
    }
    return c;
}

static long defsum;
static int fu, fv;

static void def_rec(int start, int depth, u64 chosen, int edges) {
    if (depth == P - 2) {
        int base = edges + __builtin_popcountll(adj[fu] & chosen) + __builtin_popcountll(adj[fv] & chosen);
        int with = base + 1;
        int a = Q - base > 0 ? Q - base : 0;
        int b = Q - with > 0 ? Q - with : 0;
        defsum += a - b;
        return;
    }
    for (int v = start; v < n; v++) {
        if (v == fu || v == fv) continue;
        def_rec(v + 1, depth + 1, chosen | (1ULL << v), edges + __builtin_popcountll(adj[v] & chosen));
    }
}

static long edge_value(int u, int v, long *cl) {
    fu = u;
    fv = v;
    defsum = 0;
    def_rec(0, 0, 0, 0);
    *cl = count_cliques(adj[u] & adj[v] & ~(1ULL << u) & ~(1ULL << v), M - 1, 1000);
    return defsum;
}

static long total_cost(void) {
    long cl = count_cliques(n == 64 ? ~0ULL : (1ULL << n) - 1, M + 1, 1000000);
    long def = 0;
    int idx[8];
    (void)idx;
    u64 all = 0;
    (void)all;
    long d = 0;
    int c[8];
    for (int i = 0; i < P; i++) c[i] = i;
    while (1) {
        u64 S = 0;
        for (int i = 0; i < P; i++) S |= 1ULL << c[i];
        int e = 0;
        for (int i = 0; i < P; i++) e += __builtin_popcountll(adj[c[i]] & S);
        e /= 2;
        if (e < Q) d += Q - e;
        int i = P - 1;
        while (i >= 0 && c[i] == n - P + i) i--;
        if (i < 0) break;
        c[i]++;
        for (int j = i + 1; j < P; j++) c[j] = c[j - 1] + 1;
    }
    def = d;
    return cl + def;
}

int main(int argc, char **argv) {
    P = atoi(argv[1]);
    Q = atoi(argv[2]);
    M = atoi(argv[3]);
    n = atoi(argv[4]);
    double secs = atof(argv[5]);
    rng ^= (u64)atoll(argv[6]) * 0x9E3779B97F4A7C15ULL;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (xr() % 2) {
                adj[i] |= 1ULL << j;
                adj[j] |= 1ULL << i;
            }
    long cost = total_cost();
    long best = cost;
    double T = 2.0;
    clock_t t0 = clock();
    long it = 0;
    while (1) {
        if ((it & 63) == 0) {
            double el = (double)(clock() - t0) / CLOCKS_PER_SEC;
            if (el > secs || best == 0) break;
            T = 2.0 * (1.0 - el / secs) + 0.05;
        }
        it++;
        int u = xr() % n, v = xr() % n;
        if (u == v) continue;
        long cl;
        long dgain = edge_value(u, v, &cl);
        int present = adj[u] >> v & 1;
        long delta = present ? (dgain - cl) : (cl - dgain);
        if (delta <= 0 || exp(-(double)delta / T) > (double)(xr() % 1000000) / 1e6) {
            adj[u] ^= 1ULL << v;
            adj[v] ^= 1ULL << u;
            cost += delta;
            if (cost < best) best = cost;
            if (cost == 0) break;
        }
    }
    long check = total_cost();
    printf("sa p=%d q=%d m=%d n=%d iters=%ld best_cost=%ld final_cost=%ld recomputed=%ld%s\n", P, Q, M, n, it, best, cost, check, best == 0 ? " FOUND" : "");
    if (check == 0 && argc > 7) {
        FILE *f = fopen(argv[7], "a");
        char buf[2048];
        int pos = 0, cur = 0, k = 0;
        buf[pos++] = (char)(n + 63);
        for (int j = 1; j < n; j++)
            for (int i = 0; i < j; i++) {
                cur = (cur << 1) | (int)(adj[i] >> j & 1);
                if (++k == 6) {
                    buf[pos++] = (char)(cur + 63);
                    cur = 0;
                    k = 0;
                }
            }
        if (k) buf[pos++] = (char)((cur << (6 - k)) + 63);
        buf[pos] = 0;
        fprintf(f, "%s\n", buf);
        fclose(f);
    }
    return 0;
}
