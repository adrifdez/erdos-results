#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <gmp.h>
#include <mutex>
#include <string>
#include <sys/resource.h>
#include <thread>
#include <vector>

typedef unsigned __int128 u128;
typedef uint64_t u64;

static const int MAXN = 128;
static const int MAXP = 32;
static const int ROOTP = 4;
static const int ROOTR = 7;

static inline int popc(u128 x) { return __builtin_popcountll((u64)x) + __builtin_popcountll((u64)(x >> 64)); }

static void die(const char* msg) {
    fprintf(stderr, "fatal: %s\n", msg);
    exit(2);
}

struct Big {
    u64 w[4];
};

static Big big_zero() {
    Big b;
    memset(&b, 0, sizeof b);
    return b;
}

static Big big_one() {
    Big b = big_zero();
    b.w[0] = 1;
    return b;
}

static Big big_add(const Big& a, const Big& b) {
    Big r;
    u128 carry = 0;
    for (int i = 0; i < 4; ++i) {
        carry += (u128)a.w[i] + b.w[i];
        r.w[i] = (u64)carry;
        carry >>= 64;
    }
    if (carry) die("overflow in addition");
    return r;
}

static Big big_sub(const Big& a, const Big& b) {
    Big r;
    u64 borrow = 0;
    for (int i = 0; i < 4; ++i) {
        u128 t = (u128)a.w[i] - b.w[i] - borrow;
        r.w[i] = (u64)t;
        borrow = (t >> 64) ? 1 : 0;
    }
    if (borrow) die("negative subtraction");
    return r;
}

static int big_cmp(const Big& a, const Big& b) {
    for (int i = 3; i >= 0; --i) {
        if (a.w[i] != b.w[i]) return a.w[i] < b.w[i] ? -1 : 1;
    }
    return 0;
}

static Big big_mul_small(const Big& a, u64 v) {
    Big r;
    u128 carry = 0;
    for (int i = 0; i < 4; ++i) {
        carry += (u128)a.w[i] * v;
        r.w[i] = (u64)carry;
        carry >>= 64;
    }
    if (carry) die("overflow in multiplication");
    return r;
}

static void big_to_mpz(mpz_t z, const Big& b) { mpz_import(z, 4, -1, sizeof(u64), 0, 0, b.w); }

static Big mpz_to_big(const mpz_t z) {
    if (mpz_sgn(z) < 0) die("negative value");
    if (mpz_sizeinbase(z, 2) > 255) die("value too large");
    Big b = big_zero();
    size_t count = 0;
    mpz_export(b.w, &count, -1, sizeof(u64), 0, 0, z);
    return b;
}

struct Instance {
    int N;
    int np;
    int prime[MAXP];
    u128 full;
    u128 mask[MAXP][MAXN];
    Big primorial;
    Big weight[MAXP];
    Big total;
    Big suffix[MAXP + 1];
    uint8_t md[MAXN][MAXP];
    uint8_t cnt0[MAXP][MAXN];
    uint8_t hist0[MAXP][MAXN + 2];
    uint8_t mirror0[MAXP][MAXN];
    int cap0[MAXP];
    int rootPrimes;
    uint8_t rootCnt[ROOTP][ROOTR][MAXP][MAXN];
    uint8_t rootHist[ROOTP][ROOTR][MAXP][MAXN + 2];
    int rootCap[ROOTP][ROOTR][MAXP];

    void build(int n) {
        if (n < 2 || n > MAXN) die("N out of range");
        N = n;
        np = 0;
        for (int v = 2; v <= N; ++v) {
            bool isPrime = true;
            for (int d = 2; d * d <= v; ++d)
                if (v % d == 0) isPrime = false;
            if (isPrime) prime[np++] = v;
        }
        full = 0;
        for (int i = 0; i < N; ++i) full |= (u128)1 << i;
        for (int j = 0; j < np; ++j) {
            for (int r = 0; r < MAXN; ++r) mask[j][r] = 0;
            for (int i = 0; i < N; ++i) mask[j][i % prime[j]] |= (u128)1 << i;
        }
        Big one = big_one();
        primorial = one;
        for (int j = 0; j < np; ++j) primorial = big_mul_small(primorial, prime[j]);
        total = big_zero();
        for (int j = 0; j < np; ++j) {
            Big w = one;
            for (int i = 0; i < np; ++i)
                if (i != j) w = big_mul_small(w, prime[i]);
            weight[j] = w;
            total = big_add(total, w);
        }
        suffix[np] = big_zero();
        for (int j = np - 1; j >= 0; --j) suffix[j] = big_add(suffix[j + 1], weight[j]);
        for (int x = 0; x < N; ++x)
            for (int j = 0; j < np; ++j) md[x][j] = (uint8_t)(x % prime[j]);
        for (int j = 0; j < np; ++j) {
            int p = prime[j];
            memset(hist0[j], 0, sizeof hist0[j]);
            memset(cnt0[j], 0, sizeof cnt0[j]);
            int best = 0;
            for (int r = 0; r < p; ++r) {
                int c = r < N ? (N - 1 - r) / p + 1 : 0;
                cnt0[j][r] = (uint8_t)c;
                hist0[j][c]++;
                if (c > best) best = c;
                mirror0[j][r] = (uint8_t)(((N - 1 - r) % p + p) % p);
            }
            cap0[j] = best;
        }
        rootPrimes = std::min(np, ROOTP);
        for (int j0 = 0; j0 < rootPrimes; ++j0) {
            for (int r0 = 0; r0 < prime[j0]; ++r0) {
                u128 U = full & ~mask[j0][r0];
                for (int j = 0; j < np; ++j) {
                    int p = prime[j];
                    memset(rootCnt[j0][r0][j], 0, MAXN);
                    memset(rootHist[j0][r0][j], 0, MAXN + 2);
                    int best = 0;
                    for (int r = 0; r < p; ++r) {
                        int c = popc(U & mask[j][r]);
                        rootCnt[j0][r0][j][r] = (uint8_t)c;
                        rootHist[j0][r0][j][c]++;
                        if (c > best) best = c;
                    }
                    rootCap[j0][r0][j] = best;
                }
            }
        }
    }

    u64 allMask() const { return np == 64 ? ~0ULL : ((1ULL << np) - 1); }

    Big sumOf(u64 set) const {
        Big s = big_zero();
        for (int j = 0; j < np; ++j)
            if (set >> j & 1) s = big_add(s, weight[j]);
        return s;
    }
};

struct Witness {
    bool found;
    std::vector<int> primes;
    std::vector<int> residues;
};

struct SolverConfig {
    bool symmetry = true;
    bool deficit = true;
    bool rootTables = true;
};

struct Solver {
    SolverConfig cfg;
    const Instance* inst;
    int N;
    int m;
    int firstBit;
    int firstLarge;
    int g[MAXP];
    int pr[MAXP];
    const u128* mk[MAXP];
    const uint8_t* mirror[MAXP];
    u128 lowMask[MAXP];
    uint8_t md[MAXN][MAXP];
    uint8_t cnt[MAXP][MAXN];
    uint8_t hist[MAXP][MAXN + 2];
    int cap[MAXP];
    u128 adjLow[MAXP];
    u128 adjHigh[MAXP];
    int owner[MAXN];
    int choice[MAXP];
    int finalChoice[MAXP];
    u64 nodes;
    u64 limit;
    bool aborted;
    bool mdReady;
    u64 depthNodes[MAXP + 1];

