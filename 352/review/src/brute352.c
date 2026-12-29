#include <stdio.h>
#include <stdlib.h>

static long long n_value;
static int domain_size;
static int px[20000], py[20000];
static int best_size;
static int chosen[512];
static int best_set[512];
static long long node_count;

static int allowed(int a, int b, int c) {
    long long ux = px[b] - px[a], uy = py[b] - py[a];
    long long vx = px[c] - px[a], vy = py[c] - py[a];
    long long wx = px[c] - px[b], wy = py[c] - py[b];
    long long area2 = ux * vy - uy * vx;
    if (area2 < 0) area2 = -area2;
    long long d1 = ux * ux + uy * uy, d2 = vx * vx + vy * vy, d3 = wx * wx + wy * wy;
    long long dm = d1 > d2 ? d1 : d2;
    if (d3 > dm) dm = d3;
    long long e = area2 - 2 * n_value;
    return e * e > 4 * dm;
}

static void search(int depth, int *cands, int count) {
    node_count++;
    if (depth > best_size) {
        best_size = depth;
        for (int i = 0; i < depth; i++) best_set[i] = chosen[i];
    }
    if (depth + count <= best_size) return;
    int *next = malloc(sizeof(int) * (count > 0 ? count : 1));
    for (int i = 0; i < count; i++) {
        if (depth + (count - i) <= best_size) break;
        int p = cands[i];
        chosen[depth] = p;
        int m = 0;
        for (int j = i + 1; j < count; j++) {
            int c = cands[j];
            int ok = allowed(p, p, c) && allowed(p, c, c);
            for (int s = 0; ok && s < depth; s++) ok = allowed(chosen[s], p, c);
            if (ok) next[m++] = c;
        }
        search(depth + 1, next, m);
    }
    free(next);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: brute352 N\n");
        return 2;
    }
    n_value = atoll(argv[1]);
    int r = (int)n_value;
    domain_size = 0;
    px[0] = 0;
    py[0] = 0;
    domain_size = 1;
    for (int x = 0; x <= r; x++)
        for (int y = -r; y <= r; y++) {
            if (x == 0 && y <= 0) continue;
            if ((long long)x * x + (long long)y * y >= n_value * n_value) continue;
            px[domain_size] = x;
            py[domain_size] = y;
            domain_size++;
        }
    int *cands = malloc(sizeof(int) * domain_size);
    int m = 0;
    for (int i = 1; i < domain_size; i++)
        if (allowed(0, 0, i) && allowed(0, i, i)) cands[m++] = i;
    chosen[0] = 0;
    best_size = 0;
    search(1, cands, m);
    printf("N=%lld f=%d nodes=%lld set:", n_value, best_size, node_count);
    for (int i = 0; i < best_size; i++) printf(" %d %d", px[best_set[i]], py[best_set[i]]);
    printf("\n");
    return 0;
}
