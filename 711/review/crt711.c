#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

typedef unsigned __int128 u128;
typedef unsigned long long u64;

#define MAXM 40
#define MAXT 128

typedef struct {
    int posOf[MAXM];
    signed char modAt[MAXT];
    u128 freeMask;
} State;

static int n, t, broken, maxfree = 99, quick = 2;
static int nb, nf, nm;
static int K[MAXM];
static u64 lamPrime, lamFull;
static u128 fullmask;
static u128 resmask[MAXM][MAXM];
static u128 adj[MAXM];
static u128 crtE0, crtE[MAXM];
static u64 deficientCount, exactAugments, exactPairs, baseDeficient, quickPairs;
static FILE *outf;
static int offs[MAXM];
static u64 curA;

static inline int ctz128(u128 x) {
    u64 lo = (u64)x;
    if (lo) return __builtin_ctzll(lo);
    return 64 + __builtin_ctzll((u64)(x >> 64));
}

static inline int pop128(u128 x) {
    return __builtin_popcountll((u64)x) + __builtin_popcountll((u64)(x >> 64));
}

static inline u128 bit(int y) { return (u128)1 << y; }

static u64 gcdu(u64 a, u64 b) { while (b) { u64 r = a % b; a = b; b = r; } return a; }

static long long inv_mod(long long a, long long m) {
    long long b = a % m;
    if (b < 0) b += m;
    long long old_r = b, r = m, old_s = 1, s = 0;
    while (r) {
        long long q = old_r / r, tmp;
        tmp = old_r - q * r; old_r = r; r = tmp;
        tmp = old_s - q * s; old_s = s; s = tmp;
    }
    if (old_r != 1) { fprintf(stderr, "no inverse\n"); exit(2); }
    long long res = old_s % m;
    if (res < 0) res += m;
    return res;
}

static int is_prime(int p) {
    if (p < 2) return 0;
    for (int d = 2; d * d <= p; d++) if (p % d == 0) return 0;
    return 1;
}

static int dfs(State *s, int v, u128 *vis) {
    u128 c = adj[v] & ~*vis;
    u128 fr = c & s->freeMask;
    if (fr) {
        int y = ctz128(fr);
        s->modAt[y] = (signed char)v;
        s->posOf[v] = y;
        s->freeMask &= ~bit(y);
        return 1;
    }
    while (c) {
        int y = ctz128(c);
        c &= c - 1;
        *vis |= bit(y);
        int w = s->modAt[y];
        if (dfs(s, w, vis)) {
            s->modAt[y] = (signed char)v;
            s->posOf[v] = y;
            return 1;
        }
        c &= ~*vis;
    }
    return 0;
}

static u128 freeable(const State *s) {
    u128 R = s->freeMask;
    u128 matched = fullmask & ~s->freeMask;
    int changed = 1;
    while (changed) {
        changed = 0;
        u128 c = matched & ~R;
        while (c) {
            int y = ctz128(c);
            c &= c - 1;
            if (adj[(int)s->modAt[y]] & R) { R |= bit(y); changed = 1; }
        }
    }
    return R;
}

static u64 reconstruct(void) {
    u128 a = ((u128)curA * crtE0) % lamFull;
    for (int L = 0; L < nf; L++) {
        int p = K[nb + L];
        u64 r = (u64)((p - offs[L]) % p);
        a = (a + ((u128)r * crtE[L]) % lamFull) % lamFull;
    }
    return (u64)a;
}

static void emit_all_from(int L) {
    if (!outf) return;
    if (L == nf) { fprintf(outf, "%llu\n", (unsigned long long)reconstruct()); return; }
    int p = K[nb + L];
    for (int o = 0; o < p; o++) { offs[L] = o; emit_all_from(L + 1); }
}

static u64 prod_from(int L) {
    u64 r = 1;
    for (int i = L; i < nf; i++) r *= (u64)K[nb + i];
    return r;
}

