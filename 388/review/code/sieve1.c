#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <omp.h>

#define BLOCK_WORDS 512
#define MAX_DENSE 32
#define MAX_SPARSE 128

typedef struct {
    uint32_t p;
    uint8_t *ok;
} prime_set;

static int k_len;

static uint8_t *allowed_table(uint32_t p) {
    uint8_t *sq = calloc(p, 1);
    uint8_t *ok = calloc(p, 1);
    for (uint64_t r = 0; r < p; r++) sq[(r * r) % p] = 1;
    for (uint64_t r = 0; r < p; r++) {
        uint64_t v = 1;
        for (int j = 0; j < k_len; j++) v = v * ((r + (uint64_t)j) % p) % p;
        ok[r] = sq[(v + 1) % p];
    }
    free(sq);
    return ok;
}

static uint64_t inv_mod(uint64_t a, uint64_t m) {
    int64_t t = 0, nt = 1;
    int64_t r = (int64_t)m, nr = (int64_t)(a % m);
    while (nr != 0) {
        int64_t q = r / nr, tmp;
        tmp = t - q * nt; t = nt; nt = tmp;
        tmp = r - q * nr; r = nr; nr = tmp;
    }
    if (r != 1) { fprintf(stderr, "not invertible\n"); exit(2); }
    if (t < 0) t += (int64_t)m;
    return (uint64_t)t;
}

int main(int argc, char **argv) {
    if (argc != 8) {
        fprintf(stderr, "usage: sieve1 k x_lo x_hi primesfile chunk_lo chunk_hi threads\n");
        return 1;
    }
    k_len = atoi(argv[1]);
    uint64_t x_lo = strtoull(argv[2], NULL, 10);
    uint64_t x_hi = strtoull(argv[3], NULL, 10);
    FILE *fh = fopen(argv[4], "r");
    long chunk_lo = atol(argv[5]);
    long chunk_hi = atol(argv[6]);
    int threads = atoi(argv[7]);
    uint32_t pa, pb;
    int nd, ns;
    uint32_t dp[MAX_DENSE], sp[MAX_SPARSE];
    if (fscanf(fh, "%u %u", &pa, &pb) != 2) return 3;
    if (fscanf(fh, "%d", &nd) != 1 || nd > MAX_DENSE) return 3;
    for (int i = 0; i < nd; i++) if (fscanf(fh, "%u", &dp[i]) != 1) return 3;
    if (fscanf(fh, "%d", &ns) != 1 || ns > MAX_SPARSE) return 3;
    for (int i = 0; i < ns; i++) if (fscanf(fh, "%u", &sp[i]) != 1) return 3;
    fclose(fh);
    for (int i = 0; i < nd; i++) if (dp[i] <= 64) { fprintf(stderr, "dense prime must exceed 64\n"); return 3; }

    uint64_t M1 = (uint64_t)pa * pb;
    uint8_t *oka = allowed_table(pa), *okb = allowed_table(pb);
    uint32_t *la = malloc(sizeof(uint32_t) * pa), *lb = malloc(sizeof(uint32_t) * pb);
    long na = 0, nb = 0;
    for (uint32_t r = 0; r < pa; r++) if (oka[r]) la[na++] = r;
    for (uint32_t r = 0; r < pb; r++) if (okb[r]) lb[nb++] = r;
    if (chunk_hi > na) chunk_hi = na;
    uint64_t inv_pa_mod_pb = inv_mod(pa % pb, pb);

    uint64_t *dtab[MAX_DENSE];
    uint64_t dinv[MAX_DENSE];
    for (int d = 0; d < nd; d++) {
        uint32_t p = dp[d];
        uint8_t *ok = allowed_table(p);
        uint64_t m1p = M1 % p;
        dinv[d] = inv_mod(m1p, p);
        dtab[d] = malloc(sizeof(uint64_t) * p);
        for (uint32_t o = 0; o < p; o++) {
            uint64_t w = 0;
            for (int i = 0; i < 64; i++) {
                uint64_t u = (o + (uint64_t)i) % p;
                if (ok[(m1p * u) % p]) w |= (1ULL << i);
            }
            dtab[d][o] = w;
        }
        free(ok);
    }
    uint8_t *stab[MAX_SPARSE];
    for (int s = 0; s < ns; s++) stab[s] = allowed_table(sp[s]);

    uint64_t tot_res = 0, tot_bits = 0, tot_dense = 0, tot_surv = 0;
    omp_set_num_threads(threads);
#pragma omp parallel reduction(+:tot_res,tot_bits,tot_dense,tot_surv)
    {
        uint64_t mask[BLOCK_WORDS];
        uint64_t off[MAX_DENSE];
#pragma omp for schedule(dynamic, 1)
        for (long ia = chunk_lo; ia < chunk_hi; ia++) {
            uint64_t ra = la[ia];
            for (long ib = 0; ib < nb; ib++) {
                uint64_t rb = lb[ib];
                uint64_t diff = (rb + pb - (ra % pb)) % pb;
                uint64_t r = ra + (uint64_t)pa * ((diff * inv_pa_mod_pb) % pb);
                if (r > x_hi) continue;
                uint64_t t0 = (x_lo > r) ? (x_lo - r + M1 - 1) / M1 : 0;
                uint64_t t1 = (x_hi - r) / M1;
                if (t1 < t0) continue;
                uint64_t T = t1 - t0 + 1;
                tot_res++;
                tot_bits += T;
                for (int d = 0; d < nd; d++) {
                    uint64_t p = dp[d];
                    off[d] = ((t0 % p) + (r % p) * dinv[d]) % p;
                }
                uint64_t nwords = (T + 63) / 64;
                for (uint64_t wb = 0; wb < nwords; wb += BLOCK_WORDS) {
                    uint64_t cnt = nwords - wb;
                    if (cnt > BLOCK_WORDS) cnt = BLOCK_WORDS;
                    for (uint64_t j = 0; j < cnt; j++) mask[j] = ~0ULL;
                    if (wb + cnt == nwords && (T % 64) != 0) mask[cnt - 1] = (1ULL << (T % 64)) - 1;
                    for (int d = 0; d < nd; d++) {
                        uint64_t p = dp[d];
                        uint64_t o = off[d];
                        const uint64_t *tab = dtab[d];
                        for (uint64_t j = 0; j < cnt; j++) {
                            mask[j] &= tab[o];
                            o += 64;
                            if (o >= p) o -= p;
                        }
                        off[d] = o;
                    }
                    for (uint64_t j = 0; j < cnt; j++) {
                        uint64_t w = mask[j];
                        while (w) {
                            int i = __builtin_ctzll(w);
                            w &= w - 1;
                            tot_dense++;
                            uint64_t t = t0 + (wb + j) * 64 + (uint64_t)i;
                            uint64_t x = r + M1 * t;
                            int pass = 1;
                            for (int s = 0; s < ns; s++) {
                                if (!stab[s][x % sp[s]]) { pass = 0; break; }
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
        }
    }
    printf("STAT k=%d x_lo=%llu x_hi=%llu pa=%u pb=%u na=%ld nb=%ld chunk=%ld..%ld residues=%llu bits=%llu after_dense=%llu survivors=%llu\n",
           k_len, (unsigned long long)x_lo, (unsigned long long)x_hi, pa, pb, na, nb, chunk_lo, chunk_hi,
           (unsigned long long)tot_res, (unsigned long long)tot_bits, (unsigned long long)tot_dense, (unsigned long long)tot_surv);
    printf("DONE\n");
    return 0;
}
