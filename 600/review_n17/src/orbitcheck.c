#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MAXD 16

static int d_global, k_global;
static unsigned adjacency[MAXD];
static int degree[MAXD];
static int image[MAXD];
static unsigned used;
static uint64_t automorphisms;

static void extend(int vertex) {
    if (vertex == d_global) { automorphisms++; return; }
    for (int target = 0; target < d_global; target++) {
        if ((used >> target) & 1) continue;
        if (degree[target] != degree[vertex]) continue;
        int ok = 1;
        for (int earlier = 0; earlier < vertex && ok; earlier++) {
            int a = (adjacency[vertex] >> earlier) & 1;
            int b = (adjacency[target] >> image[earlier]) & 1;
            if (a != b) ok = 0;
        }
        if (!ok) continue;
        image[vertex] = target;
        used |= 1u << target;
        extend(vertex + 1);
        used &= ~(1u << target);
    }
}

static uint64_t labeled_count_dp(int d, int k) {
    uint64_t states = 1;
    for (int i = 0; i < d; i++) states *= (uint64_t)(k + 1);
    uint64_t *count = calloc(states, sizeof(uint64_t));
    uint64_t weight[MAXD];
    weight[0] = 1;
    for (int i = 1; i < d; i++) weight[i] = weight[i - 1] * (uint64_t)(k + 1);
    count[0] = 1;
    for (int i = 0; i < d; i++)
        for (int j = i + 1; j < d; j++)
            for (uint64_t s = states; s-- > 0;) {
                if (!count[s]) continue;
                uint64_t di = (s / weight[i]) % (uint64_t)(k + 1);
                uint64_t dj = (s / weight[j]) % (uint64_t)(k + 1);
                if ((int)di < k && (int)dj < k) count[s + weight[i] + weight[j]] += count[s];
            }
    uint64_t total = 0;
    for (uint64_t s = 0; s < states; s++) {
        if (!count[s]) continue;
        uint64_t t = s;
        int ok = 1;
        for (int i = 0; i < d; i++) { if (t % (uint64_t)(k + 1) == 0) ok = 0; t /= (uint64_t)(k + 1); }
        if (ok) total += count[s];
    }
    free(count);
    return total;
}

static uint64_t labeled_count_brute(int d, int k) {
    int pairs = d * (d - 1) / 2;
    int pi[64], pj[64], p = 0;
    for (int i = 0; i < d; i++) for (int j = i + 1; j < d; j++) { pi[p] = i; pj[p] = j; p++; }
    uint64_t total = 0;
    for (uint64_t mask = 0; mask < (1ull << pairs); mask++) {
        int deg[MAXD] = {0};
        for (int e = 0; e < pairs; e++) if ((mask >> e) & 1) { deg[pi[e]]++; deg[pj[e]]++; }
        int ok = 1;
        for (int i = 0; i < d; i++) if (deg[i] < 1 || deg[i] > k) ok = 0;
        total += ok;
    }
    return total;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: orbitcheck d k < graph6\n"); return 2; }
    int d = atoi(argv[1]), k = atoi(argv[2]);
    d_global = d; k_global = k;
    uint64_t factorial = 1;
    for (int i = 2; i <= d; i++) factorial *= (uint64_t)i;
    char line[256];
    uint64_t orbit_sum = 0, graphs = 0, bad = 0;
    while (fgets(line, sizeof line, stdin)) {
        size_t length = strcspn(line, "\r\n");
        line[length] = 0;
        if (!length) continue;
        int n = line[0] - 63;
        if (n != d) { bad++; continue; }
        memset(adjacency, 0, sizeof adjacency);
        memset(degree, 0, sizeof degree);
        int bit = 0;
        for (int j = 1; j < n; j++)
            for (int i = 0; i < j; i++) {
                if (((line[1 + bit / 6] - 63) >> (5 - bit % 6)) & 1) {
                    adjacency[i] |= 1u << j; adjacency[j] |= 1u << i;
                    degree[i]++; degree[j]++;
                }
                bit++;
            }
        for (int i = 0; i < n; i++) if (degree[i] < 1 || degree[i] > k) bad++;
        automorphisms = 0; used = 0;
        extend(0);
        if (factorial % automorphisms) bad++;
        orbit_sum += factorial / automorphisms;
        graphs++;
    }
    uint64_t dp = labeled_count_dp(d, k);
    printf("d=%d k=%d classes=%llu bad=%llu orbit_sum=%llu labeled_dp=%llu", d, k,
           (unsigned long long)graphs, (unsigned long long)bad,
           (unsigned long long)orbit_sum, (unsigned long long)dp);
    if (d <= 7) printf(" labeled_brute=%llu", (unsigned long long)labeled_count_brute(d, k));
    printf(" %s\n", (!bad && orbit_sum == dp) ? "MATCH" : "MISMATCH");
    return 0;
}
