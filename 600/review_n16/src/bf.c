#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAXN 16
#define MAXK 6

static int decode_graph6(const char *line, uint32_t *adj) {
    int n = line[0] - 63;
    if (n < 1 || n > MAXN) return -1;
    memset(adj, 0, sizeof(uint32_t) * MAXN);
    int bit_index = 0;
    const char *p = line + 1;
    for (int j = 1; j < n; j++) {
        for (int i = 0; i < j; i++) {
            int byte = p[bit_index / 6] - 63;
            int bit = (byte >> (5 - bit_index % 6)) & 1;
            if (bit) {
                adj[i] |= 1u << j;
                adj[j] |= 1u << i;
            }
            bit_index++;
        }
    }
    return n;
}

int main(int argc, char **argv) {
    int kmax = argc > 1 ? atoi(argv[1]) : 4;
    char line[256];
    uint32_t adj[MAXN];
    long long graphs = 0;
    int best[MAXK + 1];
    long long best_count[MAXK + 1];
    char best_g6[MAXK + 1][256];
    for (int k = 0; k <= MAXK; k++) { best[k] = -1; best_count[k] = 0; best_g6[k][0] = 0; }
    int n_seen = 0;
    while (fgets(line, sizeof line, stdin)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
        if (!len) continue;
        int n = decode_graph6(line, adj);
        if (n < 0) { fprintf(stderr, "bad line %s\n", line); return 1; }
        n_seen = n;
        graphs++;
        int edges = 0, min_tri = 1 << 20, max_tri = 0;
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                if (!(adj[i] >> j & 1)) continue;
                edges++;
                int t = __builtin_popcount(adj[i] & adj[j]);
                if (t < min_tri) min_tri = t;
                if (t > max_tri) max_tri = t;
            }
        }
        if (edges == 0) { min_tri = 1; max_tri = 0; }
        for (int k = 1; k <= kmax; k++) {
            if (min_tri >= 1 && max_tri <= k) {
                if (edges > best[k]) { best[k] = edges; best_count[k] = 0; strcpy(best_g6[k], line); }
                if (edges == best[k]) best_count[k]++;
            }
        }
    }
    printf("graphs=%lld n=%d\n", graphs, n_seen);
    for (int k = 1; k <= kmax; k++)
        printf("k=%d max_edges=%d extremal_classes=%lld example=%s\n", k, best[k], best_count[k], best_g6[k]);
    return 0;
}