static void pair_analysis(State *s, int L) {
    int i1 = nb + L, i2 = nb + L + 1;
    int q1 = K[i1], q2 = K[i2];
    u128 F = s->freeMask;
    u128 R = freeable(s);
    u128 f1[MAXM], f2[MAXM];
    int ad1[MAXM], ad2[MAXM], pc1[MAXM];
    u64 bad1 = 0, bad2 = 0;
    for (int o = 0; o < q1; o++) {
        u128 N = resmask[q1][o];
        ad1[o] = broken == 2 ? (N & F) != 0 : (N & R) != 0;
        f1[o] = N & F;
        pc1[o] = pop128(f1[o]);
        if (!ad1[o]) bad1++;
    }
    for (int o = 0; o < q2; o++) {
        u128 N = resmask[q2][o];
        ad2[o] = broken == 2 ? (N & F) != 0 : (N & R) != 0;
        f2[o] = N & F;
        if (!ad2[o]) bad2++;
    }
    deficientCount += bad1 * (u64)q2 + bad2 * (u64)q1 - bad1 * bad2;
    if (outf && (bad1 || bad2)) {
        for (int o1 = 0; o1 < q1; o1++)
            for (int o2 = 0; o2 < q2; o2++)
                if (!ad1[o1] || !ad2[o2]) { offs[L] = o1; offs[L + 1] = o2; emit_all_from(L + 2); }
    }
    if (broken == 1) return;
    int np1[MAXM], np2[MAXM];
    signed char pp1[MAXM][4], pp2[MAXM][4];
    u128 pd1[MAXM][4], pd2[MAXM][4];
    if (quick) {
        u128 matched = fullmask & ~F;
        for (int o = 0; o < q1; o++) {
            np1[o] = 0;
            u128 c = resmask[q1][o] & matched;
            while (c) {
                int y = ctz128(c);
                c &= c - 1;
                u128 d = adj[(int)s->modAt[y]] & F;
                if (d && np1[o] < 4) { pp1[o][np1[o]] = (signed char)y; pd1[o][np1[o]] = d; np1[o]++; }
            }
        }
        for (int o = 0; o < q2; o++) {
            np2[o] = 0;
            u128 c = resmask[q2][o] & matched;
            while (c) {
                int y = ctz128(c);
                c &= c - 1;
                u128 d = adj[(int)s->modAt[y]] & F;
                if (d && np2[o] < 4) { pp2[o][np2[o]] = (signed char)y; pd2[o][np2[o]] = d; np2[o]++; }
            }
        }
    }
    if (quick == 2) {
        u128 U1[MAXM], U2[MAXM];
        int pc2[MAXM], E2[MAXM], nE2 = 0, S2[MAXM], nS2 = 0;
        for (int o = 0; o < q1; o++) { U1[o] = 0; for (int k = 0; k < np1[o]; k++) U1[o] |= pd1[o][k]; }
        for (int o = 0; o < q2; o++) {
            U2[o] = 0;
            for (int k = 0; k < np2[o]; k++) U2[o] |= pd2[o][k];
            pc2[o] = pop128(f2[o]);
            if (!ad2[o]) continue;
            if (pc2[o] == 0) E2[nE2++] = o;
            else if (pc2[o] == 1) S2[nS2++] = o;
        }
        for (int o1 = 0; o1 < q1; o1++) {
            if (!ad1[o1] || pc1[o1] > 1) continue;
            int list[2 * MAXM], nl = 0, cand[2 * MAXM], nc = 0;
            for (int k = 0; k < nE2; k++) list[nl++] = E2[k];
            if (pc1[o1] == 0) {
                for (int k = 0; k < nS2; k++) list[nl++] = S2[k];
            } else {
                int x = ctz128(f1[o1]);
                int o2 = x % q2;
                if (ad2[o2] && pc2[o2] == 1 && f2[o2] == f1[o1]) list[nl++] = o2;
            }
            for (int k = 0; k < nl; k++) {
                int o2 = list[k];
                int good = 0;
                quickPairs++;
                if (f1[o1] && (U2[o2] & ~(broken == 3 ? 0 : f1[o1]))) good = 1;
                if (!good && f2[o2] && (U1[o1] & ~(broken == 3 ? 0 : f2[o2]))) good = 1;
                for (int k1 = 0; k1 < np1[o1] && !good; k1++)
                    for (int k2 = 0; k2 < np2[o2] && !good; k2++)
                        if ((broken == 4 || pp1[o1][k1] != pp2[o2][k2]) && pop128(pd1[o1][k1] | pd2[o2][k2]) >= 2) good = 1;
                if (!good) cand[nc++] = o2;
            }
            if (!nc) continue;
            State s2 = *s;
            adj[i1] = resmask[q1][o1];
            u128 vis = 0;
            exactAugments++;
            if (!dfs(&s2, i1, &vis)) { fprintf(stderr, "inconsistent augment\n"); exit(3); }
            u128 R2 = freeable(&s2);
            for (int c = 0; c < nc; c++) {
                int o2 = cand[c];
                exactPairs++;
                if ((resmask[q2][o2] & R2) == 0) {
                    deficientCount++;
                    if (outf) { offs[L] = o1; offs[L + 1] = o2; emit_all_from(L + 2); }
                }
            }
        }
        return;
    }
    for (int o1 = 0; o1 < q1; o1++) {
        if (!ad1[o1] || pc1[o1] > 1) continue;
        int cand[MAXM], nc = 0;
        for (int o2 = 0; o2 < q2; o2++) {
            if (!ad2[o2]) continue;
            if (pop128(f1[o1] | f2[o2]) > 1) continue;
            if (quick) {
                int good = 0;
                if (f1[o1]) {
                    u128 avoid = broken == 3 ? 0 : f1[o1];
                    for (int k = 0; k < np2[o2] && !good; k++) if (pd2[o2][k] & ~avoid) good = 1;
                }
                if (!good && f2[o2]) {
                    u128 avoid = broken == 3 ? 0 : f2[o2];
                    for (int k = 0; k < np1[o1] && !good; k++) if (pd1[o1][k] & ~avoid) good = 1;
                }
                for (int k1 = 0; k1 < np1[o1] && !good; k1++)
                    for (int k2 = 0; k2 < np2[o2] && !good; k2++)
                        if ((broken == 4 || pp1[o1][k1] != pp2[o2][k2]) && pop128(pd1[o1][k1] | pd2[o2][k2]) >= 2) good = 1;
                quickPairs++;
                if (good) continue;
            }
            cand[nc++] = o2;
        }
        if (!nc) continue;
        State s2 = *s;
        adj[i1] = resmask[q1][o1];
        u128 vis = 0;
        exactAugments++;
        if (!dfs(&s2, i1, &vis)) { fprintf(stderr, "inconsistent augment\n"); exit(3); }
        u128 R2 = freeable(&s2);
        for (int c = 0; c < nc; c++) {
            int o2 = cand[c];
            exactPairs++;
            if ((resmask[q2][o2] & R2) == 0) {
                deficientCount++;
                if (outf) { offs[L] = o1; offs[L + 1] = o2; emit_all_from(L + 2); }
            }
        }
    }
}

