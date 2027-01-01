#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <gmp.h>
#include <omp.h>

typedef unsigned __int128 u128;

static uint64_t n_lo[3];
static uint64_t width;
static mpz_t z_lo, z_hi;

static inline uint64_t divq(uint64_t hi, uint64_t lo, uint64_t d, uint64_t *rem) {
    uint64_t q, r;
    __asm__("divq %4" : "=a"(q), "=d"(r) : "a"(lo), "d"(hi), "rm"(d));
    *rem = r;
    return q;
}

static void to_limbs(const mpz_t z, uint64_t out[3]) {
    mpz_t t;
    mpz_init_set(t, z);
    for (int i = 0; i < 3; i++) {
        out[i] = mpz_get_ui(t);
        mpz_fdiv_q_2exp(t, t, 64);
    }
    if (mpz_sgn(t) != 0) {
        fprintf(stderr, "value exceeds 192 bits\n");
        exit(2);
    }
    mpz_clear(t);
}

static int slow_hits(uint64_t l, uint64_t *xs, int maxh) {
    mpz_t a, b, s, t;
    mpz_inits(a, b, s, t, NULL);
    mpz_cdiv_q_ui(a, z_lo, l);
    mpz_fdiv_q_ui(b, z_hi, l);
    mpz_sqrt(s, b);
    int h = 0;
    for (;;) {
        mpz_mul(t, s, s);
        if (mpz_cmp(t, a) < 0) break;
        if (h < maxh) {
            if (!mpz_fits_ulong_p(s)) { fprintf(stderr, "X too large\n"); exit(2); }
            xs[h] = mpz_get_ui(s);
        }
        h++;
        mpz_sub_ui(s, s, 1);
    }
    mpz_clears(a, b, s, t, NULL);
    return h;
}

static inline int fast_hits(uint64_t l, uint64_t *xs, int maxh, int *slow) {
    uint64_t r, q2, q1, q0, rlo;
    q2 = n_lo[2] / l;
    r = n_lo[2] % l;
    q1 = divq(r, n_lo[1], l, &r);
    q0 = divq(r, n_lo[0], l, &rlo);
    if (q2 != 0 || q1 >= (1ULL << 62) || l < 2) {
        *slow = 1;
        return slow_hits(l, xs, maxh);
    }
    u128 qlo = ((u128)q1 << 64) | q0;
    u128 A = qlo + (rlo != 0);
    u128 sum = (u128)rlo + width;
    uint64_t rr;
    uint64_t add = divq((uint64_t)(sum >> 64), (uint64_t)sum, l, &rr);
    u128 B = qlo + add;
    uint64_t s = (uint64_t)sqrtl((long double)B);
    while ((u128)s * s > B) s--;
    while ((u128)(s + 1) * (s + 1) <= B) s++;
    int h = 0;
    while ((u128)s * s >= A) {
        if (h < maxh) xs[h] = s;
        h++;
        s--;
    }
    return h;
}

int main(int argc, char **argv) {
    if (argc != 8) {
        fprintf(stderr, "usage: lloop1 N_lo N_hi r0 e l_a l_b threads\n");
        return 1;
    }
    mpz_init_set_str(z_lo, argv[1], 10);
    mpz_init_set_str(z_hi, argv[2], 10);
    uint64_t r0 = strtoull(argv[3], NULL, 10);
    int e = atoi(argv[4]);
    uint64_t la = strtoull(argv[5], NULL, 10);
    uint64_t lb = strtoull(argv[6], NULL, 10);
    int threads = atoi(argv[7]);
    mpz_t w;
    mpz_init(w);
    mpz_sub(w, z_hi, z_lo);
    if (mpz_sgn(w) < 0 || mpz_sizeinbase(w, 2) > 62) { fprintf(stderr, "bad width\n"); return 2; }
    width = mpz_get_ui(w);
    to_limbs(z_lo, n_lo);
    uint64_t mod = 1ULL << e;
    uint64_t first = la + ((r0 % mod) + mod - (la % mod)) % mod;
    if (first > lb) {
        printf("STAT tested=0\nDONE\n");
        return 0;
    }
    uint64_t count = (lb - first) / mod + 1;
    uint64_t last = first + (count - 1) * mod;
    uint64_t tested = 0, hits = 0, slow_count = 0;
    omp_set_num_threads(threads);
#pragma omp parallel for schedule(dynamic, 1048576) reduction(+:tested,hits,slow_count)
    for (uint64_t i = 0; i < count; i++) {
        uint64_t l = first + i * mod;
        uint64_t xs[8];
        int slow = 0;
        int h = fast_hits(l, xs, 8, &slow);
        tested++;
        slow_count += (uint64_t)slow;
        if (h) {
            hits += (uint64_t)h;
#pragma omp critical
            {
                for (int j = 0; j < h && j < 8; j++) printf("H %llu %llu\n", (unsigned long long)l, (unsigned long long)xs[j]);
                if (h > 8) printf("OVERFLOW %llu %d\n", (unsigned long long)l, h);
                fflush(stdout);
            }
        }
    }
    printf("STAT r0=%llu e=%d first=%llu last=%llu tested=%llu hits=%llu slow=%llu\n",
           (unsigned long long)r0, e, (unsigned long long)first, (unsigned long long)last,
           (unsigned long long)tested, (unsigned long long)hits, (unsigned long long)slow_count);
    printf("DONE\n");
    return 0;
}
