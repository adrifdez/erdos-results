#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define MAXN 400
#define MAXG 24

static int N, SMOOTH;
static int gpf_of[MAXN + 1];
static int is_prime[MAXN + 1];
static mpz_t L, Ls_z, D, Lx[MAXN + 1];
static unsigned long Ls_ul;

typedef struct {
    int prime;
    unsigned long ppow;
    int m;
    int elems[MAXG];
    mpz_t *sub;
} Group;

static Group groups[MAXN];
static int ngroups;
static mpz_t rem[MAXN + 1];
static mpz_t accs[MAXN + 2];
static int chosen_mask[MAXN + 1];
static long long nodes, leaves;
static uint64_t *reach;
static uint8_t *first_item;
static unsigned long maxk;
static int smooth_list[MAXN + 1], nsmooth;
static unsigned long smooth_w[MAXN + 1];
static int relation[MAXN + 1], nrel;

static void setup(void) {
    for (int i = 0; i <= N; i++) is_prime[i] = (i >= 2);
    for (int i = 2; i <= N; i++)
        if (is_prime[i])
            for (int j = 2 * i; j <= N; j += i) is_prime[j] = 0;
    gpf_of[1] = 1;
    for (int x = 2; x <= N; x++) {
        int g = 1;
        for (int p = 2; p <= x; p++)
            if (is_prime[p] && x % p == 0) g = p;
        gpf_of[x] = g;
    }
    mpz_init_set_ui(L, 1);
    for (int x = 1; x <= N; x++) mpz_lcm_ui(L, L, x);
    mpz_init_set_ui(Ls_z, 1);
    for (int x = 1; x <= N; x++)
        if (gpf_of[x] <= SMOOTH) mpz_lcm_ui(Ls_z, Ls_z, x);
    if (!mpz_fits_ulong_p(Ls_z)) { fprintf(stderr, "Ls too big\n"); exit(2); }
    Ls_ul = mpz_get_ui(Ls_z);
    mpz_init(D);
    mpz_divexact(D, L, Ls_z);
    for (int x = 1; x <= N; x++) {
        mpz_init(Lx[x]);
        mpz_divexact_ui(Lx[x], L, x);
    }
    for (int i = 0; i <= N + 1; i++) { mpz_init(accs[i]); }
    for (int i = 0; i <= N; i++) mpz_init(rem[i]);
}

static void build_dp(void) {
    size_t nw = maxk / 64 + 1;
    reach = calloc(nw, sizeof(uint64_t));
    first_item = malloc(maxk + 1);
    memset(first_item, 0xff, maxk + 1);
    reach[0] = 1;
    first_item[0] = 0xfe;
    for (int i = 0; i < nsmooth; i++) {
        unsigned long w = smooth_w[i];
        if (w > maxk) continue;
        size_t ws = w / 64;
        int wb = w % 64;
        for (size_t j = nw; j-- > ws;) {
            uint64_t sh = reach[j - ws] << wb;
            if (wb && j - ws >= 1) sh |= reach[j - ws - 1] >> (64 - wb);
            uint64_t nb = sh & ~reach[j];
            if (nb) {
                reach[j] |= nb;
                while (nb) {
                    int b = __builtin_ctzll(nb);
                    nb &= nb - 1;
                    unsigned long k = j * 64 + b;
                    if (k <= maxk) first_item[k] = (uint8_t)i;
                }
            }
        }
    }
    size_t lastbits = (maxk + 1) % 64;
    if (lastbits) reach[nw - 1] &= (1ULL << lastbits) - 1;
}

static int leaf_check(mpz_t acc) {
    leaves++;
    static mpz_t q;
    static int init = 0;
    if (!init) { mpz_init(q); init = 1; }
    if (!mpz_divisible_p(acc, D)) { fprintf(stderr, "internal: leaf not divisible\n"); exit(3); }
    mpz_divexact(q, acc, D);
    if (mpz_sgn(q) < 0 || mpz_cmp_ui(q, maxk) > 0) return 0;
    unsigned long k = mpz_get_ui(q);
    if (!((reach[k / 64] >> (k % 64)) & 1)) return 0;
    nrel = 0;
    for (int g = 0; g < ngroups; g++)
        for (int j = 0; j < groups[g].m; j++)
            if (chosen_mask[g] >> j & 1) relation[nrel++] = groups[g].elems[j];
    while (k) {
        int i = first_item[k];
        if (i >= nsmooth) { fprintf(stderr, "internal: reconstruct\n"); exit(3); }
        relation[nrel++] = smooth_list[i];
        k -= smooth_w[i];
        if (k && first_item[k] >= i) { fprintf(stderr, "internal: order\n"); exit(3); }
    }
    return 1;
}

static int dfs(int g) {
    nodes++;
    if (g == ngroups) return leaf_check(accs[g]);
    Group *G = &groups[g];
    int lim = 1 << G->m;
    for (int mask = 0; mask < lim; mask++) {
        mpz_sub(accs[g + 1], accs[g], G->sub[mask]);
        if (mpz_sgn(accs[g + 1]) < 0) continue;
        if (mpz_cmp(accs[g + 1], rem[g + 1]) > 0) continue;
        if (!mpz_divisible_ui_p(accs[g + 1], G->ppow)) continue;
        chosen_mask[g] = mask;
        if (dfs(g + 1)) return 1;
    }
    return 0;
}

