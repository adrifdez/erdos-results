#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef uint64_t u64;

static int P, Q, M;
static int n;
static u64 adj[64];

static int nd;
static int cap;
static u64 *dset;
static int *dslack;
static int *vlist_start, *vlist_len, *vlist;
static int *vfill;
static long long out_count;

static char outbuf[1 << 16];

static int parse_g6(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    if (p[0] < 63 || p[0] >= 126) return -1;
    n = p[0] - 63;
    p++;
    memset(adj, 0, sizeof adj);
    int cur = 0, k = 6;
    for (int j = 1; j < n; j++)
        for (int i = 0; i < j; i++) {
            if (k == 6) {
                if (*p < 63 || *p > 126) return -1;
                cur = *p++ - 63;
                k = 0;
            }
            if ((cur >> (5 - k)) & 1) {
                adj[i] |= 1ULL << j;
                adj[j] |= 1ULL << i;
            }
            k++;
        }
    return 0;
}

static void emit(u64 X) {
    int N1 = n + 1;
    int pos = 0;
    outbuf[pos++] = (char)(N1 + 63);
    int cur = 0, k = 0;
    for (int j = 1; j < N1; j++)
        for (int i = 0; i < j; i++) {
            int b = (j < n) ? (int)((adj[i] >> j) & 1) : (int)((X >> i) & 1);
            cur = (cur << 1) | b;
            if (++k == 6) {
                outbuf[pos++] = (char)(cur + 63);
                cur = 0;
                k = 0;
            }
        }
    if (k) {
        cur <<= (6 - k);
        outbuf[pos++] = (char)(cur + 63);
    }
    outbuf[pos++] = '\n';
    fwrite(outbuf, 1, pos, stdout);
    out_count++;
}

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

static void add_demand(u64 S, int d) {
    if (nd == cap) {
        cap = cap ? 2 * cap : 4096;
        dset = realloc(dset, cap * sizeof(u64));
        dslack = realloc(dslack, cap * sizeof(int));
    }
    dset[nd] = S;
    dslack[nd] = (P - 1) - d;
    nd++;
}

static int impossible;

static void gen_demands(int start, int depth, u64 chosen, int edges) {
    if (depth == P - 1) {
        int d = Q - edges;
        if (d > 0) {
            if (d > P - 1) impossible = 1;
            add_demand(chosen, d);
        }
        return;
    }
    for (int v = start; v <= n - (P - 1 - depth); v++) {
        int add = __builtin_popcountll(adj[v] & chosen);
        gen_demands(v + 1, depth + 1, chosen | (1ULL << v), edges + add);
        if (impossible) return;
    }
}

static int order[64];
static int deg[64];
static int maxdeg;
static int use_filter = 1;

static int new_vertex_has_max_degree(u64 X) {
    int dx = __builtin_popcountll(X);
    for (int u = 0; u < n; u++)
        if (deg[u] + (int)((X >> u) & 1) > dx) return 0;
    return 1;
}

static void dfs(int idx, u64 X) {
    if (use_filter && __builtin_popcountll(X) + (n - idx) < maxdeg) return;
    if (idx == n) {
        if (!use_filter || new_vertex_has_max_degree(X)) emit(X);
        return;
    }
    int v = order[idx];
    if (!has_clique(X & adj[v], M - 1)) dfs(idx + 1, X | (1ULL << v));
    int s = vlist_start[v], L = vlist_len[v];
    int ok = 1, j;
    for (j = 0; j < L; j++) {
        int di = vlist[s + j];
        if (--dslack[di] < 0) ok = 0;
    }
    if (ok) dfs(idx + 1, X);
    for (j = 0; j < L; j++) dslack[vlist[s + j]]++;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: extend p q m < in.g6 > out.g6\n");
        return 1;
    }
    P = atoi(argv[1]);
    Q = atoi(argv[2]);
    M = atoi(argv[3]);
    if (argc > 4 && strcmp(argv[4], "nofilter") == 0) use_filter = 0;
    static char line[4096];
    long long graphs = 0;
    vlist_start = malloc(64 * sizeof(int));
    vlist_len = malloc(64 * sizeof(int));
    vfill = malloc(64 * sizeof(int));
    int vcap = 0;
    vlist = NULL;
    while (fgets(line, sizeof line, stdin)) {
        if (line[0] == '\n' || line[0] == '>') continue;
        if (parse_g6(line) != 0) {
            fprintf(stderr, "bad graph6\n");
            return 2;
        }
        graphs++;
        maxdeg = 0;
        for (int u = 0; u < n; u++) {
            deg[u] = __builtin_popcountll(adj[u]);
            if (deg[u] > maxdeg) maxdeg = deg[u];
        }
        nd = 0;
        impossible = 0;
        if (n >= P - 1) gen_demands(0, 0, 0, 0);
        if (impossible) continue;
        for (int v = 0; v < n; v++) vlist_len[v] = 0;
        for (int i = 0; i < nd; i++) {
            u64 S = dset[i];
            while (S) {
                int v = __builtin_ctzll(S);
                S &= S - 1;
                vlist_len[v]++;
            }
        }
        int tot = 0;
        for (int v = 0; v < n; v++) {
            vlist_start[v] = tot;
            vfill[v] = 0;
            tot += vlist_len[v];
        }
        if (tot > vcap) {
            vcap = tot + 1024;
            vlist = realloc(vlist, vcap * sizeof(int));
        }
        for (int i = 0; i < nd; i++) {
            u64 S = dset[i];
            while (S) {
                int v = __builtin_ctzll(S);
                S &= S - 1;
                vlist[vlist_start[v] + vfill[v]++] = i;
            }
        }
        for (int v = 0; v < n; v++) order[v] = v;
        for (int a = 1; a < n; a++) {
            int x = order[a], b = a - 1;
            while (b >= 0 && vlist_len[order[b]] < vlist_len[x]) {
                order[b + 1] = order[b];
                b--;
            }
            order[b + 1] = x;
        }
        dfs(0, 0);
    }
    fprintf(stderr, "extend: graphs_in=%lld children_out=%lld\n", graphs, out_count);
    return 0;
}
