#include <stdio.h>
#include <stdlib.h>

#define MAXN 64

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: checkgraph file k_max [min_edges]\n"); return 2; }
    FILE *file = fopen(argv[1], "r");
    if (!file) { perror("open"); return 2; }
    int k_max = atoi(argv[2]);
    int min_edges = argc > 3 ? atoi(argv[3]) : 0;
    static unsigned char adjacency[MAXN][MAXN];
    int n, declared;
    if (fscanf(file, "%d %d", &n, &declared) != 2 || n < 1 || n > MAXN) { printf("FAIL header\n"); return 1; }
    int lines = 0, distinct = 0, failures = 0;
    int u, v;
    while (fscanf(file, "%d %d", &u, &v) == 2) {
        lines++;
        if (u < 0 || v < 0 || u >= n || v >= n) { printf("FAIL out of range %d %d\n", u, v); failures++; continue; }
        if (u == v) { printf("FAIL loop %d\n", u); failures++; continue; }
        if (adjacency[u][v]) { printf("FAIL repeated %d %d\n", u, v); failures++; continue; }
        adjacency[u][v] = adjacency[v][u] = 1;
        distinct++;
    }
    fclose(file);
    if (lines != declared) { printf("FAIL declared %d lines %d\n", declared, lines); failures++; }
    int histogram[MAXN] = {0};
    long triangle_sum = 0;
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++) {
            if (!adjacency[a][b]) continue;
            int t = 0;
            for (int c = 0; c < n; c++)
                if (adjacency[a][c] && adjacency[b][c]) t++;
            histogram[t]++;
            triangle_sum += t;
            if (t < 1 || t > k_max) { printf("FAIL edge %d %d in %d triangles\n", a, b, t); failures++; }
        }
    if (distinct < min_edges) { printf("FAIL only %d edges, need %d\n", distinct, min_edges); failures++; }
    printf("n=%d edges=%d triangles=%ld hist:", n, distinct, triangle_sum / 3);
    for (int t = 0; t < n; t++) if (histogram[t]) printf(" t%d=%d", t, histogram[t]);
    printf("\n%s\n", failures ? "CHECK FAIL" : "CHECK OK");
    return failures ? 1 : 0;
}
