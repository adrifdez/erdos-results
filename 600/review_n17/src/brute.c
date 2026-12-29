#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 16
#define MAXK 6

static int popcount(unsigned value) { return __builtin_popcount(value); }

int main(int argc, char **argv) {
    char line[256];
    unsigned adjacency[MAXN];
    int best[MAXK + 1];
    long long graphs = 0;
    for (int k = 0; k <= MAXK; k++) best[k] = -1;
    while (fgets(line, sizeof line, stdin)) {
        size_t length = strcspn(line, "\r\n");
        line[length] = 0;
        if (length == 0) continue;
        int n = line[0] - 63;
        if (n < 1 || n > MAXN) { fprintf(stderr, "bad n\n"); return 1; }
        memset(adjacency, 0, sizeof adjacency);
        int bit = 0;
        int edges = 0;
        for (int j = 1; j < n; j++) {
            for (int i = 0; i < j; i++) {
                int byte = 1 + bit / 6;
                int shift = 5 - bit % 6;
                if (((line[byte] - 63) >> shift) & 1) {
                    adjacency[i] |= 1u << j;
                    adjacency[j] |= 1u << i;
                    edges++;
                }
                bit++;
            }
        }
        graphs++;
        int min_t = 1 << 30, max_t = 0;
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                if (!((adjacency[i] >> j) & 1)) continue;
                int t = popcount(adjacency[i] & adjacency[j]);
                if (t < min_t) min_t = t;
                if (t > max_t) max_t = t;
            }
        }
        if (edges == 0) { min_t = 1; max_t = 0; }
        if (min_t < 1) continue;
        for (int k = 1; k <= MAXK; k++)
            if (max_t <= k && edges > best[k]) best[k] = edges;
    }
    printf("graphs=%lld", graphs);
    for (int k = 1; k <= MAXK; k++) printf(" M_%d=%d", k, best[k]);
    printf("\n");
    return 0;
}