    void load(const Instance& I, u64 set) {
        inst = &I;
        N = I.N;
        m = 0;
        for (int j = 0; j < I.np; ++j)
            if (set >> j & 1) {
                g[m] = j;
                pr[m] = I.prime[j];
                mk[m] = I.mask[j];
                mirror[m] = I.mirror0[j];
                lowMask[m] = ((u128)1 << pr[m]) - 1;
                ++m;
            }
        firstBit = m;
        firstLarge = m;
        for (int k = m - 1; k >= 0; --k) {
            if (3 * pr[k] >= N) firstBit = k;
            if (2 * pr[k] >= N) firstLarge = k;
        }
        mdReady = false;
    }

    void prepareMd() {
        if (mdReady) return;
        for (int x = 0; x < N; ++x) {
            const uint8_t* src = inst->md[x];
            uint8_t* dst = md[x];
            for (int k = 0; k < firstBit; ++k) dst[k] = src[g[k]];
        }
        mdReady = true;
    }

    int loadCountRows(int from) {
        const Instance& I = *inst;
        int S = 0;
        for (int k = from; k < firstBit; ++k) {
            int j = g[k];
            memcpy(cnt[k], I.cnt0[j], pr[k]);
            memcpy(hist[k], I.hist0[j], I.cap0[j] + 2);
            cap[k] = I.cap0[j];
            S += cap[k];
        }
        return S;
    }

    int loadRootRows(int r0) {
        const Instance& I = *inst;
        int j0 = g[0];
        int S = 0;
        for (int k = 1; k < firstBit; ++k) {
            int j = g[k];
            int c = I.rootCap[j0][r0][j];
            memcpy(cnt[k], I.rootCnt[j0][r0][j], pr[k]);
            memcpy(hist[k], I.rootHist[j0][r0][j], c + 2);
            cap[k] = c;
            S += c;
        }
        return S;
    }

    int rootCountSum(int r0) const {
        const Instance& I = *inst;
        int j0 = g[0];
        int S = 0;
        for (int k = 1; k < firstBit; ++k) S += I.rootCap[j0][r0][g[k]];
        return S;
    }

    int bitCap(int k, u128 U) const {
        int q = pr[k];
        u128 a = U & (U >> q);
        if (2 * q >= N) return a ? 2 : 1;
        u128 b = U >> (2 * q);
        if (a & b) return 3;
        if (a | (U & b)) return 2;
        return 1;
    }

    int bitCaps(u128 U, int from) const {
        if (!U) return 0;
        int S = 0;
        for (int k = std::max(from, firstBit); k < m; ++k) S += bitCap(k, U);
        return S;
    }

    int apply(int k, u128 C) {
        int dec = 0;
        u64 halves[2] = {(u64)C, (u64)(C >> 64)};
        for (int h = 0; h < 2; ++h) {
            u64 bits = halves[h];
            while (bits) {
                int x = __builtin_ctzll(bits) + 64 * h;
                bits &= bits - 1;
                const uint8_t* row = md[x];
                for (int j = k + 1; j < firstBit; ++j) {
                    int r = row[j];
                    int c = cnt[j][r];
                    hist[j][c]--;
                    hist[j][c - 1]++;
                    cnt[j][r] = (uint8_t)(c - 1);
                    if (c == cap[j] && hist[j][c] == 0) {
                        cap[j]--;
                        dec++;
                    }
                }
            }
        }
        return dec;
    }

    void unapply(int k, u128 C) {
        u64 halves[2] = {(u64)C, (u64)(C >> 64)};
        for (int h = 0; h < 2; ++h) {
            u64 bits = halves[h];
            while (bits) {
                int x = __builtin_ctzll(bits) + 64 * h;
                bits &= bits - 1;
                const uint8_t* row = md[x];
                for (int j = k + 1; j < firstBit; ++j) {
                    int r = row[j];
                    int c = cnt[j][r];
                    hist[j][c]--;
                    hist[j][c + 1]++;
                    cnt[j][r] = (uint8_t)(c + 1);
                    if (c + 1 > cap[j]) cap[j] = c + 1;
                }
            }
        }
    }

    bool augment(const u128* adj, int i, u128& visited) {
        u128 cand = adj[i] & ~visited;
        while (cand) {
            u64 lo = (u64)cand;
            int x = lo ? __builtin_ctzll(lo) : 64 + __builtin_ctzll((u64)(cand >> 64));
            u128 bit = (u128)1 << x;
            cand &= ~bit;
            visited |= bit;
            if (owner[x] < 0 || augment(adj, owner[x], visited)) {
                owner[x] = i;
                return true;
            }
        }
        return false;
    }

    int matching(const u128* adj, int count) {
        for (int x = 0; x < N; ++x) owner[x] = -1;
        int size = 0;
        for (int i = 0; i < count; ++i) {
            u128 visited = 0;
            if (augment(adj, i, visited)) ++size;
        }
        return size;
    }

    int largeDeficit(int from, u128 U) {
        if (!cfg.deficit) return 0;
        int start = std::max(from, firstLarge);
        int count = 0;
        for (int j = start; j < m; ++j) {
            int q = pr[j];
            u128 a = U & (U >> q);
            if (a) {
                adjLow[count] = a;
                adjHigh[count] = a << q;
                ++count;
            }
        }
        if (count <= 1) return 0;
        int nu = matching(adjLow, count);
        if (nu > 0) nu = std::min(nu, matching(adjHigh, count));
        return count - nu;
    }

    void finish(int k, u128 U) {
        for (int i = 0; i < m; ++i) finalChoice[i] = i < k ? choice[i] : -2;
        int freeList[MAXP];
        int nfree = 0;
        for (int i = 0; i < m; ++i)
            if (finalChoice[i] < 0) freeList[nfree++] = i;
        int next = 0;
        for (int x = 0; x < N; ++x) {
            if (!(U >> x & 1)) continue;
            if (next >= nfree) die("finish: not enough free primes");
            int i = freeList[next++];
            finalChoice[i] = x % pr[i];
        }
        for (; next < nfree; ++next) finalChoice[freeList[next]] = 0;
    }

    int childBound(int k, u128 U2, int countPart) {
        return countPart + bitCaps(U2, k + 1);
    }

    bool tryChild(int k, int r, u128 U2, int nu2, int W, int countPart, bool sym) {
        int S2 = childBound(k, U2, countPart);
        if (nu2 > W + S2) return false;
        S2 -= largeDeficit(k + 1, U2);
        if (nu2 > W + S2) return false;
        choice[k] = r;
        return dfs(k + 1, U2, W, countPart, S2, sym);
    }