static void recurse(State *s, int L) {
    int rem = nf - L;
    if (rem == 0) return;
    if (rem == 1) {
        int i1 = nb + L, q1 = K[i1];
        u128 R = broken == 2 ? s->freeMask : freeable(s);
        for (int o = 0; o < q1; o++) {
            if ((resmask[q1][o] & R) == 0) {
                deficientCount++;
                if (outf) { offs[L] = o; emit_all_from(L + 1); }
            }
        }
        return;
    }
    if (rem == 2) { pair_analysis(s, L); return; }
    int i1 = nb + L, q1 = K[i1];
    int haveR = 0;
    u128 R = 0;
    for (int o = 0; o < q1; o++) {
        u128 N = resmask[q1][o];
        offs[L] = o;
        adj[i1] = N;
        State s2 = *s;
        if (N & s->freeMask) {
            int y = ctz128(N & s->freeMask);
            s2.modAt[y] = (signed char)i1;
            s2.posOf[i1] = y;
            s2.freeMask &= ~bit(y);
        } else {
            if (!haveR) { R = broken == 2 ? s->freeMask : freeable(s); haveR = 1; }
            if (!(N & R)) {
                deficientCount += prod_from(L + 1);
                emit_all_from(L + 1);
                continue;
            }
            u128 vis = 0;
            if (!dfs(&s2, i1, &vis)) { fprintf(stderr, "inconsistent augment 2\n"); exit(3); }
        }
        recurse(&s2, L + 1);
    }
}

