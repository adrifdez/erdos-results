#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static int is_prime(uint32_t n) {
    if (n < 2) return 0;
    for (uint32_t d = 2; (uint64_t)d * d <= n; d++)
        if (n % d == 0) return 0;
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "usage: keep k pmin pmax\n");
        return 1;
    }
    int k = atoi(argv[1]);
    uint32_t pmin = (uint32_t)strtoul(argv[2], NULL, 10);
    uint32_t pmax = (uint32_t)strtoul(argv[3], NULL, 10);
    uint8_t *sq = malloc(pmax + 1);
    for (uint32_t p = pmin; p <= pmax; p++) {
        if (!is_prime(p)) continue;
        memset(sq, 0, p);
        for (uint64_t r = 0; r < p; r++) sq[(r * r) % p] = 1;
        uint32_t cnt = 0;
        for (uint64_t r = 0; r < p; r++) {
            uint64_t v = 1;
            for (int j = 0; j < k; j++) v = v * ((r + j) % p) % p;
            v = (v + 1) % p;
            cnt += sq[v];
        }
        printf("%u %u\n", p, cnt);
    }
    free(sq);
    return 0;
}
