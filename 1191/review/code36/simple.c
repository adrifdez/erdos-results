#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAXN 48
#define MAXV 8192

static int n, split_depth, parts, part, split_by_key;
static long long limit[MAXN + 1];
static int marks[MAXN + 1];
static unsigned char used[MAXV];
static unsigned long long level_count[MAXN + 1], solutions, prefix_seen, prefix_taken;

static void extend(int k)
{
    if (k == split_depth && parts > 1) {
        unsigned long long id = prefix_seen++;
        if (split_by_key) {
            id = 0;
            for (int i = 1; i <= k; i++) id = id * 1000003ULL + (unsigned long long)marks[i];
        }
        if (id % (unsigned long long)parts != (unsigned long long)part) return;
        prefix_taken++;
    }
    if (k == n) {
        solutions++;
        printf("RULER");
        for (int i = 0; i <= n; i++) printf(" %d", marks[i]);
        printf("\n");
        return;
    }
    for (int x = marks[k] + 1; x <= limit[k + 1]; x++) {
        int clash = 0;
        for (int i = k; i >= 0; i--) {
            if (used[x - marks[i]]) {
                clash = 1;
                break;
            }
        }
        if (clash) continue;
        for (int i = 0; i <= k; i++) used[x - marks[i]] = 1;
        marks[k + 1] = x;
        level_count[k + 1]++;
        extend(k + 1);
        for (int i = 0; i <= k; i++) used[x - marks[i]] = 0;
    }
}

int main(int argc, char **argv)
{
    if (argc < 8) {
        fprintf(stderr, "usage: %s n num den strict split_depth parts part [split_by_key]\n", argv[0]);
        return 2;
    }
    n = atoi(argv[1]);
    long long num = atoll(argv[2]), den = atoll(argv[3]);
    int strict = atoi(argv[4]);
    split_depth = atoi(argv[5]);
    parts = atoi(argv[6]);
    part = atoi(argv[7]);
    split_by_key = argc > 8 ? atoi(argv[8]) : 0;
    if (n < 1 || n > MAXN || num < 1 || den < 1 || parts < 1 || part < 0 || part >= parts) return 2;
    for (int k = 1; k <= n; k++) {
        long long scaled = num * k * k;
        limit[k] = strict ? (scaled - 1) / den : scaled / den;
        if (limit[k] >= MAXV) return 3;
    }
    memset(used, 0, sizeof used);
    marks[0] = 0;
    clock_t t0 = clock();
    extend(0);
    double seconds = (double)(clock() - t0) / CLOCKS_PER_SEC;
    unsigned long long total = 0;
    for (int k = 1; k <= n; k++) total += level_count[k];
    printf("SIMPLE n=%d V=%lld/%lld strict=%d split=%d keysplit=%d parts=%d part=%d nodes=%llu solutions=%llu prefixes_seen=%llu prefixes_taken=%llu cpu=%.2f\n",
           n, num, den, strict, split_depth, split_by_key, parts, part, total, solutions, prefix_seen, prefix_taken, seconds);
    printf("LEVELS");
    for (int k = 1; k <= n; k++) printf(" %llu", level_count[k]);
    printf("\n");
    return 0;
}
