#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAXN 16

static int best_by_top_book[MAXN];

static void consider(int n, const uint32_t *adjacent, int edge_count) {
    int lowest = MAXN, highest = 0;
    for (int u = 0; u < n; u++) {
        uint32_t later = adjacent[u] & ~((2u << u) - 1);
        while (later) {
            int v = __builtin_ctz(later);
            later &= later - 1;
            int book = __builtin_popcount(adjacent[u] & adjacent[v]);
            if (book < lowest) lowest = book;
            if (book > highest) highest = book;
            if (lowest == 0) return;
        }
    }
    if (edge_count == 0) highest = 0;
    if (edge_count > best_by_top_book[highest]) best_by_top_book[highest] = edge_count;
}

static void report(int n) {
    int best = 0;
    for (int k = 1; k <= n - 2; k++) {
        if (best_by_top_book[k] > best) best = best_by_top_book[k];
        if (best_by_top_book[0] > best) best = best_by_top_book[0];
        printf("n=%d k=%d M=%d\n", n, k, best);
    }
}

static void labelled(int n) {
    int pairs = n * (n - 1) / 2;
    int first[128], second[128], index = 0;
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++) { first[index] = u; second[index] = v; index++; }
    uint32_t adjacent[MAXN];
    memset(adjacent, 0, sizeof adjacent);
    int edge_count = 0;
    consider(n, adjacent, 0);
    uint64_t total = (uint64_t)1 << pairs;
    for (uint64_t step = 1; step < total; step++) {
        int bit = __builtin_ctzll(step);
        int u = first[bit], v = second[bit];
        adjacent[u] ^= 1u << v;
        adjacent[v] ^= 1u << u;
        edge_count += (adjacent[u] >> v & 1) ? 1 : -1;
        consider(n, adjacent, edge_count);
    }
}

static int graph6(int expected_n) {
    char line[4096];
    int count = 0;
    while (fgets(line, sizeof line, stdin)) {
        int n = line[0] - 63;
        if (n != expected_n) { fprintf(stderr, "unexpected order %d\n", n); exit(1); }
        uint32_t adjacent[MAXN];
        memset(adjacent, 0, sizeof adjacent);
        int edge_count = 0, position = 0;
        for (int v = 1; v < n; v++)
            for (int u = 0; u < v; u++, position++) {
                int byte = line[1 + position / 6] - 63;
                if (byte >> (5 - position % 6) & 1) {
                    adjacent[u] |= 1u << v;
                    adjacent[v] |= 1u << u;
                    edge_count++;
                }
            }
        consider(n, adjacent, edge_count);
        count++;
    }
    return count;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: brute labelled <n> | brute graph6 <n> < graphs\n");
        return 2;
    }
    int n = atoi(argv[2]);
    if (n < 3 || n > MAXN) return 2;
    if (strcmp(argv[1], "labelled") == 0) {
        if (n > 8) return 2;
        labelled(n);
    } else {
        int count = graph6(n);
        fprintf(stderr, "read %d graphs\n", count);
    }
    report(n);
    return 0;
}