    bool dfs(int k, u128 U, int W, int countSum, int S, bool sym) {
        ++nodes;
        ++depthNodes[k];
        if (limit && nodes > limit) {
            aborted = true;
            return false;
        }
        int nu = popc(U);
        if (nu <= W + (m - k)) {
            finish(k, U);
            return true;
        }
        int slack = W + S - nu;
        int p = pr[k];
        if (k < firstBit) {
            int capk = cap[k];
            int thr = std::max(2, capk - slack);
            int rest = countSum - capk;
            const uint8_t* ck = cnt[k];
            for (int c = capk; c >= thr; --c) {
                for (int r = 0; r < p; ++r) {
                    if (ck[r] != c) continue;
                    if (sym && mirror[k][r] < r) continue;
                    u128 C = U & mk[k][r];
                    int dec = apply(k, C);
                    bool ok = tryChild(k, r, U & ~C, nu - c, W, rest - dec, sym && mirror[k][r] == r);
                    unapply(k, C);
                    if (ok) return true;
                    if (aborted) return false;
                }
            }
            if (capk - slack <= 1 && hist[k][0] + hist[k][1] > 0) {
                if (tryChild(k, -1, U, nu, W + 1, rest, sym)) return true;
            }
            return false;
        }
        bool large = 2 * p >= N;
        int capk = bitCap(k, U);
        int thr = large ? 2 : std::max(2, capk - slack);
        u128 a = U & (U >> p);
        u128 three = 0, two = 0;
        if (large) {
            two = a;
        } else {
            u128 b = U & (U >> (2 * p));
            three = a & (U >> (2 * p)) & lowMask[k];
            two = (a | (a >> p) | b) & lowMask[k] & ~three;
        }
        for (int pass = 0; pass < 2; ++pass) {
            int c = pass == 0 ? 3 : 2;
            if (c < thr) break;
            u128 cand = pass == 0 ? three : two;
            while (cand) {
                u64 lo = (u64)cand;
                int r = lo ? __builtin_ctzll(lo) : 64 + __builtin_ctzll((u64)(cand >> 64));
                cand &= ~((u128)1 << r);
                if (sym && mirror[k][r] < r) continue;
                u128 C = U & mk[k][r];
                if (tryChild(k, r, U & ~C, nu - c, W, 0, sym && mirror[k][r] == r)) return true;
                if (aborted) return false;
            }
        }
        int multi = popc(three | two);
        if ((large || capk - slack <= 1) && multi < p) {
            if (tryChild(k, -1, U, nu, W + 1, 0, sym)) return true;
        }
        return false;
    }

    bool dfsRoot(int S) {
        ++nodes;
        ++depthNodes[0];
        u128 U = inst->full;
        int nu = N;
        if (nu <= m) {
            finish(0, U);
            return true;
        }
        int capk = inst->cap0[g[0]];
        int slack = S - nu;
        int thr = std::max(2, capk - slack);
        int p = pr[0];
        const uint8_t* ck = inst->cnt0[g[0]];
        for (int c = capk; c >= thr; --c) {
            for (int r = 0; r < p; ++r) {
                if (ck[r] != c) continue;
                if (cfg.symmetry && mirror[0][r] < r) continue;
                u128 U2 = U & ~mk[0][r];
                int countPart = rootCountSum(r);
                int S2 = childBound(0, U2, countPart);
                if (nu - c > S2) continue;
                S2 -= largeDeficit(1, U2);
                if (nu - c > S2) continue;
                prepareMd();
                loadRootRows(r);
                choice[0] = r;
                if (dfs(1, U2, 0, countPart, S2, cfg.symmetry && mirror[0][r] == r)) return true;
                if (aborted) return false;
            }
        }
        if (capk - slack <= 1 && inst->hist0[g[0]][0] + inst->hist0[g[0]][1] > 0) {
            prepareMd();
            int countPart = loadCountRows(1);
            if (tryChild(0, -1, U, nu, 1, countPart, cfg.symmetry)) return true;
        }
        return false;
    }

    bool solve(u64 nodeLimit, Witness* out) {
        nodes = 0;
        memset(depthNodes, 0, sizeof depthNodes);
        limit = nodeLimit;
        aborted = false;
        bool ok = false;
        if (m > 0) {
            const Instance& I = *inst;
            int countSum = 0;
            for (int k = 0; k < firstBit; ++k) countSum += I.cap0[g[k]];
            int S = countSum + bitCaps(I.full, 0);
            if (N <= S) {
                if (cfg.rootTables && firstBit > 0 && g[0] < I.rootPrimes) {
                    ok = dfsRoot(S);
                } else {
                    prepareMd();
                    loadCountRows(0);
                    S -= largeDeficit(0, I.full);
                    if (N <= S) ok = dfs(0, I.full, 0, countSum, S, cfg.symmetry);
                }
            }
        }
        if (ok && out) {
            out->found = true;
            out->primes.assign(pr, pr + m);
            out->residues.clear();
            for (int i = 0; i < m; ++i) out->residues.push_back(finalChoice[i]);
        }
        return ok;
    }
};

static bool verify_covering(int N, const Witness& w) {
    u128 covered = 0;
    for (size_t i = 0; i < w.primes.size(); ++i) {
        int p = w.primes[i];
        int r = w.residues[i];
        if (r < 0 || r >= p) return false;
        for (int x = r; x < N; x += p) covered |= (u128)1 << x;
    }
    u128 full = 0;
    for (int i = 0; i < N; ++i) full |= (u128)1 << i;
    return covered == full;
}

struct Reference {
    int N;
    int m;
    int pr[MAXP];
    const u128* mk[MAXP];
    int choice[MAXP];
    u64 nodes;

    void load(const Instance& I, u64 set) {
        N = I.N;
        m = 0;
        for (int j = 0; j < I.np; ++j)
            if (set >> j & 1) {
                pr[m] = I.prime[j];
                mk[m] = I.mask[j];
                ++m;
            }
    }

    int largestClass(int k, u128 U) const {
        int best = 0;
        for (int r = 0; r < pr[k]; ++r) best = std::max(best, popc(U & mk[k][r]));
        return best;
    }

    void assignSingles(int k, u128 U) {
        int i = k;
        for (int x = 0; x < N; ++x)
            if (U >> x & 1) {
                choice[i] = x % pr[i];
                ++i;
            }
        for (; i < m; ++i) choice[i] = 0;
    }

    bool dfs(int k, u128 U) {
        ++nodes;
        int nu = popc(U);
        if (nu <= m - k) {
            assignSingles(k, U);
            return true;
        }
        int largest[MAXP];
        int bound = 0;
        for (int j = k; j < m; ++j) {
            largest[j] = largestClass(j, U);
            bound += largest[j];
        }
        if (nu > bound) return false;
        int boundOfLater = bound - largest[k];
        bool emptyTried = false;
        for (int r = 0; r < pr[k]; ++r) {
            u128 C = U & mk[k][r];
            int c = popc(C);
            if (nu - c > boundOfLater) continue;
            if (c == 0) {
                if (emptyTried) continue;
                emptyTried = true;
            }
            choice[k] = r;
            if (dfs(k + 1, U & ~C)) return true;
        }
        return false;
    }

    bool solve(Witness* out) {
        nodes = 0;
        u128 full = 0;
        for (int i = 0; i < N; ++i) full |= (u128)1 << i;
        bool ok = m > 0 && dfs(0, full);
        if (ok && out) {
            out->found = true;
            out->primes.assign(pr, pr + m);
            out->residues.assign(choice, choice + m);
        }
        return ok;
    }
};

