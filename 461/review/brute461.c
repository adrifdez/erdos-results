#include <stdio.h>
#include <stdlib.h>

#define MAX_T 64

static int is_prime(int value) {
    if (value < 2) return 0;
    for (int d = 2; d * d <= value; d++)
        if (value % d == 0) return 0;
    return 1;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s t [limit]\n", argv[0]);
        return 1;
    }
    int t = atoi(argv[1]);
    int primes[MAX_T];
    int prime_count = 0;
    unsigned long long period = 1;
    for (int p = 2; p < t; p++) {
        if (!is_prime(p)) continue;
        primes[prime_count++] = p;
        unsigned long long power = (unsigned long long)p;
        while (power < (unsigned long long)t) power *= (unsigned long long)p;
        period *= power;
    }
    unsigned long long limit = period;
    if (argc > 2) limit = strtoull(argv[2], NULL, 10);
    unsigned long long window[MAX_T];
    for (int j = 0; j < t; j++) {
        unsigned long long m = (unsigned long long)j + 1;
        unsigned long long part = 1;
        for (int k = 0; k < prime_count; k++)
            while (m % (unsigned long long)primes[k] == 0) {
                m /= (unsigned long long)primes[k];
                part *= (unsigned long long)primes[k];
            }
        window[j] = part;
    }
    int best = 1 << 30;
    unsigned long long best_n = 0;
    unsigned long long best_count = 0;
    for (unsigned long long n = 0; n < limit; n++) {
        int distinct = 0;
        for (int j = 0; j < t; j++) {
            int seen = 0;
            for (int k = 0; k < j; k++)
                if (window[k] == window[j]) {
                    seen = 1;
                    break;
                }
            if (!seen) distinct++;
        }
        if (distinct < best) {
            best = distinct;
            best_n = n;
            best_count = 0;
        }
        if (distinct == best) best_count++;
        unsigned long long m = n + (unsigned long long)t + 1;
        unsigned long long part = 1;
        for (int k = 0; k < prime_count; k++)
            while (m % (unsigned long long)primes[k] == 0) {
                m /= (unsigned long long)primes[k];
                part *= (unsigned long long)primes[k];
            }
        for (int j = 0; j + 1 < t; j++) window[j] = window[j + 1];
        window[t - 1] = part;
    }
    printf("BRUTE t=%d period=%llu limit=%llu min_f=%d first_n=%llu count_at_min=%llu\n", t, period, limit, best, best_n,
           best_count);
    return 0;
}
