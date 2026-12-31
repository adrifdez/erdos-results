#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static const uint64_t P1 = 2305843009213693951ULL;
static const uint64_t P2 = 4611686018427387847ULL;

static uint64_t mulmod(uint64_t a, uint64_t b, uint64_t p) { return (unsigned __int128)a * b % p; }

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: brute2 N setsfile\n"); return 1; }
    int N = atoi(argv[1]);
    mpz_t L, q;
    mpz_init_set_ui(L, 1);
    mpz_init(q);
    for (int x = 1; x <= N; x++) mpz_lcm_ui(L, L, x);
    uint64_t w1[512], w2[512];
    for (int x = 1; x <= N; x++) {
        mpz_divexact_ui(q, L, x);
        w1[x] = mpz_fdiv_ui(q, P1);
        w2[x] = mpz_fdiv_ui(q, P2);
    }
    FILE *f = fopen(argv[2], "r");
    char line[1 << 14];
    int setno = 0;
    while (fgets(line, sizeof line, f)) {
        int el[64], n = 0;
        char *p = line, *e;
        for (;;) {
            long v = strtol(p, &e, 10);
            if (e == p) break;
            p = e;
            el[n++] = (int)v;
        }
        if (!n) continue;
        for (int i = 1; i < n; i++) {
            int v = el[i], j = i;
            while (j > 0 && el[j - 1] > v) { el[j] = el[j - 1]; j--; }
            el[j] = v;
        }
        long long cand = 0, exact = 0;
        int found = 0;
        for (int a = 0; a < n && !found; a++) {
            int m = n - a - 1;
            if (m > 30) { fprintf(stderr, "too big\n"); return 2; }
            uint64_t t1 = w1[el[a]], t2 = w2[el[a]];
            uint64_t s1 = 0, s2 = 0;
            uint64_t gray = 0;
            for (uint64_t c = 1; c < (1ULL << m) && !found; c++) {
                int bit = __builtin_ctzll(c);
                gray ^= 1ULL << bit;
                int x = el[a + 1 + bit];
                if (gray >> bit & 1) {
                    s1 = (s1 + w1[x]) % P1;
                    s2 = (s2 + w2[x]) % P2;
                } else {
                    s1 = (s1 + P1 - w1[x]) % P1;
                    s2 = (s2 + P2 - w2[x]) % P2;
                }
                if (s1 == t1 && s2 == t2) {
                    cand++;
                    mpz_t s, t;
                    mpz_init_set_ui(s, 0);
                    mpz_init(t);
                    for (int i = 0; i < m; i++)
                        if (gray >> i & 1) { mpz_divexact_ui(t, L, el[a + 1 + i]); mpz_add(s, s, t); }
                    mpz_divexact_ui(t, L, el[a]);
                    if (mpz_cmp(s, t) == 0) { exact++; found = 1; }
                    mpz_clears(s, t, NULL);
                }
            }
        }
        (void)mulmod;
        printf("%d %s\n", setno, found ? "NOTFREE" : "FREE");
        setno++;
    }
    return 0;
}