static std::string mpz_str(const mpz_t z) {
    char* s = mpz_get_str(nullptr, 10, z);
    std::string r(s);
    void (*freefunc)(void*, size_t);
    mp_get_memory_functions(nullptr, nullptr, &freefunc);
    freefunc(s, strlen(s) + 1);
    return r;
}

struct Fraction {
    std::string num, den, dec;
};

static Fraction fraction_of(const Instance& I, const Big& numerator) {
    mpz_t a, b, g, q, scale;
    mpz_inits(a, b, g, q, scale, nullptr);
    big_to_mpz(a, numerator);
    big_to_mpz(b, I.primorial);
    mpz_gcd(g, a, b);
    mpz_divexact(a, a, g);
    mpz_divexact(b, b, g);
    Fraction f;
    f.num = mpz_str(a);
    f.den = mpz_str(b);
    mpz_ui_pow_ui(scale, 10, 12);
    mpz_mul(q, a, scale);
    mpz_mul_ui(q, q, 2);
    mpz_add(q, q, b);
    mpz_mul_ui(b, b, 2);
    mpz_fdiv_q(q, q, b);
    mpz_fdiv_qr(a, g, q, scale);
    std::string ip = mpz_str(a);
    std::string fp = mpz_str(g);
    while (fp.size() < 12) fp = "0" + fp;
    f.dec = ip + "." + fp;
    mpz_clears(a, b, g, q, scale, nullptr);
    return f;
}

static bool parse_fraction_floor(const Instance& I, const std::string& text, Big* out, bool* exact) {
    mpz_t a, b, r, t;
    mpz_inits(a, b, r, t, nullptr);
    size_t slash = text.find('/');
    bool okParse;
    if (slash == std::string::npos) {
        okParse = mpz_set_str(a, text.c_str(), 10) == 0;
        mpz_set_ui(b, 1);
    } else {
        okParse = mpz_set_str(a, text.substr(0, slash).c_str(), 10) == 0 &&
                  mpz_set_str(b, text.substr(slash + 1).c_str(), 10) == 0;
    }
    if (!okParse || mpz_sgn(b) <= 0 || mpz_sgn(a) < 0) {
        mpz_clears(a, b, r, t, nullptr);
        return false;
    }
    big_to_mpz(t, I.primorial);
    mpz_mul(a, a, t);
    mpz_fdiv_qr(t, r, a, b);
    *exact = mpz_sgn(r) == 0;
    *out = mpz_to_big(t);
    mpz_clears(a, b, r, t, nullptr);
    return true;
}

static u64 parse_prime_list(const Instance& I, const std::string& text) {
    u64 set = 0;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t comma = text.find(',', pos);
        std::string tok = text.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        pos = comma == std::string::npos ? text.size() : comma + 1;
        if (tok.empty()) continue;
        int v = atoi(tok.c_str());
        int idx = -1;
        for (int j = 0; j < I.np; ++j)
            if (I.prime[j] == v) idx = j;
        if (idx < 0) die("prime list contains a value that is not a prime <= N");
        set |= 1ULL << idx;
    }
    return set;
}

static void enumerate_rec(const Instance& I, int j0, const Big& s, u64 q, const Big& D, const Big* qMax,
                          std::vector<u64>& out, u64* enumerated) {
    for (int j = j0; j < I.np; ++j) {
        if (big_cmp(big_add(s, I.suffix[j]), D) < 0) return;
        Big s2 = big_add(s, I.weight[j]);
        u64 q2 = q | (1ULL << j);
        if (big_cmp(s2, D) >= 0) {
            ++*enumerated;
            if (!qMax || big_cmp(s2, *qMax) <= 0) out.push_back(I.allMask() ^ q2);
        } else {
            enumerate_rec(I, j + 1, s2, q2, D, qMax, out, enumerated);
        }
    }
}

static std::vector<u64> maximal_sets(const Instance& I, const Big& K, const Big* L, u64* enumerated) {
    std::vector<u64> out;
    *enumerated = 0;
    if (big_cmp(I.total, K) <= 0) {
        ++*enumerated;
        if (!L || big_cmp(I.total, *L) >= 0) out.push_back(I.allMask());
        return out;
    }
    Big D = big_sub(I.total, K);
    Big qMax = L ? big_sub(I.total, *L) : big_zero();
    enumerate_rec(I, 0, big_zero(), 0, D, L ? &qMax : nullptr, out, enumerated);
    return out;
}

struct PassResult {
    bool found;
    u64 bestSet;
    Big bestSum;
    Witness witness;
    u64 checked;
    u64 nodes;
    u64 maxNodes;
    u64 depthNodes[MAXP + 1];
};

static PassResult check_sets(const Instance& I, const std::vector<u64>& sets, int threads, bool stopOnFirst) {
    PassResult res;
    res.found = false;
    res.bestSet = 0;
    res.bestSum = big_zero();
    res.checked = 0;
    res.nodes = 0;
    res.maxNodes = 0;
    memset(res.depthNodes, 0, sizeof res.depthNodes);
    std::atomic<size_t> next(0);
    std::atomic<bool> stop(false);
    std::mutex mtx;
    auto worker = [&]() {
        Solver* sv = new Solver();
        u64 myChecked = 0, myNodes = 0, myMax = 0;
        u64 myDepth[MAXP + 1];
        memset(myDepth, 0, sizeof myDepth);
        while (!stop.load(std::memory_order_relaxed)) {
            size_t i = next.fetch_add(1);
            if (i >= sets.size()) break;
            sv->load(I, sets[i]);
            Witness w;
            w.found = false;
            bool ok = sv->solve(0, &w);
            ++myChecked;
            myNodes += sv->nodes;
            for (int d = 0; d <= sv->m; ++d) myDepth[d] += sv->depthNodes[d];
            if (sv->nodes > myMax) myMax = sv->nodes;
            if (ok) {
                if (!verify_covering(I.N, w)) die("internal witness failed verification");
                Big s = I.sumOf(sets[i]);
                std::lock_guard<std::mutex> g(mtx);
                if (!res.found || big_cmp(s, res.bestSum) < 0) {
                    res.found = true;
                    res.bestSet = sets[i];
                    res.bestSum = s;
                    res.witness = w;
                }
                if (stopOnFirst) stop.store(true);
            }
        }
        std::lock_guard<std::mutex> g(mtx);
        res.checked += myChecked;
        res.nodes += myNodes;
        for (int d = 0; d <= MAXP; ++d) res.depthNodes[d] += myDepth[d];
        if (myMax > res.maxNodes) res.maxNodes = myMax;
        delete sv;
    };
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t) pool.emplace_back(worker);
    for (auto& th : pool) th.join();
    return res;
}

static double cpu_seconds() {
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    return ru.ru_utime.tv_sec + ru.ru_utime.tv_usec * 1e-6 + ru.ru_stime.tv_sec + ru.ru_stime.tv_usec * 1e-6;
}

static std::string fmt3(double v) {
    char buf[64];
    snprintf(buf, sizeof buf, "%.3f", v);
    return buf;
}

static std::string depth_json(const u64* d, int n) {
    std::string s = "[";
    for (int i = 0; i <= n; ++i) {
        if (i) s += ",";
        s += std::to_string(d[i]);
    }
    return s + "]";
}

