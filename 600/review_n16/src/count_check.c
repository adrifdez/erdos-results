#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXN 16

static int n;
static uint32_t adj[MAXN];
static int image[MAXN];
static int used[MAXN];
static int degree[MAXN];
static unsigned long long automorphisms;

static int decode_graph6(const char *line) {
    int size = line[0] - 63;
    memset(adj, 0, sizeof adj);
    int bit_index = 0;
    for (int j = 1; j < size; j++)
        for (int i = 0; i < j; i++) {
            int byte = line[1 + bit_index / 6] - 63;
            if ((byte >> (5 - bit_index % 6)) & 1) { adj[i] |= 1u << j; adj[j] |= 1u << i; }
            bit_index++;
        }
    return size;
}

static void extend(int v) {
    if (v == n) { automorphisms++; return; }
    for (int w = 0; w < n; w++) {
        if (used[w] || degree[w] != degree[v]) continue;
        int consistent = 1;
        for (int u = 0; u < v && consistent; u++)
            if (((adj[v] >> u) & 1) != ((adj[w] >> image[u]) & 1)) consistent = 0;
        if (!consistent) continue;
        used[w] = 1; image[v] = w;
        extend(v + 1);
        used[w] = 0;
    }
}

static unsigned long long labeled_count(int size, int min_degree, int max_degree) {
    int base = max_degree + 1;
    size_t states = 1;
    for (int i = 0; i < size; i++) states *= base;
    unsigned long long *current = calloc(states, sizeof *current);
    unsigned long long *next = calloc(states, sizeof *next);
    size_t power[MAXN];
    power[0] = 1;
    for (int i = 1; i < size; i++) power[i] = power[i - 1] * base;
    current[0] = 1;
    for (int i = 0; i < size; i++)
        for (int j = i + 1; j < size; j++) {
            memcpy(next, current, states * sizeof *current);
            for (size_t s = 0; s < states; s++) {
                if (!current[s]) continue;
                int di = (s / power[i]) % base, dj = (s / power[j]) % base;
                if (di < max_degree && dj < max_degree) next[s + power[i] + power[j]] += current[s];
            }
            unsigned long long *swap = current; current = next; next = swap;
        }
    unsigned long long total = 0;
    for (size_t s = 0; s < states; s++) {
        if (!current[s]) continue;
        int ok = 1;
        for (int i = 0; i < size && ok; i++) if ((int)((s / power[i]) % base) < min_degree) ok = 0;
        if (ok) total += current[s];
    }
    free(current); free(next);
    return total;
}

int main(int argc, char **argv) {
    int size = atoi(argv[1]), min_degree = atoi(argv[2]), max_degree = atoi(argv[3]);
    char line[256];
    unsigned long long factorial = 1;
    for (int i = 2; i <= size; i++) factorial *= i;
    unsigned long long orbit_sum = 0, classes = 0;
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0]) continue;
        n = decode_graph6(line);
        if (n != size) { fprintf(stderr, "size mismatch\n"); return 1; }
        int bad = 0;
        for (int v = 0; v < n; v++) { degree[v] = __builtin_popcount(adj[v]); if (degree[v] < min_degree || degree[v] > max_degree) bad = 1; }
        if (bad) continue;
        automorphisms = 0;
        memset(used, 0, sizeof used);
        extend(0);
        orbit_sum += factorial / automorphisms;
        classes++;
    }
    unsigned long long direct = labeled_count(size, min_degree, max_degree);
    printf("n=%d degrees in [%d,%d]: classes=%llu sum n!/|Aut|=%llu labeled_count_DP=%llu %s\n", size, min_degree, max_degree, classes, orbit_sum, direct, orbit_sum == direct ? "MATCH" : "MISMATCH");
    return 0;
}
