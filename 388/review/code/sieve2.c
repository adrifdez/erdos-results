#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <omp.h>

#define SEG_WORDS 1024
#define MAX_PRIMES 128

static int k_len;

static uint64_t pow_mod(uint64_t b, uint64_t e, uint64_t m) {
    uint64_t r = 1 % m;
    b %= m;
    while (e) {
        if (e & 1) r = r * b % m;
        b = b * b % m;
        e >>= 1;
    }
    return r;
}

static uint8_t *residue_ok(uint32_t p) {
    uint8_t *ok = malloc(p);
    uint64_t prod = 0;
    int valid = 0;
    for (uint64_t r = 0; r < p; r++) {
        if (!valid || r % p == 0) {
            prod = 1;
            for (int j = 0; j < k_len; j++) prod = prod * ((r + (uint64_t)j) % p) % p;
            valid = 1;
        } else {
            uint64_t leaving = (r - 1) % p;
            uint64_t entering = (r - 1 + (uint64_t)k_len) % p;
            if (leaving == 0) {
                prod = 1;
                for (int j = 0; j < k_len; j++) prod = prod * ((r + (uint64_t)j) % p) % p;
            } else {
                prod = prod * entering % p * pow_mod(leaving, p - 2, p) % p;
            }
        }
        uint64_t v = (prod + 1) % p;
        uint64_t e = pow_mod(v, (p - 1) / 2, p);
        ok[r] = (v == 0 || e == 1) ? 1 : 0;
    }
    return ok;
}

int main(int argc, char **argv) {
    if (argc != 6) {
        fprintf(stderr, "usage: sieve2 k x_lo x_hi primesfile threads\n");
        return 1;
    }
    k_len = atoi(argv[1]);
    uint64_t x_lo = strtoull(argv[2], NULL, 10);
    uint64_t x_hi = strtoull(argv[3], NULL, 10);
    FILE *fh = fopen(argv[4], "r");
    int threads = atoi(argv[5]);
    int nd, ns;
    uint32_t dp[MAX_PRIMES], sp[MAX_PRIMES];
    if (fscanf(fh, "%d", &nd) != 1 || nd > MAX_PRIMES) return 3;
    for (int i = 0; i < nd; i++) if (fscanf(fh, "%u", &dp[i]) != 1) return 3;
    if (fscanf(fh, "%d", &ns) != 1 || ns > MAX_PRIMES) return 3;
    for (int i = 0; i < ns; i++) if (fscanf(fh, "%u", &sp[i]) != 1) return 3;
    fclose(fh);
    for (int i = 0; i < nd; i++) if (dp[i] <= 64) { fprintf(stderr, "dense prime must exceed 64\n"); return 3; }

    uint64_t *bits[MAX_PRIMES];
    for (int d = 0; d < nd; d++) {
        uint32_t p = dp[d];
        uint8_t *ok = residue_ok(p);
        uint64_t nw = (p + 128) / 64 + 2;
        bits[d] = calloc(nw, sizeof(uint64_t));
        for (uint64_t y = 0; y < nw * 64; y++)
            if (ok[y % p]) bits[d][y / 64] |= (1ULL << (y % 64));
        free(ok);
    }
    uint8_t *sok[MAX_PRIMES];
    for (int s = 0; s < ns; s++) sok[s] = residue_ok(sp[s]);

    uint64_t span = x_hi - x_lo + 1;
    uint64_t seg_bits = (uint64_t)SEG_WORDS * 64;
    uint64_t nseg = (span + seg_bits - 1) / seg_bits;
    uint64_t tot_bits = 0, tot_dense = 0, tot_surv = 0;
    omp_set_num_threads(threads);
#pragma omp parallel reduction(+:tot_bits,tot_dense,tot_surv)
    {
        uint64_t seg[SEG_WORDS];
#pragma omp for schedule(dynamic, 64)
        for (uint64_t g = 0; g < nseg; g++) {
            uint64_t base = x_lo + g * seg_bits;
            uint64_t len = x_hi - base + 1;
            if (len > seg_bits) len = seg_bits;
            uint64_t nw = (len + 63) / 64;
            for (uint64_t j = 0; j < nw; j++) seg[j] = ~0ULL;
            if (len % 64) seg[nw - 1] = (1ULL << (len % 64)) - 1;
            tot_bits += len;
            for (int d = 0; d < nd; d++) {
                uint64_t p = dp[d];
                const uint64_t *b = bits[d];
                uint64_t o = base % p;
                for (uint64_t j = 0; j < nw; j++) {
                    uint64_t wi = o >> 6, sh = o & 63;
                    uint64_t w = sh ? ((b[wi] >> sh) | (b[wi + 1] << (64 - sh))) : b[wi];
                    seg[j] &= w;
                    o += 64;
                    if (o >= p) o -= p;
                }
            }
            for (uint64_t j = 0; j < nw; j++) {
                uint64_t w = seg[j];
                while (w) {
                    int i = __builtin_ctzll(w);
                    w &= w - 1;
                    tot_dense++;
                    uint64_t x = base + j * 64 + (uint64_t)i;
                    int pass = 1;
                    for (int s = 0; s < ns; s++) {
                        if (!sok[s][x % sp[s]]) { pass = 0; break; }
                    }
                    if (pass) {
                        tot_surv++;
#pragma omp critical
                        {
                            printf("S %llu\n", (unsigned long long)x);
                            fflush(stdout);
                        }
                    }
                }
            }
        }
    }
    printf("STAT k=%d x_lo=%llu x_hi=%llu bits=%llu after_dense=%llu survivors=%llu\n",
           k_len, (unsigned long long)x_lo, (unsigned long long)x_hi,
           (unsigned long long)tot_bits, (unsigned long long)tot_dense, (unsigned long long)tot_surv);
    printf("DONE\n");
    return 0;
}