static std::string json_int_list(const std::vector<int>& v) {
    std::string s = "[";
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) s += ",";
        s += std::to_string(v[i]);
    }
    return s + "]";
}

static std::string witness_json(const Witness& w) {
    std::string s = "[";
    for (size_t i = 0; i < w.primes.size(); ++i) {
        if (i) s += ",";
        int a = (w.residues[i] + 1) % w.primes[i];
        s += "[" + std::to_string(w.primes[i]) + "," + std::to_string(a) + "]";
    }
    return s + "]";
}

static std::vector<int> primes_of(const Instance& I, u64 set) {
    std::vector<int> v;
    for (int j = 0; j < I.np; ++j)
        if (set >> j & 1) v.push_back(I.prime[j]);
    return v;
}

struct Options {
    int threads = 1;
    std::string prevSet;
    u64 heuristicLimit = 20000;
    bool chain = false;
};

static std::string arg_value(int argc, char** argv, const char* name, const char* def) {
    for (int i = 1; i + 1 < argc; ++i)
        if (strcmp(argv[i], name) == 0) return argv[i + 1];
    return def;
}

static bool has_flag(int argc, char** argv, const char* name) {
    for (int i = 1; i < argc; ++i)
        if (strcmp(argv[i], name) == 0) return true;
    return false;
}

static int cmd_solve(int N, const Options& opt) {
    auto t0 = std::chrono::steady_clock::now();
    double c0 = cpu_seconds();
    Instance* I = new Instance();
    I->build(N);
    Big lower = big_zero();
    bool haveLower = false;
    bool nIsPrime = I->prime[I->np - 1] == N;
    u64 all = I->allMask();
    u64 prevSet = 0;
    bool havePrev = !opt.prevSet.empty();
    if (havePrev) prevSet = parse_prime_list(*I, opt.prevSet);
    if (opt.chain) {
        if (!havePrev) die("--chain needs --prev-set");
        if (!nIsPrime) {
            lower = I->sumOf(prevSet);
            haveLower = true;
        }
    }
    struct Candidate {
        Big sum;
        u64 set;
        int kind;
    };
    std::vector<Candidate> cands;
    auto addCand = [&](u64 s, int kind) {
        Big v = I->sumOf(s);
        if (haveLower && big_cmp(v, lower) < 0) return;
        cands.push_back({v, s, kind});
    };
    if (havePrev) {
        addCand(prevSet, 1);
        if (nIsPrime) addCand(prevSet | (1ULL << (I->np - 1)), 2);
    }
    addCand(all, 0);
    for (int a = 0; a < I->np; ++a) {
        addCand(all ^ (1ULL << a), 0);
        for (int b = a + 1; b < I->np; ++b) {
            addCand(all ^ (1ULL << a) ^ (1ULL << b), 0);
            if (I->prime[a] == 2)
                for (int c = b + 1; c < I->np; ++c) addCand(all ^ (1ULL << a) ^ (1ULL << b) ^ (1ULL << c), 0);
        }
    }
    std::stable_sort(cands.begin(), cands.end(), [](const Candidate& x, const Candidate& y) {
        int c = big_cmp(x.sum, y.sum);
        if (c != 0) return c < 0;
        return x.kind > y.kind;
    });
    std::vector<Candidate> uniq;
    for (auto& cd : cands)
        if (uniq.empty() || uniq.back().set != cd.set) uniq.push_back(cd);
    Solver* sv = new Solver();
    bool haveU = false;
    Big U = big_zero();
    u64 Uset = 0;
    Witness Uw;
    std::string Usource;
    u64 heuristicChecks = 0, heuristicAborts = 0;
    for (auto& cd : uniq) {
        sv->load(*I, cd.set);
        Witness w;
        w.found = false;
        bool ok = sv->solve(cd.kind ? 0 : opt.heuristicLimit, &w);
        ++heuristicChecks;
        if (sv->aborted) ++heuristicAborts;
        if (ok) {
            if (!verify_covering(N, w)) die("heuristic witness failed verification");
            haveU = true;
            U = cd.sum;
            Uset = cd.set;
            Uw = w;
            if (cd.kind == 1)
                Usource = "optimal set of N-1";
            else if (cd.kind == 2)
                Usource = "optimal set of N-1 plus the prime N";
            else
                Usource = "first set, in increasing order of sum, among the sets omitting at most 2 primes or 2 and two more primes, for which the node-limited search found a covering";
            break;
        }
    }
    delete sv;
    double heuristicWall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    double heuristicCpu = cpu_seconds() - c0;
    u64 passes = 0, totalEnumerated = 0, totalChecked = 0, totalNodes = 0, maxNodes = 0;
    std::string lastEnumerated;
    if (!haveU) {
        Solver* s2 = new Solver();
        s2->load(*I, all);
        Witness w;
        w.found = false;
        bool ok = s2->solve(0, &w);
        totalChecked++;
        totalNodes += s2->nodes;
        delete s2;
        if (ok) {
            if (!verify_covering(N, w)) die("full set witness failed verification");
            haveU = true;
            U = I->total;
            Uset = all;
            Uw = w;
            Usource = "set of all primes <= N";
        }
    }
    if (!haveU) {
        double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        printf("{\"N\":%d,\"status\":\"infinite\",\"sets_checked\":%llu,\"nodes\":%llu,\"wall_s\":%.3f,\"cpu_s\":%.3f,\"threads\":%d}\n",
               N, (unsigned long long)totalChecked, (unsigned long long)totalNodes, wall, cpu_seconds() - c0, opt.threads);
        return 0;
    }
    Fraction Uinit = fraction_of(*I, U);
    std::string UinitSource = Usource;
    std::string passLog = "[";
    while (true) {
        ++passes;
        Big K = big_sub(U, big_one());
        u64 enumerated = 0;
        auto tp = std::chrono::steady_clock::now();
        std::vector<u64> sets = maximal_sets(*I, K, haveLower ? &lower : nullptr, &enumerated);
        std::stable_sort(sets.begin(), sets.end(), [](u64 x, u64 y) { return __builtin_popcountll(x) > __builtin_popcountll(y); });
        double enumWall = std::chrono::duration<double>(std::chrono::steady_clock::now() - tp).count();
        double cpuBefore = cpu_seconds();
        tp = std::chrono::steady_clock::now();
        PassResult pr = check_sets(*I, sets, opt.threads, true);
        double checkWall = std::chrono::duration<double>(std::chrono::steady_clock::now() - tp).count();
        double checkCpu = cpu_seconds() - cpuBefore;
        totalEnumerated += enumerated;
        totalChecked += pr.checked;
        totalNodes += pr.nodes;
        if (pr.maxNodes > maxNodes) maxNodes = pr.maxNodes;
        if (passes > 1) passLog += ",";
        passLog += "{\"maximal\":" + std::to_string(enumerated) + ",\"to_check\":" + std::to_string(sets.size()) +
                   ",\"checked\":" + std::to_string(pr.checked) + ",\"found\":" + (pr.found ? "true" : "false") +
                   ",\"nodes\":" + std::to_string(pr.nodes) + ",\"enumerate_wall_s\":" + fmt3(enumWall) +
                   ",\"check_wall_s\":" + fmt3(checkWall) + ",\"check_cpu_s\":" + fmt3(checkCpu) +
                   ",\"nodes_by_depth\":" + depth_json(pr.depthNodes, I->np) + "}";
        if (!pr.found) {
            if (pr.checked != sets.size()) die("a pass without a covering did not check every set");
            lastEnumerated = std::to_string(enumerated);
            break;
        }
        if (big_cmp(pr.bestSum, U) >= 0) die("pass found a covering that is not below U");
        U = pr.bestSum;
        Uset = pr.bestSet;
        Uw = pr.witness;
        Usource = "covering found by the exhaustive pass";
    }
    passLog += "]";
    if (!verify_covering(N, Uw)) die("final witness failed verification");
    Fraction mu = fraction_of(*I, U);
    std::vector<int> P = primes_of(*I, Uset);
    std::vector<int> omitted = primes_of(*I, all ^ Uset);
    double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    double cpu = cpu_seconds() - c0;
    std::string lowerText = "null";
    if (haveLower) {
        Fraction lf = fraction_of(*I, lower);
        lowerText = "\"" + lf.num + "/" + lf.den + "\"";
    }
    printf("{\"N\":%d,\"status\":\"finite\",\"mu_num\":\"%s\",\"mu_den\":\"%s\",\"mu_decimal\":\"%s\","
           "\"P\":%s,\"omitted\":%s,\"residues\":%s,"
           "\"U_initial_num\":\"%s\",\"U_initial_den\":\"%s\",\"U_initial_decimal\":\"%s\",\"U_initial_source\":\"%s\","
           "\"final_source\":\"%s\",\"chain_lower_bound\":%s,"
           "\"heuristic_checks\":%llu,\"heuristic_aborts\":%llu,\"heuristic_wall_s\":%.3f,\"heuristic_cpu_s\":%.3f,\"passes\":%llu,\"pass_log\":%s,"
           "\"maximal_sets_final_pass\":%s,\"sets_enumerated\":%llu,\"sets_checked\":%llu,\"nodes\":%llu,\"max_nodes_per_set\":%llu,"
           "\"wall_s\":%.3f,\"cpu_s\":%.3f,\"threads\":%d}\n",
           N, mu.num.c_str(), mu.den.c_str(), mu.dec.c_str(), json_int_list(P).c_str(), json_int_list(omitted).c_str(),
           witness_json(Uw).c_str(), Uinit.num.c_str(), Uinit.den.c_str(), Uinit.dec.c_str(), UinitSource.c_str(),
           Usource.c_str(), lowerText.c_str(), (unsigned long long)heuristicChecks,
           (unsigned long long)heuristicAborts, heuristicWall, heuristicCpu, (unsigned long long)passes, passLog.c_str(), lastEnumerated.c_str(),
           (unsigned long long)totalEnumerated, (unsigned long long)totalChecked, (unsigned long long)totalNodes,
           (unsigned long long)maxNodes, wall, cpu, opt.threads);
    delete I;
    return 0;
}