static int find_relation_with_min(const int *inA, int a) {
    ngroups = 0;
    nsmooth = 0;
    for (int P = N; P > SMOOTH; P--) {
        if (!is_prime[P]) continue;
        Group *G = &groups[ngroups];
        G->prime = P;
        unsigned long pp = P;
        while (pp * P <= (unsigned long)N) pp *= P;
        G->ppow = pp;
        G->m = 0;
        for (int x = a + 1; x <= N; x++)
            if (inA[x] && gpf_of[x] == P) {
                if (G->m >= MAXG) { fprintf(stderr, "group too big\n"); exit(2); }
                G->elems[G->m++] = x;
            }
        int lim = 1 << G->m;
        G->sub = malloc(sizeof(mpz_t) * lim);
        mpz_init_set_ui(G->sub[0], 0);
        for (int mask = 1; mask < lim; mask++) {
            int low = __builtin_ctz(mask);
            mpz_init(G->sub[mask]);
            mpz_add(G->sub[mask], G->sub[mask & (mask - 1)], Lx[G->elems[low]]);
        }
        ngroups++;
    }
    for (int x = a + 1; x <= N; x++)
        if (inA[x] && gpf_of[x] <= SMOOTH) {
            smooth_list[nsmooth] = x;
            smooth_w[nsmooth] = Ls_ul / x;
            nsmooth++;
        }
    if (nsmooth > 250) { fprintf(stderr, "too many smooth\n"); exit(2); }
    mpz_set_ui(rem[ngroups], 0);
    for (int i = 0; i < nsmooth; i++) mpz_add(rem[ngroups], rem[ngroups], Lx[smooth_list[i]]);
    for (int g = ngroups - 1; g >= 0; g--)
        mpz_add(rem[g], rem[g + 1], groups[g].sub[(1 << groups[g].m) - 1]);
    maxk = Ls_ul / a;
    build_dp();
    mpz_set(accs[0], Lx[a]);
    int r = 0;
    if (mpz_cmp(accs[0], rem[0]) <= 0) r = dfs(0);
    for (int g = 0; g < ngroups; g++) {
        for (int mask = 0; mask < (1 << groups[g].m); mask++) mpz_clear(groups[g].sub[mask]);
        free(groups[g].sub);
    }
    free(reach);
    free(first_item);
    return r;
}

static int verify_relation(int a) {
    mpz_t s;
    mpz_init_set_ui(s, 0);
    for (int i = 0; i < nrel; i++) mpz_add(s, s, Lx[relation[i]]);
    int ok = mpz_cmp(s, Lx[a]) == 0;
    int seen[MAXN + 1] = {0};
    for (int i = 0; i < nrel; i++) {
        if (seen[relation[i]] || relation[i] <= a) ok = 0;
        seen[relation[i]] = 1;
    }
    mpz_clear(s);
    return ok && nrel >= 2;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: free N smooth setsfile [each]\n");
        return 1;
    }
    N = atoi(argv[1]);
    SMOOTH = atoi(argv[2]);
    int each = argc > 4 && !strcmp(argv[4], "each");
    setup();
    FILE *f = fopen(argv[3], "r");
    if (!f) { perror("open"); return 1; }
    char line[1 << 16];
    int setno = 0;
    while (fgets(line, sizeof line, f)) {
        int inA[MAXN + 1] = {0};
        int cnt = 0;
        char *p = line;
        int bad = 0;
        while (*p) {
            while (*p == ' ' || *p == '\t' || *p == ',' || *p == '\n' || *p == '\r') p++;
            if (!*p) break;
            char *e;
            long v = strtol(p, &e, 10);
            if (e == p) { bad = 1; break; }
            if (v < 1 || v > N || inA[v]) { bad = 1; break; }
            inA[v] = 1;
            cnt++;
            p = e;
        }
        if (bad) { printf("SET %d INVALID\n", setno++); continue; }
        if (cnt == 0) continue;
        clock_t t0 = clock();
        long long tn = 0, tl = 0;
        int nfound = 0;
        for (int a = 1; a <= N; a++) {
            if (!inA[a]) continue;
            nodes = leaves = 0;
            int r = find_relation_with_min(inA, a);
            tn += nodes;
            tl += leaves;
            if (r) {
                if (!verify_relation(a)) { fprintf(stderr, "internal: bad relation\n"); exit(3); }
                nfound++;
                printf("REL %d %d", setno, a);
                for (int i = 0; i < nrel; i++) printf(" %d", relation[i]);
                printf("\n");
                if (!each) break;
            }
        }
        double secs = (double)(clock() - t0) / CLOCKS_PER_SEC;
        printf("SET %d size %d %s nodes %lld leaves %lld secs %.3f\n", setno, cnt,
               nfound ? "NOTFREE" : "FREE", tn, tl, secs);
        fflush(stdout);
        setno++;
    }
    return 0;
}