int main(int argc, char **argv) {
    if (argc < 5) {
        fprintf(stderr, "usage: crt711 n t lo hi [-b broken] [-o file] [-f maxfree]\n");
        return 1;
    }
    n = atoi(argv[1]);
    t = atoi(argv[2]);
    u64 lo = strtoull(argv[3], 0, 10), hi = strtoull(argv[4], 0, 10);
    const char *outname = 0;
    for (int i = 5; i < argc; i++) {
        if (!strcmp(argv[i], "-b")) broken = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-o")) outname = argv[++i];
        else if (!strcmp(argv[i], "-f")) maxfree = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-q")) quick = atoi(argv[++i]);
    }
    if (t < 1 || t > MAXT || n < 1 || n >= MAXM) { fprintf(stderr, "bad n/t\n"); return 1; }
    int freeList[MAXM], nfl = 0;
    for (int p = n; p >= 2; p--) if (is_prime(p) && 2 * p > n && nfl < maxfree) freeList[nfl++] = p;
    int isFree[MAXM] = {0};
    for (int i = 0; i < nfl; i++) isFree[freeList[i]] = 1;
    nb = 0;
    for (int k = n; k >= 1; k--) if (!isFree[k]) K[nb++] = k;
    nf = nfl;
    for (int i = 0; i < nf; i++) K[nb + i] = freeList[nf - 1 - i];
    nm = nb + nf;
    lamPrime = 1;
    for (int i = 0; i < nb; i++) lamPrime = lamPrime / gcdu(lamPrime, (u64)K[i]) * (u64)K[i];
    lamFull = lamPrime;
    for (int i = 0; i < nf; i++) lamFull *= (u64)K[nb + i];
    if (hi > lamPrime) hi = lamPrime;
    fullmask = (t == 128) ? ~(u128)0 : (bit(t) - 1);
    for (int k = 1; k <= n; k++)
        for (int j0 = 0; j0 < k; j0++) {
            u128 m = 0;
            for (int j = j0; j < t; j += k) m |= bit(j);
            resmask[k][j0] = m;
        }
    {
        u64 M = lamFull / lamPrime;
        long long iv = inv_mod((long long)(M % lamPrime), (long long)lamPrime);
        crtE0 = ((u128)M * (u128)iv) % lamFull;
        for (int L = 0; L < nf; L++) {
            u64 p = (u64)K[nb + L];
            u64 Mp = lamFull / p;
            long long ivp = inv_mod((long long)(Mp % p), (long long)p);
            crtE[L] = ((u128)Mp * (u128)ivp) % lamFull;
        }
    }
    if (outname) { outf = fopen(outname, "w"); if (!outf) { perror("open"); return 1; } }
    struct timespec ts0, ts1;
    clock_gettime(CLOCK_MONOTONIC, &ts0);
    for (u64 ap = lo; ap < hi; ap++) {
        curA = ap;
        State s;
        memset(s.modAt, -1, sizeof s.modAt);
        for (int i = 0; i < nm; i++) s.posOf[i] = -1;
        s.freeMask = fullmask;
        int ok = 1;
        for (int i = 0; i < nb; i++) {
            int k = K[i];
            int j0 = (int)((k - (int)(ap % (u64)k)) % k);
            adj[i] = resmask[k][j0];
        }
        for (int i = 0; i < nb && ok; i++) {
            u128 vis = 0;
            if (!dfs(&s, i, &vis)) ok = 0;
        }
        if (!ok) {
            baseDeficient++;
            deficientCount += prod_from(0);
            emit_all_from(0);
            continue;
        }
        recurse(&s, 0);
    }
    clock_gettime(CLOCK_MONOTONIC, &ts1);
    double el = (ts1.tv_sec - ts0.tv_sec) + 1e-9 * (ts1.tv_nsec - ts0.tv_nsec);
    if (outf) fclose(outf);
    printf("n=%d t=%d lamPrime=%llu lamFull=%llu free=", n, t, (unsigned long long)lamPrime, (unsigned long long)lamFull);
    for (int i = 0; i < nf; i++) printf("%d%s", K[nb + i], i + 1 < nf ? "," : "");
    printf(" lo=%llu hi=%llu deficient=%llu baseDeficient=%llu exactAugments=%llu exactPairs=%llu quickPairs=%llu quick=%d broken=%d secs=%.3f\n",
           (unsigned long long)lo, (unsigned long long)hi, (unsigned long long)deficientCount,
           (unsigned long long)baseDeficient, (unsigned long long)exactAugments, (unsigned long long)exactPairs,
           (unsigned long long)quickPairs, quick, broken, el);
    return 0;
}
