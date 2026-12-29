#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_N 16
#define TABLE_SIZE (1u << 20)

static int vertex_count;
static int best_edges[MAX_N];
static uint64_t seq_keys[TABLE_SIZE];
static int seq_min_max_book[TABLE_SIZE];
static int seq_used[TABLE_SIZE];

static void record_sequence(uint64_t key, int max_book) {
    uint64_t slot = (key * 0x9E3779B97F4A7C15ull) >> 44;
    while (seq_used[slot] && seq_keys[slot] != key) slot = (slot + 1) & (TABLE_SIZE - 1);
    if (!seq_used[slot]) {
        seq_used[slot] = 1;
        seq_keys[slot] = key;
        seq_min_max_book[slot] = max_book;
        return;
    }
    if (max_book < seq_min_max_book[slot]) seq_min_max_book[slot] = max_book;
}

static int compare_desc(const void *a, const void *b) {
    return *(const int *)b - *(const int *)a;
}

static void evaluate(const uint32_t *adj) {
    int edges = 0, min_book = MAX_N, max_book = 0;
    for (int u = 0; u < vertex_count; u++) {
        uint32_t later = adj[u] >> (u + 1);
        for (int v = u + 1; later; v++, later >>= 1) {
            if (!(later & 1u)) continue;
            int book = __builtin_popcount(adj[u] & adj[v]);
            edges++;
            if (book < min_book) min_book = book;
            if (book > max_book) max_book = book;
        }
    }
    if (edges == 0) return;
    if (min_book < 1) return;
    for (int k = max_book; k < MAX_N; k++)
        if (edges > best_edges[k]) best_edges[k] = edges;
    int degrees[MAX_N];
    for (int u = 0; u < vertex_count; u++) degrees[u] = __builtin_popcount(adj[u]);
    qsort(degrees, vertex_count, sizeof(int), compare_desc);
    uint64_t key = 0;
    for (int u = 0; u < vertex_count; u++) key = key * 16 + (uint64_t)degrees[u];
    record_sequence(key, max_book);
}

static void enumerate_labelled(void) {
    int pairs = vertex_count * (vertex_count - 1) / 2;
    int pair_u[MAX_N * MAX_N], pair_v[MAX_N * MAX_N];
    int p = 0;
    for (int u = 0; u < vertex_count; u++)
        for (int v = u + 1; v < vertex_count; v++) {
            pair_u[p] = u;
            pair_v[p] = v;
            p++;
        }
    uint32_t adj[MAX_N];
    for (uint64_t mask = 0; mask < (1ull << pairs); mask++) {
        memset(adj, 0, sizeof adj);
        for (int i = 0; i < pairs; i++)
            if (mask >> i & 1ull) {
                adj[pair_u[i]] |= 1u << pair_v[i];
                adj[pair_v[i]] |= 1u << pair_u[i];
            }
        evaluate(adj);
    }
}

static void enumerate_graph6(void) {
    char line[256];
    uint32_t adj[MAX_N];
    while (fgets(line, sizeof line, stdin)) {
        int n = line[0] - 63;
        if (n != vertex_count) {
            fprintf(stderr, "unexpected order %d\n", n);
            exit(2);
        }
        memset(adj, 0, sizeof adj);
        int bit = 0;
        for (int v = 1; v < n; v++)
            for (int u = 0; u < v; u++, bit++) {
                int byte = line[1 + bit / 6] - 63;
                if (byte >> (5 - bit % 6) & 1) {
                    adj[u] |= 1u << v;
                    adj[v] |= 1u << u;
                }
            }
        evaluate(adj);
    }
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: brute labelled|graph6 n\n");
        return 2;
    }
    vertex_count = atoi(argv[2]);
    if (strcmp(argv[1], "labelled") == 0) enumerate_labelled();
    else enumerate_graph6();
    for (int k = 1; k <= vertex_count - 2 || k == 1; k++) printf("M %d %d %d\n", vertex_count, k, best_edges[k]);
    for (uint32_t slot = 0; slot < TABLE_SIZE; slot++) {
        if (!seq_used[slot]) continue;
        printf("SEQ %d ", vertex_count);
        for (int u = vertex_count - 1; u >= 0; u--) printf(u ? "%d-" : "%d", (int)(seq_keys[slot] >> (4 * u) & 15));
        printf(" %d\n", seq_min_max_book[slot]);
    }
    return 0;
}
