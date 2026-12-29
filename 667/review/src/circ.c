#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

typedef uint64_t u64;
static int n, P, Q, M;
static u64 adj[64];

static int has_clique(u64 cand, int k) {
    if (k == 0) return 1;
    if (__builtin_popcountll(cand) < k) return 0;
    while (cand) {
        if (__builtin_popcountll(cand) < k) return 0;
        int v = __builtin_ctzll(cand);
        cand &= cand - 1;
        if (has_clique(cand & adj[v], k - 1)) return 1;
    }
    return 0;
}

static int found_sparse;

static void sparse_rec(int start, int depth, u64 chosen, int edges) {
    if (found_sparse) return;
    if (edges >= Q) return;
    if (depth == P) {
        found_sparse = 1;
        return;
    }
    for (int v = start; v <= n - (P - depth); v++) {
        sparse_rec(v + 1, depth + 1, chosen | (1ULL << v), edges + __builtin_popcountll(adj[v] & chosen));
        if (found_sparse) return;
    }
}

static int is_dense_vt(void) {
    found_sparse = 0;
    u64 chosen = 1ULL;
    for (int v = 1; v <= n - (P - 1) && !found_sparse; v++)
        sparse_rec(v + 1, 2, chosen | (1ULL << v), (int)(adj[0] >> v & 1));
    return !found_sparse;
}

int main(int argc, char **argv) {
    P = atoi(argv[1]);
    Q = atoi(argv[2]);
    M = atoi(argv[3]);
    n = atoi(argv[4]);
    int h = n / 2;
    long long hits = 0, tested = 0;
    for (u64 S = 0; S < (1ULL << h); S++) {
        memset(adj, 0, sizeof adj);
        for (int d = 1; d <= h; d++) {
            if (!(S >> (d - 1) & 1)) continue;
            for (int i = 0; i < n; i++) {
                int j = (i + d) % n;
                adj[i] |= 1ULL << j;
                adj[j] |= 1ULL << i;
            }
        }
        tested++;
        if (has_clique(adj[0], M)) continue;
        if (!is_dense_vt()) continue;
        hits++;
        printf("HIT n=%d S=", n);
        for (int d = 1; d <= h; d++)
            if (S >> (d - 1) & 1) printf("%d,", d);
        printf("\n");
        if (hits >= 3) break;
    }
    printf("circulant p=%d q=%d m=%d n=%d tested=%lld hits=%lld\n", P, Q, M, n, tested, hits);
    return 0;
}
