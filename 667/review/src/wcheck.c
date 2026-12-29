#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef uint64_t u64;

static int n;
static u64 adj[64];

static int parse_g6(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    if (p[0] < 63 || p[0] > 125) return -1;
    if (p[0] == 126) return -1;
    n = p[0] - 63;
    p++;
    memset(adj, 0, sizeof adj);
    int bit = 0, cur = 0, k = 6;
    for (int j = 1; j < n; j++) {
        for (int i = 0; i < j; i++) {
            if (k == 6) {
                if (*p < 63 || *p > 126) return -1;
                cur = *p++ - 63;
                k = 0;
            }
            bit = (cur >> (5 - k)) & 1;
            k++;
            if (bit) {
                adj[i] |= 1ULL << j;
                adj[j] |= 1ULL << i;
            }
        }
    }
    if (*p != 0 && *p != '\n' && *p != '\r') return -2;
    return 0;
}

static int best_clique;

static void clique_rec(u64 cand, int size) {
    if (!cand) {
        if (size > best_clique) best_clique = size;
        return;
    }
    if (size + __builtin_popcountll(cand) <= best_clique) return;
    while (cand) {
        if (size + __builtin_popcountll(cand) <= best_clique) return;
        int v = __builtin_ctzll(cand);
        cand &= cand - 1;
        clique_rec(cand & adj[v], size + 1);
    }
}

static int clique_number(void) {
    best_clique = 0;
    u64 all = (n == 64) ? ~0ULL : ((1ULL << n) - 1);
    clique_rec(all, 0);
    return best_clique;
}

static int best_min;
static int target_p;

static void mine_rec(int start, int depth, u64 chosen, int edges) {
    if (edges >= best_min) return;
    if (depth == target_p) {
        best_min = edges;
        return;
    }
    for (int v = start; v <= n - (target_p - depth); v++) {
        int add = __builtin_popcountll(adj[v] & chosen);
        mine_rec(v + 1, depth + 1, chosen | (1ULL << v), edges + add);
    }
}

static int min_edges(int p) {
    if (n < p) return 1000;
    target_p = p;
    best_min = 1000;
    mine_rec(0, 0, 0, 0);
    return best_min;
}

static long long count_exact_rec(int start, int depth, u64 chosen, int edges, int p, int q) {
    if (depth == p) return edges < q ? 1 : 0;
    long long c = 0;
    for (int v = start; v <= n - (p - depth); v++) {
        int add = __builtin_popcountll(adj[v] & chosen);
        c += count_exact_rec(v + 1, depth + 1, chosen | (1ULL << v), edges + add, p, q);
    }
    return c;
}

int main(int argc, char **argv) {
    int brute = argc > 1 && strcmp(argv[1], "--brute") == 0;
    int dump = argc > 1 && strcmp(argv[1], "--dump") == 0;
    char line[8192];
    int lineno = 0;
    while (fgets(line, sizeof line, stdin)) {
        lineno++;
        int p, q, m, N, cnt;
        char g6[8000];
        if (sscanf(line, "%d %d %d %d %d %7999s", &p, &q, &m, &N, &cnt, g6) != 6) {
            printf("%d PARSE_ERROR\n", lineno);
            continue;
        }
        if (parse_g6(g6) != 0) {
            printf("%d %d %d %d %d G6_ERROR\n", lineno, p, q, m, N);
            continue;
        }
        if (dump) {
            printf("G %d", n);
            for (int i = 0; i < n; i++)
                for (int j = i + 1; j < n; j++)
                    if (adj[i] >> j & 1) printf(" %d-%d", i, j);
            printf("\n");
            continue;
        }
        int e = 0;
        for (int i = 0; i < n; i++) e += __builtin_popcountll(adj[i]);
        e /= 2;
        int om = clique_number();
        int m5 = min_edges(5), m6 = min_edges(6), m7 = min_edges(7);
        int mp = p == 5 ? m5 : p == 6 ? m6 : m7;
        long long bad = -1;
        if (brute) bad = count_exact_rec(0, 0, 0, 0, p, q);
        int ok_n = (n == N - 1);
        int ok_d = (mp >= q);
        int ok_c = (om <= m);
        int ok_b = brute ? (bad == 0) : 1;
        printf("%d %d %d %d %d n=%d e=%d omega=%d min5=%d min6=%d min7=%d badsets=%lld %s\n",
               lineno, p, q, m, N, n, e, om, m5, m6, m7, bad,
               (ok_n && ok_d && ok_c && ok_b) ? "PASS" : "FAIL");
        fflush(stdout);
    }
    return 0;
}
