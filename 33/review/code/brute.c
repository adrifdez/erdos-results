#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

int main(int argc, char **argv)
{
    int max_n = argc > 1 ? atoi(argv[1]) : 22;
    for (int n = 0; n <= max_n; n++) {
        uint64_t full = (n == 63) ? ~0ULL : ((1ULL << (n + 1)) - 1);
        uint64_t squares = 0;
        for (int m = 0; m * m <= n; m++) squares |= 1ULL << (m * m);
        int best = n + 2;
        uint64_t best_mask = 0;
        uint64_t limit = 1ULL << (n + 1);
        for (uint64_t mask = 1; mask < limit; mask++) {
            int size = __builtin_popcountll(mask);
            if (size >= best) continue;
            uint64_t reach = 0;
            for (int d = 0; d <= n; d++) if ((mask >> d) & 1) reach |= squares << d;
            if ((reach & full) == full) { best = size; best_mask = mask; }
        }
        printf("%d %d", n, best);
        printf(" ");
        int first = 1;
        for (int d = 0; d <= n; d++) if ((best_mask >> d) & 1) { printf(first ? "%d" : ",%d", d); first = 0; }
        printf("\n");
        fflush(stdout);
    }
    return 0;
}
