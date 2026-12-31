#include <stdio.h>
#include <stdlib.h>

#define MAXT 256

static int N, T;
static int marks[MAXT + 1];
static int k;
static int larger_of[MAXT + 1];
static long long best_num = -1, best_den = 1;
static int best_marks[MAXT + 1], best_k;
static long long rulers = 0, covering = 0, cores_within = 0;
static long long bound_p = -1, bound_q = 1;
static int bound_strict = 0;

static int is_core(void) {
    static int used[MAXT + 1];
    for (int i = 0; i <= T; i++) used[i] = 0;
    used[0] = 1;
    for (int d = 1; d <= N; d++) {
        used[larger_of[d]] = 1;
        used[larger_of[d] - d] = 1;
    }
    for (int i = 0; i < k; i++) if (!used[marks[i]]) return 0;
    return 1;
}

static void evaluate(void) {
    rulers++;
    long long num = 0, den = 1;
    for (int d = 1; d <= N; d++) {
        if (larger_of[d] < 0) return;
        long long hn = larger_of[d] + 1;
        if (hn * den > num * d) { num = hn; den = d; }
    }
    covering++;
    if (bound_p > 0) {
        int within = bound_strict ? num * bound_q < bound_p * den : num * bound_q <= bound_p * den;
        if (within && is_core()) cores_within++;
    }
    if (best_num < 0 || num * best_den < best_num * den) {
        best_num = num;
        best_den = den;
        best_k = k;
        for (int i = 0; i < k; i++) best_marks[i] = marks[i];
    }
}

static void extend(int from) {
    evaluate();
    for (int x = from; x <= T; x++) {
        int ok = 1;
        for (int i = 0; i < k; i++) {
            if (larger_of[x - marks[i]] >= 0) { ok = 0; break; }
        }
        if (!ok) continue;
        for (int i = 0; i < k; i++) larger_of[x - marks[i]] = x;
        marks[k++] = x;
        extend(x + 1);
        k--;
        for (int i = 0; i < k; i++) larger_of[x - marks[i]] = -1;
    }
}

static long long gcd(long long a, long long b) { while (b) { long long t = a % b; a = b; b = t; } return a; }

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s N T\n", argv[0]); return 1; }
    N = atoi(argv[1]);
    T = atoi(argv[2]);
    if (argc >= 6) {
        bound_p = atoll(argv[3]);
        bound_q = atoll(argv[4]);
        bound_strict = argv[5][0] == 's';
    }
    if (T > MAXT) return 1;
    for (int e = 0; e <= MAXT; e++) larger_of[e] = -1;
    marks[0] = 0;
    k = 1;
    extend(1);
    if (best_num < 0) {
        printf("BRUTE N=%d T=%d no covering ruler in [0,T] rulers=%lld\n", N, T, rulers);
        return 0;
    }
    long long g = gcd(best_num, best_den);
    printf("BRUTE N=%d T=%d min_score=%lld/%lld rulers=%lld covering=%lld cores_within_bound(%lld/%lld,%s)=%lld witness:", N, T,
           best_num / g, best_den / g, rulers, covering, bound_p, bound_q, bound_strict ? "strict" : "nonstrict", cores_within);
    for (int i = 0; i < best_k; i++) printf(" %d", best_marks[i]);
    printf("\n");
    return 0;
}