static int cmd_bound(int N, const std::string& bound, int threads, bool strict) {
    auto t0 = std::chrono::steady_clock::now();
    double c0 = cpu_seconds();
    Instance* I = new Instance();
    I->build(N);
    Big K;
    bool exact = false;
    if (!parse_fraction_floor(*I, bound, &K, &exact)) die("bad bound");
    if (strict && exact) K = big_sub(K, big_one());
    u64 enumerated = 0;
    std::vector<u64> sets = maximal_sets(*I, K, nullptr, &enumerated);
    PassResult pr = check_sets(*I, sets, threads, false);
    if (pr.checked != sets.size()) die("bound: not every set was checked");
    double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::string found = "null";
    if (pr.found) {
        Fraction f = fraction_of(*I, pr.bestSum);
        found = "{\"P\":" + json_int_list(primes_of(*I, pr.bestSet)) + ",\"sum_num\":\"" + f.num + "\",\"sum_den\":\"" +
                f.den + "\",\"sum_decimal\":\"" + f.dec + "\",\"residues\":" + witness_json(pr.witness) + "}";
    }
    printf("{\"N\":%d,\"bound\":\"%s\",\"relation\":\"%s\",\"maximal_sets\":%llu,\"sets_checked\":%llu,\"nodes\":%llu,"
           "\"max_nodes_per_set\":%llu,\"covering_found\":%s,\"least_covering\":%s,\"wall_s\":%.3f,\"cpu_s\":%.3f,\"threads\":%d}\n",
           N, bound.c_str(), strict ? "<" : "<=", (unsigned long long)enumerated, (unsigned long long)pr.checked,
           (unsigned long long)pr.nodes, (unsigned long long)pr.maxNodes, pr.found ? "true" : "false", found.c_str(), wall,
           cpu_seconds() - c0, threads);
    delete I;
    return 0;
}

static int cmd_cover(int N, const std::string& list, const std::string& engine) {
    Instance* I = new Instance();
    I->build(N);
    u64 set = parse_prime_list(*I, list);
    Solver* sv = new Solver();
    sv->load(*I, set);
    if (engine == "plain") {
        sv->cfg.symmetry = false;
        sv->cfg.deficit = false;
        sv->cfg.rootTables = false;
    } else if (engine != "fast" && engine != "reference") {
        die("engine must be fast, plain or reference");
    }
    Witness w;
    w.found = false;
    auto t0 = std::chrono::steady_clock::now();
    bool ok;
    if (engine == "reference") {
        Reference* ref = new Reference();
        ref->load(*I, set);
        ok = ref->solve(&w);
        sv->nodes = ref->nodes;
        sv->m = ref->m;
        memset(sv->depthNodes, 0, sizeof sv->depthNodes);
        delete ref;
    } else {
        ok = sv->solve(0, &w);
    }
    double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (ok && !verify_covering(N, w)) die("witness failed verification");
    Fraction f = fraction_of(*I, I->sumOf(set));
    std::vector<int> depthCounts;
    for (int k = 0; k <= sv->m; ++k) depthCounts.push_back((int)sv->depthNodes[k]);
    printf("{\"N\":%d,\"engine\":\"%s\",\"nodes_by_depth\":%s,\"P\":%s,\"sum_num\":\"%s\",\"sum_den\":\"%s\",\"sum_decimal\":\"%s\",\"covers\":%s,\"residues\":%s,"
           "\"nodes\":%llu,\"wall_s\":%.6f}\n",
           N, engine.c_str(), json_int_list(depthCounts).c_str(), json_int_list(primes_of(*I, set)).c_str(), f.num.c_str(), f.den.c_str(), f.dec.c_str(), ok ? "true" : "false",
           ok ? witness_json(w).c_str() : "null", (unsigned long long)sv->nodes, wall);
    delete sv;
    delete I;
    return 0;
}

static int cmd_count(int N, const std::string& bound, bool strict) {
    Instance* I = new Instance();
    I->build(N);
    Big K;
    bool exact = false;
    if (!parse_fraction_floor(*I, bound, &K, &exact)) die("bad bound");
    if (strict && exact) K = big_sub(K, big_one());
    u64 enumerated = 0;
    std::vector<u64> sets = maximal_sets(*I, K, nullptr, &enumerated);
    printf("{\"N\":%d,\"bound\":\"%s\",\"relation\":\"%s\",\"maximal_sets\":%llu}\n", N, bound.c_str(), strict ? "<" : "<=",
           (unsigned long long)enumerated);
    delete I;
    return 0;
}

