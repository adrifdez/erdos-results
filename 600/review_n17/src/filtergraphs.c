#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: filtergraphs k min_edges < graph6\n"); return 2; }
    int k = atoi(argv[1]), min_edges = atoi(argv[2]);
    char line[256];
    unsigned adjacency[32];
    while (fgets(line, sizeof line, stdin)) {
        size_t length = strcspn(line, "\r\n");
        line[length] = 0;
        if (!length) continue;
        int n = line[0] - 63;
        memset(adjacency, 0, sizeof adjacency);
        int bit = 0, edges = 0;
        for (int j = 1; j < n; j++)
            for (int i = 0; i < j; i++) {
                if (((line[1 + bit / 6] - 63) >> (5 - bit % 6)) & 1) {
                    adjacency[i] |= 1u << j; adjacency[j] |= 1u << i; edges++;
                }
                bit++;
            }
        if (edges < min_edges || edges == 0) continue;
        int ok = 1;
        for (int i = 0; i < n && ok; i++)
            for (int j = i + 1; j < n && ok; j++)
                if ((adjacency[i] >> j) & 1) {
                    int t = __builtin_popcount(adjacency[i] & adjacency[j]);
                    if (t < 1 || t > k) ok = 0;
                }
        if (ok) puts(line);
    }
    return 0;
}