static int cmd_list(int N, const std::string& bound, bool strict) {
    Instance* I = new Instance();
    I->build(N);
    Big K;
    bool exact = false;
    if (!parse_fraction_floor(*I, bound, &K, &exact)) die("bad bound");
    if (strict && exact) K = big_sub(K, big_one());
    u64 enumerated = 0;
    std::vector<u64> sets = maximal_sets(*I, K, nullptr, &enumerated);
    for (u64 s : sets) {
        std::vector<int> v = primes_of(*I, s);
        std::string line;
        for (size_t i = 0; i < v.size(); ++i) {
            if (i) line += ",";
            line += std::to_string(v[i]);
        }
        printf("%s\n", line.c_str());
    }
    delete I;
    return 0;
}

static int cmd_coverall(int N, const std::string& engine) {
    Instance* I = new Instance();
    I->build(N);
    if (I->np > 20) die("too many primes for coverall");
    if (engine != "fast" && engine != "plain" && engine != "reference") die("engine must be fast, plain or reference");
    Solver* sv = new Solver();
    if (engine == "plain") {
        sv->cfg.symmetry = false;
        sv->cfg.deficit = false;
        sv->cfg.rootTables = false;
    }
    Reference* ref = new Reference();
    for (u64 s = 0; s < (1ULL << I->np); ++s) {
        Witness w;
        w.found = false;
        bool ok;
        if (engine == "reference") {
            ref->load(*I, s);
            ok = ref->solve(&w);
        } else {
            sv->load(*I, s);
            ok = sv->solve(0, &w);
        }
        if (ok && !verify_covering(N, w)) die("witness failed verification");
        std::vector<int> v = primes_of(*I, s);
        std::string line;
        for (size_t i = 0; i < v.size(); ++i) {
            if (i) line += ",";
            line += std::to_string(v[i]);
        }
        printf("%s %d\n", line.empty() ? "-" : line.c_str(), ok ? 1 : 0);
    }
    delete ref;
    delete sv;
    delete I;
    return 0;
}

static double thread_cpu_seconds() {
    struct timespec ts;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static int cmd_crosscheck(int N, const std::string& bound, int threads, bool strict, u64 every) {
    auto t0 = std::chrono::steady_clock::now();
    Instance* I = new Instance();
    I->build(N);
    Big K;
    bool exact = false;
    if (!parse_fraction_floor(*I, bound, &K, &exact)) die("bad bound");
    if (strict && exact) K = big_sub(K, big_one());
    if (every < 1) every = 1;
    u64 enumerated = 0;
    std::vector<u64> all = maximal_sets(*I, K, nullptr, &enumerated);
    std::vector<u64> sets;
    for (size_t i = 0; i < all.size(); i += every) sets.push_back(all[i]);
    std::atomic<size_t> next(0);
    std::mutex mtx;
    u64 covering = 0;
    u64 nodes[3] = {0, 0, 0};
    double cpu[3] = {0, 0, 0};
    u64 disagreements = 0;
    std::string examples = "[";
    auto worker = [&]() {
        Solver* fast = new Solver();
        Solver* plain = new Solver();
        plain->cfg.symmetry = false;
        plain->cfg.deficit = false;
        plain->cfg.rootTables = false;
        Reference* ref = new Reference();
        u64 myCovering = 0, myDisagreements = 0;
        u64 myNodes[3] = {0, 0, 0};
        double myCpu[3] = {0, 0, 0};
        std::string myExamples;
        while (true) {
            size_t i = next.fetch_add(1);
            if (i >= sets.size()) break;
            bool verdict[3];
            Witness w[3];
            double a = thread_cpu_seconds();
            fast->load(*I, sets[i]);
            verdict[0] = fast->solve(0, &w[0]);
            double b = thread_cpu_seconds();
            plain->load(*I, sets[i]);
            verdict[1] = plain->solve(0, &w[1]);
            double c = thread_cpu_seconds();
            ref->load(*I, sets[i]);
            verdict[2] = ref->solve(&w[2]);
            double d = thread_cpu_seconds();
            myCpu[0] += b - a;
            myCpu[1] += c - b;
            myCpu[2] += d - c;
            myNodes[0] += fast->nodes;
            myNodes[1] += plain->nodes;
            myNodes[2] += ref->nodes;
            for (int s = 0; s < 3; ++s)
                if (verdict[s] && !verify_covering(N, w[s])) die("crosscheck witness failed verification");
            if (verdict[0]) ++myCovering;
            if (verdict[0] != verdict[1] || verdict[1] != verdict[2]) {
                ++myDisagreements;
                if (myDisagreements <= 5) {
                    if (!myExamples.empty()) myExamples += ",";
                    myExamples += "{\"P\":" + json_int_list(primes_of(*I, sets[i])) + ",\"fast\":" + (verdict[0] ? "true" : "false") +
                                  ",\"plain\":" + (verdict[1] ? "true" : "false") + ",\"reference\":" + (verdict[2] ? "true" : "false") + "}";
                }
            }
        }
        std::lock_guard<std::mutex> g(mtx);
        covering += myCovering;
        disagreements += myDisagreements;
        for (int s = 0; s < 3; ++s) {
            nodes[s] += myNodes[s];
            cpu[s] += myCpu[s];
        }
        if (!myExamples.empty()) {
            if (examples.size() > 1) examples += ",";
            examples += myExamples;
        }
        delete fast;
        delete plain;
        delete ref;
    };
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t) pool.emplace_back(worker);
    for (auto& th : pool) th.join();
    examples += "]";
    double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    printf("{\"N\":%d,\"bound\":\"%s\",\"relation\":\"%s\",\"maximal_sets\":%llu,\"every\":%llu,\"sets_compared\":%llu,"
           "\"covering\":%llu,\"not_covering\":%llu,\"disagreements\":%llu,\"disagreement_examples\":%s,"
           "\"nodes\":{\"fast\":%llu,\"plain\":%llu,\"reference\":%llu},"
           "\"cpu_s\":{\"fast\":%.3f,\"plain\":%.3f,\"reference\":%.3f},\"wall_s\":%.3f,\"threads\":%d}\n",
           N, bound.c_str(), strict ? "<" : "<=", (unsigned long long)enumerated, (unsigned long long)every,
           (unsigned long long)sets.size(), (unsigned long long)covering, (unsigned long long)(sets.size() - covering),
           (unsigned long long)disagreements, examples.c_str(), (unsigned long long)nodes[0], (unsigned long long)nodes[1],
           (unsigned long long)nodes[2], cpu[0], cpu[1], cpu[2], wall, threads);
    delete I;
    return disagreements ? 3 : 0;
}

static int cmd_walk(int N, int walks, u64 seed, int threads) {
    auto t0 = std::chrono::steady_clock::now();
    Instance* I = new Instance();
    I->build(N);
    std::atomic<int> next(0);
    std::mutex mtx;
    u64 decisions = 0, covering = 0, disagreements = 0;
    u64 nodes[3] = {0, 0, 0};
    double cpu[3] = {0, 0, 0};
    std::string examples = "[";
    std::string finals = "[";
    auto worker = [&]() {
        Solver* fast = new Solver();
        Solver* plain = new Solver();
        plain->cfg.symmetry = false;
        plain->cfg.deficit = false;
        plain->cfg.rootTables = false;
        Reference* ref = new Reference();
        u64 myDecisions = 0, myCovering = 0, myDisagreements = 0;
        u64 myNodes[3] = {0, 0, 0};
        double myCpu[3] = {0, 0, 0};
        std::string myExamples, myFinals;
        while (true) {
            int w = next.fetch_add(1);
            if (w >= walks) break;
            u64 state = seed * 0x9E3779B97F4A7C15ULL + (u64)(w + 1) * 0xD1B54A32D192ED03ULL;
            auto rnd = [&state]() {
                state ^= state >> 12;
                state ^= state << 25;
                state ^= state >> 27;
                return state * 0x2545F4914F6CDD1DULL;
            };
            int order[MAXP];
            for (int j = 0; j < I->np; ++j) order[j] = j;
            for (int j = I->np - 1; j > 0; --j) std::swap(order[j], order[rnd() % (u64)(j + 1)]);
            u64 current = I->allMask();
            for (int t = 0; t < I->np; ++t) {
                u64 trial = current & ~(1ULL << order[t]);
                bool verdict[3];
                Witness wit[3];
                double a = thread_cpu_seconds();
                fast->load(*I, trial);
                verdict[0] = fast->solve(0, &wit[0]);
                double b = thread_cpu_seconds();
                plain->load(*I, trial);
                verdict[1] = plain->solve(0, &wit[1]);
                double c = thread_cpu_seconds();
                ref->load(*I, trial);
                verdict[2] = ref->solve(&wit[2]);
                double d = thread_cpu_seconds();
                myCpu[0] += b - a;
                myCpu[1] += c - b;
                myCpu[2] += d - c;
                myNodes[0] += fast->nodes;
                myNodes[1] += plain->nodes;
                myNodes[2] += ref->nodes;
                for (int s = 0; s < 3; ++s)
                    if (verdict[s] && !verify_covering(N, wit[s])) die("walk witness failed verification");
                ++myDecisions;
                if (verdict[0] != verdict[1] || verdict[1] != verdict[2]) {
                    ++myDisagreements;
                    if (myDisagreements <= 5) {
                        if (!myExamples.empty()) myExamples += ",";
                        myExamples += "{\"P\":" + json_int_list(primes_of(*I, trial)) + ",\"fast\":" + (verdict[0] ? "true" : "false") +
                                      ",\"plain\":" + (verdict[1] ? "true" : "false") + ",\"reference\":" + (verdict[2] ? "true" : "false") + "}";
                    }
                }
                if (verdict[0] || verdict[1] || verdict[2]) {
                    ++myCovering;
                    current = trial;
                }
            }
            if (!myFinals.empty()) myFinals += ",";
            myFinals += json_int_list(primes_of(*I, current));
        }
        std::lock_guard<std::mutex> g(mtx);
        decisions += myDecisions;
        covering += myCovering;
        disagreements += myDisagreements;
        for (int s = 0; s < 3; ++s) {
            nodes[s] += myNodes[s];
            cpu[s] += myCpu[s];
        }
        if (!myExamples.empty()) {
            if (examples.size() > 1) examples += ",";
            examples += myExamples;
        }
        if (!myFinals.empty()) {
            if (finals.size() > 1) finals += ",";
            finals += myFinals;
        }
        delete fast;
        delete plain;
        delete ref;
    };
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t) pool.emplace_back(worker);
    for (auto& th : pool) th.join();
    examples += "]";
    finals += "]";
    double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    printf("{\"N\":%d,\"walks\":%d,\"seed\":%llu,\"decisions\":%llu,\"covering\":%llu,\"not_covering\":%llu,\"disagreements\":%llu,"
           "\"disagreement_examples\":%s,\"nodes\":{\"fast\":%llu,\"plain\":%llu,\"reference\":%llu},"
           "\"cpu_s\":{\"fast\":%.3f,\"plain\":%.3f,\"reference\":%.3f},\"wall_s\":%.3f,\"threads\":%d,\"final_sets\":%s}\n",
           N, walks, (unsigned long long)seed, (unsigned long long)decisions, (unsigned long long)covering,
           (unsigned long long)(decisions - covering), (unsigned long long)disagreements, examples.c_str(),
           (unsigned long long)nodes[0], (unsigned long long)nodes[1], (unsigned long long)nodes[2], cpu[0], cpu[1], cpu[2], wall,
           threads, finals.c_str());
    delete I;
    return disagreements ? 3 : 0;
}

static void usage() {
    fprintf(stderr,
            "usage:\n"
            "  mu1200 solve N [--threads T] [--prev-set p,q,...] [--chain] [--heuristic-limit L]\n"
            "  mu1200 bound N a/b [--strict] [--threads T]\n"
            "  mu1200 cover N p,q,... [--engine fast|plain|reference]\n"
            "  mu1200 count N a/b [--strict]\n"
            "  mu1200 list N a/b [--strict]\n"
            "  mu1200 coverall N [--engine fast|plain|reference]\n"
            "  mu1200 crosscheck N a/b [--strict] [--threads T] [--every K]\n"
            "  mu1200 walk N WALKS SEED [--threads T]\n");
    exit(1);
}

int main(int argc, char** argv) {
    if (argc < 3) usage();
    std::string cmd = argv[1];
    int N = atoi(argv[2]);
    int threads = atoi(arg_value(argc, argv, "--threads", "1").c_str());
    if (threads < 1) threads = 1;
    if (cmd == "solve") {
        Options opt;
        opt.threads = threads;
        opt.prevSet = arg_value(argc, argv, "--prev-set", "");
        opt.chain = has_flag(argc, argv, "--chain");
        opt.heuristicLimit = strtoull(arg_value(argc, argv, "--heuristic-limit", "20000").c_str(), nullptr, 10);
        return cmd_solve(N, opt);
    }
    if (cmd == "bound" && argc >= 4) return cmd_bound(N, argv[3], threads, has_flag(argc, argv, "--strict"));
    if (cmd == "cover" && argc >= 4) return cmd_cover(N, argv[3], arg_value(argc, argv, "--engine", "fast"));
    if (cmd == "count" && argc >= 4) return cmd_count(N, argv[3], has_flag(argc, argv, "--strict"));
    if (cmd == "list" && argc >= 4) return cmd_list(N, argv[3], has_flag(argc, argv, "--strict"));
    if (cmd == "coverall") return cmd_coverall(N, arg_value(argc, argv, "--engine", "fast"));
    if (cmd == "walk" && argc >= 5) return cmd_walk(N, atoi(argv[3]), strtoull(argv[4], nullptr, 10), threads);
    if (cmd == "crosscheck" && argc >= 4)
        return cmd_crosscheck(N, argv[3], threads, has_flag(argc, argv, "--strict"),
                              strtoull(arg_value(argc, argv, "--every", "1").c_str(), nullptr, 10));
    usage();
    return 1;
}
