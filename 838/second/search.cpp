#include <bits/stdc++.h>
#include <sys/resource.h>
#include <sys/stat.h>

using namespace std;
using u64 = uint64_t;
using u32 = uint32_t;
using i64 = int64_t;
using i8 = int8_t;
using u8 = uint8_t;

constexpr int MAXM = 16;
constexpr int KW = 8;
constexpr int CONVEX = -1;
constexpr int CYCLIC = -2;

using Chi = i8[MAXM][MAXM][MAXM];
using Bad3 = u32[MAXM][MAXM][MAXM];
using Nb = u32[MAXM][MAXM];

enum BreakMode {
    BREAK_NONE = 0,
    BREAK_WEIGHT = 1,
    BREAK_THRESHOLD = 2,
    BREAK_EXTENSION = 3,
    BREAK_EXTENSION_FIRST_PAIR = 4,
    BREAK_EXTENSION_LAST_PAIR = 5,
    BREAK_RELATIONS = 6
};

struct Key {
    u64 w[KW];
    bool operator<(const Key& o) const {
        for (int i = 0; i < KW; i++)
            if (w[i] != o.w[i]) return w[i] < o.w[i];
        return false;
    }
    bool operator==(const Key& o) const { return memcmp(w, o.w, sizeof w) == 0; }
};

[[noreturn]] static void fatal(const string& msg) {
    fprintf(stderr, "fatal: %s\n", msg.c_str());
    fflush(stdout);
    exit(3);
}

static i64 binom(int n, int k) {
    if (k < 0 || n < 0 || k > n) return 0;
    i64 r = 1;
    for (int i = 1; i <= k; i++) r = r * (n - k + i) / i;
    return r;
}

static int numWords(int m) { return (int)((binom(m, 3) + 63) / 64); }

static inline void setChi(Chi& chi, int a, int b, int c, int s) {
    chi[a][b][c] = (i8)s;
    chi[b][c][a] = (i8)s;
    chi[c][a][b] = (i8)s;
    chi[b][a][c] = (i8)-s;
    chi[a][c][b] = (i8)-s;
    chi[c][b][a] = (i8)-s;
}

static inline int status4(const Chi& chi, int a, int b, int c, int d) {
    int s0 = chi[b][c][d], s1 = -chi[a][c][d], s2 = chi[a][b][d], s3 = -chi[a][b][c];
    int sum = s0 + s1 + s2 + s3;
    if (sum == 0) return CONVEX;
    if (sum == 4 || sum == -4) return CYCLIC;
    int odd = sum > 0 ? -1 : 1;
    if (s0 == odd) return a;
    if (s1 == odd) return b;
    if (s2 == odd) return c;
    return d;
}

static inline bool gpOK(const Chi& chi, int x, int y1, int y2, int y3, int y4) {
    int t1 = chi[x][y1][y2] * chi[x][y3][y4];
    int t2 = -chi[x][y1][y3] * chi[x][y2][y4];
    int t3 = chi[x][y1][y4] * chi[x][y2][y3];
    return !(t1 == t2 && t2 == t3);
}

static void decode(const Key& key, int m, Chi& chi) {
    memset(chi, 0, sizeof(Chi));
    int t = 0;
    for (int i = 0; i < m; i++)
        for (int j = i + 1; j < m; j++)
            for (int k = j + 1; k < m; k++, t++)
                setChi(chi, i, j, k, ((key.w[t >> 6] >> (63 - (t & 63))) & 1) ? 1 : -1);
}

static string keyToString(const Key& key, int m) {
    int len = (int)binom(m, 3);
    string s(len, '0');
    for (int t = 0; t < len; t++)
        if ((key.w[t >> 6] >> (63 - (t & 63))) & 1) s[t] = '1';
    return s;
}

static int sizeFromLength(size_t len) {
    for (int m = 3; m < MAXM; m++)
        if ((size_t)binom(m, 3) == len) return m;
    return -1;
}

static Key stringToKey(const string& s) {
    Key key{};
    for (size_t t = 0; t < s.size(); t++) {
        if (s[t] == '1') key.w[t >> 6] |= 1ULL << (63 - (t & 63));
        else if (s[t] != '0') fatal("bad character in orientation string");
    }
    return key;
}

static void dfsAll(const Bad3& bad3, int* S, int k, u32 allowed, i64* cnt) {
    while (allowed) {
        int x = __builtin_ctz(allowed);
        allowed &= allowed - 1;
        cnt[k + 1]++;
        u32 na = allowed;
        for (int p = 0; p < k && na; p++)
            for (int q = p + 1; q < k; q++) na &= ~bad3[S[p]][S[q]][x];
        if (na) {
            S[k] = x;
            dfsAll(bad3, S, k + 1, na, cnt);
        }
    }
}

static i64 dfsFixed(const Bad3& bad3, const Nb& nb, int i, int j, const i64* coef, int* S, int k, u32 allowed) {
    i64 score = 0;
    while (allowed) {
        const int x = 31 - __builtin_clz(allowed);
        allowed &= ~(1u << x);
        score += coef[k + 4];
        u32 na = allowed & ~(bad3[x][i][j] | nb[x][i] | nb[x][j]);
        for (int p = 0; p < k && na; p++) {
            const int s = S[p];
            na &= ~(bad3[x][s][i] | bad3[x][s][j] | nb[x][s]);
            for (int q = p + 1; q < k; q++) na &= ~bad3[x][S[q]][s];
        }
        if (na) {
            S[k] = x;
            score += dfsFixed(bad3, nb, i, j, coef, S, k + 1, na);
        }
    }
    return score;
}

struct Info {
    Bad3 bad3;
    u32 interior;
    i64 ck[MAXM + 2];
};

static bool analyze(const Chi& chi, int m, Info& inf) {
    memset(inf.bad3, 0, sizeof(Bad3));
    inf.interior = 0;
    for (int a = 0; a < m; a++)
        for (int b = a + 1; b < m; b++)
            for (int c = b + 1; c < m; c++)
                for (int d = c + 1; d < m; d++) {
                    int st = status4(chi, a, b, c, d);
                    if (st == CYCLIC) return false;
                    if (st == CONVEX) continue;
                    inf.bad3[a][b][c] |= 1u << d;
                    inf.bad3[a][b][d] |= 1u << c;
                    inf.bad3[a][c][d] |= 1u << b;
                    inf.bad3[b][c][d] |= 1u << a;
                    inf.interior |= 1u << st;
                }
    i64 cnt[MAXM + 2] = {0};
    int S[MAXM];
    dfsAll(inf.bad3, S, 0, (1u << m) - 1, cnt);
    if (cnt[1] != m || cnt[2] != binom(m, 2) || cnt[3] != binom(m, 3)) fatal("small convex set counts are wrong");
    for (int k = 0; k <= MAXM + 1; k++) inf.ck[k] = cnt[k];
    return true;
}

static i64 convOf(const Info& inf, int m) {
    i64 total = 1 + m + binom(m, 2) + binom(m, 3);
    for (int k = 4; k <= m; k++) total += inf.ck[k];
    return total;
}

static bool isChirotope(const Chi& chi, int m) {
    for (int a = 0; a < m; a++)
        for (int b = a + 1; b < m; b++)
            for (int c = b + 1; c < m; c++) {
                if (chi[a][b][c] != 1 && chi[a][b][c] != -1) return false;
                for (int d = c + 1; d < m; d++) {
                    if (status4(chi, a, b, c, d) == CYCLIC) return false;
                    for (int e = d + 1; e < m; e++) {
                        int v[5] = {a, b, c, d, e};
                        for (int x = 0; x < 5; x++) {
                            int y[4], n = 0;
                            for (int t = 0; t < 5; t++)
                                if (t != x) y[n++] = v[t];
                            if (!gpOK(chi, v[x], y[0], y[1], y[2], y[3])) return false;
                        }
                    }
                }
            }
    return true;
}

static bool canon(const Chi& chi, int m, u32 interior, Key& best) {
    bool have = false;
    int ord[MAXM];
    const u32 fullRank = (1u << (m - 1)) - 1;
    for (int p = 0; p < m; p++) {
        if ((interior >> p) & 1) continue;
        for (int sg = 1; sg >= -1; sg -= 2) {
            ord[0] = p;
            u32 used = 0;
            for (int q = 0; q < m; q++) {
                if (q == p) continue;
                int r = 0;
                for (int t = 0; t < m; t++)
                    if (t != p && t != q && sg * chi[p][t][q] > 0) r++;
                ord[1 + r] = q;
                used |= 1u << r;
            }
            if (used != fullRank) fatal("order around an extreme point is not total");
            Key cand{};
            int state = have ? 0 : -1;
            bool reject = false;
            u64 word = 0;
            int nbits = 0, wi = 0;
            auto flush = [&]() {
                if (state == 0) {
                    if (word > best.w[wi]) {
                        reject = true;
                        return;
                    }
                    if (word < best.w[wi]) state = -1;
                }
                cand.w[wi++] = word;
                word = 0;
                nbits = 0;
            };
            for (int i = 0; i < m && !reject; i++)
                for (int j = i + 1; j < m && !reject; j++) {
                    const i8* row = chi[ord[i]][ord[j]];
                    for (int k = j + 1; k < m; k++) {
                        word = (word << 1) | (u64)(sg * row[ord[k]] > 0);
                        if (++nbits == 64) {
                            flush();
                            if (reject) break;
                        }
                    }
                }
            if (reject) continue;
            if (nbits > 0) {
                word <<= (64 - nbits);
                flush();
                if (reject) continue;
            }
            if (state == -1) {
                best = cand;
                have = true;
            }
        }
    }
    return have;
}

struct Rel {
    i8 x, y1, y2, y3, y4;
};

struct Plan {
    int m = 0, z = 0, np = 0;
    vector<int> pi, pj;
    vector<int> relStart;
    vector<Rel> rels;
    void build(int mm) {
        m = mm;
        z = m - 1;
        pi.clear();
        pj.clear();
        rels.clear();
        relStart.clear();
        for (int j = 1; j < z; j++)
            for (int i = 0; i < j; i++) {
                pi.push_back(i);
                pj.push_back(j);
            }
        np = (int)pi.size();
        for (int d = 0; d < np; d++) {
            relStart.push_back((int)rels.size());
            int i = pi[d], j = pj[d];
            for (int u = 0; u < j; u++) {
                if (u == i) continue;
                for (int v = u + 1; v < j; v++) {
                    if (v == i) continue;
                    int ys[3] = {u, v, j};
                    sort(ys, ys + 3);
                    rels.push_back({(i8)i, (i8)ys[0], (i8)ys[1], (i8)ys[2], (i8)z});
                    if (v < i) {
                        rels.push_back({(i8)j, (i8)u, (i8)v, (i8)i, (i8)z});
                        rels.push_back({(i8)z, (i8)u, (i8)v, (i8)i, (i8)j});
                    }
                }
            }
        }
        relStart.push_back((int)rels.size());
    }
};

struct Params {
    int N = 0;
    i64 T = -1;
    bool threshold = false;
    i64 X = 0;
    int threads = 1;
    BreakMode brk = BREAK_NONE;
    bool scalar = false;
    bool lookahead = true;
    bool checkLemma = false;
    i64 coef[MAXM + 1][MAXM + 2];
    i64 limit[MAXM + 1];
};

static Params P;

static i64 lcmI(i64 a, i64 b) { return a / std::gcd(a, b) * b; }

static void setupWeights() {
    memset(P.coef, 0, sizeof P.coef);
    for (int m = 3; m <= P.N; m++) {
        if (m == P.N) {
            for (int k = 4; k <= MAXM + 1; k++) P.coef[m][k] = 1;
            P.limit[m] = P.X;
            if (P.brk == BREAK_THRESHOLD) P.limit[m] = P.X - 1;
            continue;
        }
        i64 D = 1;
        for (int k = 4; k <= min(8, m); k++) D = lcmI(D, binom(m, k));
        int Nw = (P.brk == BREAK_WEIGHT) ? P.N + 1 : P.N;
        for (int k = 4; k <= min(8, m); k++) P.coef[m][k] = binom(Nw, k) * (D / binom(m, k));
        P.limit[m] = P.X * D;
    }
}

static inline i64 scoreOf(int m, const i64* ck) {
    i64 s = 0;
    for (int k = 4; k <= m; k++) s += P.coef[m][k] * ck[k];
    return s;
}

struct Worker {
    const Plan* plan;
    int m, z;
    Chi chi;
    Info pinf;
    Info cinf;
    Nb nb;
    u32 O[MAXM][MAXM];
    u32 Pm[MAXM];
    const i64* coef = nullptr;
    i64 wold = 0, lim = 0;
    vector<Key> out;
    u64 nodes = 0, leaves = 0, passed = 0;
    size_t compactAt = 1u << 22;

    void compact() {
        sort(out.begin(), out.end());
        out.erase(unique(out.begin(), out.end()), out.end());
        compactAt = max<size_t>(compactAt, out.size() * 2);
    }

    void checkSectorLemma() {
        for (int p = 0; p < m; p++) {
            const u32 E = ((1u << m) - 1) & ~(1u << p);
            for (int q = 0; q < m; q++) {
                if (q == p) continue;
                const u32 Eq = E & ~(1u << q);
                u32 actual = 0;
                for (int a = 0; a < m; a++)
                    if ((Eq >> a & 1) && chi[p][a][q] > 0) actual |= 1u << a;
                bool found = false;
                for (int c = 0; c < m && !found; c++) {
                    if (!(Eq >> c & 1)) continue;
                    u32 splus = 1u << c;
                    for (int a = 0; a < m; a++)
                        if ((Eq >> a & 1) && a != c && chi[p][a][c] > 0) splus |= 1u << a;
                    found = actual == splus || actual == (~splus & Eq);
                }
                if (!found && Eq) fatal("sign vector is not a sector vector");
            }
        }
    }

    void leaf(i64 score) {
        leaves++;
        if (!analyze(chi, m, cinf)) fatal("leaf is cyclic");
        if (P.checkLemma) checkSectorLemma();
        if (P.threshold) {
            if (scoreOf(m, cinf.ck) != score) fatal("incremental score differs from full recount");
            if (score > lim) return;
        }
        if (P.brk == BREAK_EXTENSION && !((cinf.interior >> z) & 1)) return;
        passed++;
        Key key;
        if (!canon(chi, m, cinf.interior, key)) fatal("type without extreme point");
        out.push_back(key);
        if (out.size() >= compactAt) compact();
    }

    bool fourSetsScalar(int i, int j) {
        for (int a = 0; a < i; a++) {
            int st = status4(chi, a, i, j, z);
            if (st == CYCLIC) return false;
            u32 bit = st == CONVEX ? 0u : 1u;
            nb[i][j] = (nb[i][j] & ~(1u << a)) | (bit << a);
        }
        return true;
    }

    bool fourSetsMask(int i, int j, int s) {
        const u32 low = (1u << i) - 1;
        const u32 e1 = Pm[j], e2 = ~Pm[i], e3 = ~O[i][j];
        const u32 all3 = e1 & e2 & e3;
        u32 cyc, conv;
        if (s > 0) {
            cyc = all3;
            conv = (e1 ^ e2 ^ e3) & ~all3;
        } else {
            cyc = ~(e1 | e2 | e3);
            conv = ((e1 & e2) | (e1 & e3) | (e2 & e3)) & ~all3;
        }
        if (cyc & low) return false;
        nb[i][j] = ~conv & low;
        return true;
    }

    bool relationsScalar(int d) {
        const Rel* rb = plan->rels.data() + plan->relStart[d];
        const Rel* re = plan->rels.data() + plan->relStart[d + 1];
        for (const Rel* r = rb; r != re; r++)
            if (!gpOK(chi, r->x, r->y1, r->y2, r->y3, r->y4)) return false;
        return true;
    }

    static inline bool allEqual(u32 t1, u32 t2, u32 t3, u32 range) { return ((t1 & t2 & t3) | ~(t1 | t2 | t3)) & range; }

    bool relationsMask(int i, int j, int s) {
        const u32 bi = 1u << i;
        const u32 belowJ = (1u << j) - 1;
        const u32 Pi = Pm[i], Pj = Pm[j];
        const u32 Oij = O[i][j], Oji = O[j][i];
        for (int u = 0; u < j; u++) {
            if (u == i) continue;
            const u32 range = belowJ & ~((2u << u) - 1) & ~bi;
            if (!range) continue;
            const u32 Oiu = O[i][u];
            const u32 t1 = s > 0 ? Oiu : ~Oiu;
            const u32 t2 = ((Oiu >> j) & 1) ? ~Pi : Pi;
            const u32 t3 = ((Pi >> u) & 1) ? ~Oij : Oij;
            if (allEqual(t1, t2, t3, range)) return false;
        }
        const u32 jiPlus = (Pj >> i) & 1;
        for (int u = 0; u + 1 < i; u++) {
            const u32 range = (bi - 1) & ~((2u << u) - 1);
            const u32 Oju = O[j][u];
            const u32 t1 = jiPlus ? Oju : ~Oju;
            const u32 t2 = ((Oju >> i) & 1) ? ~Pj : Pj;
            const u32 t3 = ((Pj >> u) & 1) ? ~Oji : Oji;
            if (allEqual(t1, t2, t3, range)) return false;
            const u32 Pu = Pm[u];
            const u32 w1 = s > 0 ? Pu : ~Pu;
            const u32 w2 = ((Pu >> i) & 1) ? Pj : ~Pj;
            const u32 w3 = ((Pu >> j) & 1) ? ~Pi : Pi;
            if (P.brk != BREAK_RELATIONS && allEqual(w1, w2, w3, range)) return false;
        }
        return true;
    }

    struct BlockTable {
        int count;
        u32 sMask[2 * MAXM];
        u8 suffix[2 * MAXM][MAXM];
        u32 agree[MAXM][2];
    };
    BlockTable blocks[MAXM];

    bool possibleSigns(int j, int a, int p, const int* matchStart, const i8* matchC, const i8* matchEps, bool& canPlus,
                       bool& canMinus) {
        const u32 E = (1u << j) - 1;
        const u32 Ea = E & ~(1u << a);
        const u32 K = Pm[a] & Ea;
        canPlus = canMinus = false;
        for (int t = matchStart[a]; t < matchStart[a + 1]; t++) {
            if (matchEps[t] * chi[a][p][matchC[t]] > 0) canPlus = true;
            else canMinus = true;
        }
        const u32 pc = ~O[a][p] & Ea;
        if (K == pc) canPlus = true;
        if (K == (Ea & ~pc)) canMinus = true;
        return canPlus || canMinus;
    }

    int convexWithSector(int j, int p, u32 S, u32 pairsAbove, int cutoff) {
        const u32 E = (1u << j) - 1;
        const u32 e0 = ~S;
        int F = 0;
        for (int a = 0; a + 1 < j && F < cutoff; a++) {
            const u32 above = E & ~((2u << a) - 1) & pairsAbove;
            if (!above) continue;
            const u32 e2 = Pm[a], e3 = O[a][p];
            const u32 all3 = e0 & e2 & e3;
            const u32 conv =
                ((S >> a) & 1) ? ((e0 ^ e2 ^ e3) & ~all3) : (((e0 & e2) | (e0 & e3) | (e2 & e3)) & ~all3);
            F += __builtin_popcount(conv & above);
        }
        return F;
    }

    void convexColumns(int j, int p, u32 S, int* column) {
        const u32 E = (1u << j) - 1;
        const u32 e0 = ~S;
        for (int a = 0; a + 1 < j; a++) {
            const u32 above = E & ~((2u << a) - 1);
            const u32 e2 = Pm[a], e3 = O[a][p];
            const u32 all3 = e0 & e2 & e3;
            u32 conv = (((S >> a) & 1) ? ((e0 ^ e2 ^ e3) & ~all3) : (((e0 & e2) | (e0 & e3) | (e2 & e3)) & ~all3)) & above;
            for (; conv; conv &= conv - 1) column[__builtin_ctz(conv)]++;
        }
    }

    bool lookahead(int j, i64& bound) {
        const u32 E = (1u << j) - 1;
        int matchStart[MAXM + 1];
        i8 matchC[MAXM * MAXM * 2], matchEps[MAXM * MAXM * 2];
        int nm = 0;
        for (int a = 0; a < j; a++) {
            matchStart[a] = nm;
            const u32 Ea = E & ~(1u << a);
            const u32 K = Pm[a] & Ea;
            for (u32 rest = Ea; rest; rest &= rest - 1) {
                const int c = __builtin_ctz(rest);
                const u32 cand = (~O[a][c] & Ea) | (1u << c);
                if (K == cand) {
                    matchC[nm] = (i8)c;
                    matchEps[nm++] = 1;
                }
                if (K == (Ea & ~cand)) {
                    matchC[nm] = (i8)c;
                    matchEps[nm++] = -1;
                }
            }
        }
        matchStart[j] = nm;
        i64 total = 0;
        u32 forcedPlus[MAXM], forcedMinus[MAXM];
        for (int p = j; p < z; p++) {
            u32 mustPlus = 0, mustMinus = 0;
            for (int a = 0; a < j; a++) {
                bool canPlus, canMinus;
                if (!possibleSigns(j, a, p, matchStart, matchC, matchEps, canPlus, canMinus)) return false;
                if (!canMinus) mustMinus |= 1u << a;
                if (!canPlus) mustPlus |= 1u << a;
            }
            forcedPlus[p] = mustMinus;
            forcedMinus[p] = mustPlus;
            if (p == j) {
                BlockTable& bt = blocks[j];
                bt.count = 0;
                for (int a = 0; a < j; a++) bt.agree[a][0] = bt.agree[a][1] = 0;
                for (int c = 0; c < j; c++) {
                    const u32 splus = (~O[p][c] & E) | (1u << c);
                    for (int eps = 0; eps < 2; eps++) {
                        const u32 S = eps == 0 ? splus : (~splus & E);
                        if ((S & mustMinus) || (~S & mustPlus & E)) continue;
                        const int t = bt.count++;
                        bt.sMask[t] = S;
                        int column[MAXM] = {0};
                        convexColumns(j, p, S, column);
                        int acc = 0;
                        for (int b = j - 1; b >= 0; b--) {
                            bt.suffix[t][b] = (u8)acc;
                            acc += column[b];
                            bt.agree[b][(S >> b) & 1] |= 1u << t;
                        }
                    }
                }
                if (bt.count == 0) return false;
                continue;
            }
            int best = INT_MAX;
            for (int c = 0; c < j && best > 0; c++) {
                const u32 splus = (~O[p][c] & E) | (1u << c);
                for (int eps = 0; eps < 2; eps++) {
                    const u32 S = eps == 0 ? splus : (~splus & E);
                    if ((S & mustMinus) || (~S & mustPlus & E)) continue;
                    best = min(best, convexWithSector(j, p, S, E, best));
                }
            }
            if (best == INT_MAX) return false;
            total += best;
        }
        for (int p = j + 1; p < z; p++)
            for (int q = p + 1; q < z; q++) {
                const u32 D = (forcedPlus[p] | forcedMinus[p]) & (forcedPlus[q] | forcedMinus[q]);
                if (!D) continue;
                const u32 e1 = forcedMinus[q], e2 = forcedPlus[p], e3 = ~O[p][q];
                const u32 all3 = e1 & e2 & e3;
                const int convPlus = __builtin_popcount((e1 ^ e2 ^ e3) & ~all3 & D);
                const int convMinus = __builtin_popcount(((e1 & e2) | (e1 & e3) | (e2 & e3)) & ~all3 & D);
                total += min(convPlus, convMinus);
            }
        bound = total;
        return true;
    }

    void rec(int d, i64 score, i64 look, u32 alive) {
        nodes++;
        if (d == plan->np) {
            leaf(score);
            return;
        }
        const int i = plan->pi[d], j = plan->pj[d];
        const bool useLook = P.threshold && P.lookahead && j >= 2;
        if (useLook && i == 0) {
            i64 b4 = 0;
            if (!lookahead(j, b4)) return;
            look = coef[4] * b4;
            alive = blocks[j].count == 32 ? ~0u : ((1u << blocks[j].count) - 1);
            if (score + look > lim) return;
        }
        for (int s = 1; s >= -1; s -= 2) {
            if (P.brk == BREAK_EXTENSION_FIRST_PAIR && d == 0 && s == -1) continue;
            if (P.brk == BREAK_EXTENSION_LAST_PAIR && d == plan->np - 1 && s == -1) continue;
            u32 al = alive;
            i64 inBlock = 0;
            if (useLook) {
                al &= blocks[j].agree[i][s < 0 ? 1 : 0];
                if (!al) continue;
                int best = INT_MAX;
                for (u32 r = al; r; r &= r - 1) best = min(best, (int)blocks[j].suffix[__builtin_ctz(r)][i]);
                inBlock = coef[4] * best;
                if (score + look + inBlock > lim) continue;
            }
            setChi(chi, i, j, z, s);
            if (s > 0) {
                Pm[i] |= 1u << j;
                Pm[j] &= ~(1u << i);
            } else {
                Pm[i] &= ~(1u << j);
                Pm[j] |= 1u << i;
            }
            if (!(P.scalar ? fourSetsScalar(i, j) : fourSetsMask(i, j, s))) continue;
            i64 sc = score;
            if (P.threshold && i > 0) {
                int S[MAXM];
                sc += dfsFixed(pinf.bad3, nb, i, j, coef, S, 0, ~nb[i][j] & ((1u << i) - 1));
                if (sc + look + inBlock > lim) continue;
            }
            if (!(P.scalar ? relationsScalar(d) : relationsMask(i, j, s))) continue;
            rec(d + 1, sc, look, al);
        }
    }

    void processParent(const Key& pk) {
        decode(pk, m - 1, chi);
        if (!analyze(chi, m - 1, pinf)) fatal("stored parent is cyclic");
        coef = P.coef[m];
        wold = scoreOf(m, pinf.ck);
        lim = P.limit[m];
        if (P.threshold && wold > lim) return;
        memset(nb, 0, sizeof nb);
        memset(Pm, 0, sizeof Pm);
        for (int x = 0; x < z; x++)
            for (int a = 0; a < z; a++) {
                u32 mask = 0;
                for (int b = 0; b < z; b++)
                    if (chi[x][a][b] > 0) mask |= 1u << b;
                O[x][a] = mask;
            }
        rec(0, wold, 0, 0);
    }
};

static double nowSec() {
    return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();
}

static long peakRssMB() {
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    return ru.ru_maxrss / 1024;
}

struct LevelStats {
    u64 nodes = 0, leaves = 0, passed = 0;
    double secs = 0;
};

static vector<Key> extendLevel(const vector<Key>& parents, int m, LevelStats& stats) {
    Plan plan;
    plan.build(m);
    atomic<size_t> next{0};
    int nt = P.threads;
    vector<unique_ptr<Worker>> workers;
    for (int t = 0; t < nt; t++) {
        auto w = make_unique<Worker>();
        w->plan = &plan;
        w->m = m;
        w->z = m - 1;
        workers.push_back(std::move(w));
    }
    const size_t chunk = max<size_t>(1, min<size_t>(64, parents.size() / (size_t)(nt * 64) + 1));
    double t0 = nowSec();
    vector<thread> th;
    for (int t = 0; t < nt; t++)
        th.emplace_back([&, t]() {
            Worker& w = *workers[t];
            while (true) {
                size_t b = next.fetch_add(chunk);
                if (b >= parents.size()) break;
                size_t e = min(parents.size(), b + chunk);
                for (size_t x = b; x < e; x++) w.processParent(parents[x]);
            }
            w.compact();
        });
    for (auto& x : th) x.join();
    vector<Key> all;
    size_t total = 0;
    for (auto& w : workers) total += w->out.size();
    all.reserve(total);
    for (auto& w : workers) {
        stats.nodes += w->nodes;
        stats.leaves += w->leaves;
        stats.passed += w->passed;
        all.insert(all.end(), w->out.begin(), w->out.end());
        vector<Key>().swap(w->out);
    }
    sort(all.begin(), all.end());
    all.erase(unique(all.begin(), all.end()), all.end());
    stats.secs = nowSec() - t0;
    return all;
}

struct FileHeader {
    char magic[8];
    i64 N, T, m, count, brk, threshold;
};

static string levelPath(const string& dir, int m) { return dir + "/kept_" + to_string(m) + ".bin"; }

static void saveLevel(const string& dir, int m, const vector<Key>& keys) {
    string path = levelPath(dir, m);
    string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) fatal("cannot write " + tmp);
    FileHeader h{};
    memcpy(h.magic, "K838SEC", 8);
    h.N = P.N;
    h.T = P.T;
    h.m = m;
    h.count = (i64)keys.size();
    h.brk = P.brk;
    h.threshold = P.threshold;
    fwrite(&h, sizeof h, 1, f);
    int nw = numWords(m);
    for (const Key& k : keys)
        if (fwrite(k.w, sizeof(u64), nw, f) != (size_t)nw) fatal("write error");
    if (fflush(f) != 0 || fsync(fileno(f)) != 0) fatal("flush error");
    fclose(f);
    if (rename(tmp.c_str(), path.c_str()) != 0) fatal("rename error");
}

static bool loadLevel(const string& dir, int m, vector<Key>& keys) {
    string path = levelPath(dir, m);
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    FileHeader h{};
    if (fread(&h, sizeof h, 1, f) != 1 || memcmp(h.magic, "K838SEC", 8) != 0) fatal("bad file " + path);
    if (h.N != P.N || h.T != P.T || h.m != m || h.brk != P.brk || h.threshold != P.threshold)
        fatal("file " + path + " belongs to another run");
    int nw = numWords(m);
    keys.assign((size_t)h.count, Key{});
    for (auto& k : keys)
        if (fread(k.w, sizeof(u64), nw, f) != (size_t)nw) fatal("short file " + path);
    fclose(f);
    return true;
}

static void writeFinal(const string& dir, int m, const vector<Key>& keys, FILE* report) {
    map<i64, i64> hist;
    Chi chi;
    Info inf;
    string txt = dir + "/kept_" + to_string(m) + ".txt";
    FILE* f = fopen(txt.c_str(), "w");
    if (!f) fatal("cannot write " + txt);
    for (const Key& k : keys) {
        decode(k, m, chi);
        if (!isChirotope(chi, m)) fatal("kept type fails the chirotope axioms");
        if (!analyze(chi, m, inf)) fatal("kept type is cyclic");
        Key again;
        if (!canon(chi, m, inf.interior, again) || !(again == k)) fatal("kept string is not canonical");
        if (P.threshold && scoreOf(m, inf.ck) > P.limit[m]) fatal("kept type exceeds the threshold");
        hist[convOf(inf, m)]++;
        fprintf(f, "%s\n", keyToString(k, m).c_str());
    }
    fclose(f);
    for (FILE* out : {stdout, report}) {
        fprintf(out, "histogram of conv at size %d (%zu classes; each verified: axioms, canonical, conv recount)\n", m,
                keys.size());
        for (auto& [c, n] : hist) fprintf(out, "  conv %lld : %lld\n", (long long)c, (long long)n);
        fflush(out);
    }
}

static int runSearch(int argc, char** argv) {
    if (argc < 5) {
        fprintf(stderr, "usage: search N T|none threads outdir [none|weight|threshold|extension|extension-first-pair|extension-last-pair|relations] [scalar] [nolookahead] [checklemma]\n");
        return 2;
    }
    P.N = atoi(argv[1]);
    if (P.N < 3 || P.N > 15) fatal("N must be between 3 and 15");
    if (string(argv[2]) == "none") {
        P.threshold = false;
        P.T = -1;
    } else {
        P.threshold = true;
        P.T = atoll(argv[2]);
    }
    P.threads = max(1, atoi(argv[3]));
    string dir = argv[4];
    mkdir(dir.c_str(), 0755);
    for (int a = 6; a < argc; a++) {
        if (string(argv[a]) == "scalar") P.scalar = true;
        else if (string(argv[a]) == "nolookahead") P.lookahead = false;
        else if (string(argv[a]) == "checklemma") P.checkLemma = true;
        else fatal("unknown option " + string(argv[a]));
    }
    if (argc >= 6) {
        string b = argv[5];
        if (b == "none") P.brk = BREAK_NONE;
        else if (b == "weight") P.brk = BREAK_WEIGHT;
        else if (b == "threshold") P.brk = BREAK_THRESHOLD;
        else if (b == "extension") P.brk = BREAK_EXTENSION;
        else if (b == "extension-first-pair") P.brk = BREAK_EXTENSION_FIRST_PAIR;
        else if (b == "extension-last-pair") P.brk = BREAK_EXTENSION_LAST_PAIR;
        else if (b == "relations") P.brk = BREAK_RELATIONS;
        else fatal("unknown break mode");
    }
    P.X = P.T - (1 + P.N + binom(P.N, 2) + binom(P.N, 3));
    setupWeights();
    FILE* report = fopen((dir + "/table.txt").c_str(), "a");
    if (!report) fatal("cannot open table.txt");
    for (FILE* out : {stdout, report}) {
        fprintf(out, "search N=%d T=%s X=%lld threads=%d break=%s checks=%s\n", P.N,
                P.threshold ? to_string(P.T).c_str() : "none", (long long)(P.threshold ? P.X : -1), P.threads,
                argc >= 6 ? argv[5] : "none", P.scalar ? "scalar" : "bitmask");
        fprintf(out, "lookahead=%s sector-lemma-check=%s\n", P.lookahead ? "on" : "off", P.checkLemma ? "on" : "off");
        fflush(out);
    }
    double tStart = nowSec();
    vector<Key> cur, prev;
    int startM = 3;
    for (int m = P.N; m >= 3; m--) {
        if (loadLevel(dir, m, cur)) {
            startM = m;
            break;
        }
    }
    if (startM == 3 && cur.empty()) {
        Chi chi;
        memset(chi, 0, sizeof chi);
        setChi(chi, 0, 1, 2, 1);
        Info inf;
        analyze(chi, 3, inf);
        Key k;
        canon(chi, 3, inf.interior, k);
        cur.push_back(k);
        saveLevel(dir, 3, cur);
    } else {
        for (FILE* out : {stdout, report}) {
            fprintf(out, "resumed from level %d (%zu classes)\n", startM, cur.size());
            fflush(out);
        }
    }
    if (startM == P.N && P.N > 3) loadLevel(dir, P.N - 1, prev);
    for (FILE* out : {stdout, report}) {
        fprintf(out, "%3s %12s %16s %14s %14s %10s %8s\n", "m", "kept", "nodes", "extensions", "passed", "seconds", "rssMB");
        if (startM == 3) fprintf(out, "%3d %12zu %16s %14s %14s %10s %8s\n", 3, cur.size(), "-", "-", "-", "-", "-");
        fflush(out);
    }
    for (int m = startM + 1; m <= P.N; m++) {
        LevelStats st;
        vector<Key> next = extendLevel(cur, m, st);
        saveLevel(dir, m, next);
        prev.swap(cur);
        cur.swap(next);
        for (FILE* out : {stdout, report}) {
            fprintf(out, "%3d %12zu %16llu %14llu %14llu %10.1f %8ld\n", m, cur.size(), (unsigned long long)st.nodes,
                    (unsigned long long)st.leaves, (unsigned long long)st.passed, st.secs, peakRssMB());
            fflush(out);
        }
    }
    if (P.N > 3) writeFinal(dir, P.N - 1, prev, report);
    writeFinal(dir, P.N, cur, report);
    for (FILE* out : {stdout, report}) {
        fprintf(out, "result: %zu classes at size %d; total %.1f s; peak RSS %ld MB\n", cur.size(), P.N, nowSec() - tStart,
                peakRssMB());
        fflush(out);
    }
    fclose(report);
    return 0;
}

static int runPoints(int argc, char** argv) {
    if (argc < 2) fatal("usage: search points FILE");
    ifstream in(argv[1]);
    vector<pair<i64, i64>> pts;
    i64 x, y;
    while (in >> x >> y) pts.push_back({x, y});
    int m = (int)pts.size();
    if (m < 3 || m > 15) fatal("need 3 to 15 points");
    Chi chi;
    memset(chi, 0, sizeof chi);
    for (int a = 0; a < m; a++)
        for (int b = a + 1; b < m; b++)
            for (int c = b + 1; c < m; c++) {
                __int128 cr = (__int128)(pts[b].first - pts[a].first) * (pts[c].second - pts[a].second) -
                              (__int128)(pts[b].second - pts[a].second) * (pts[c].first - pts[a].first);
                if (cr == 0) fatal("three collinear points");
                setChi(chi, a, b, c, cr > 0 ? 1 : -1);
            }
    if (!isChirotope(chi, m)) fatal("point set does not give a chirotope");
    Info inf;
    if (!analyze(chi, m, inf)) fatal("cyclic");
    Key k;
    if (!canon(chi, m, inf.interior, k)) fatal("no extreme point");
    printf("n %d\nconv %lld\n", m, (long long)convOf(inf, m));
    printf("ck");
    for (int kk = 0; kk <= m; kk++) printf(" %lld", (long long)(kk == 0 ? 1 : inf.ck[kk]));
    printf("\ncanonical %s\n", keyToString(k, m).c_str());
    return 0;
}

static int runCheck(int argc, char** argv) {
    if (argc < 2) fatal("usage: search check FILE");
    ifstream in(argv[1]);
    string line;
    long lineNo = 0;
    while (getline(in, line)) {
        lineNo++;
        if (line.empty()) continue;
        int m = sizeFromLength(line.size());
        if (m < 0) fatal("line " + to_string(lineNo) + ": length is not C(m,3)");
        Chi chi;
        decode(stringToKey(line), m, chi);
        bool ok = isChirotope(chi, m);
        Info inf;
        if (ok) ok = analyze(chi, m, inf);
        if (!ok) {
            printf("%ld invalid\n", lineNo);
            continue;
        }
        Key k;
        if (!canon(chi, m, inf.interior, k)) fatal("no extreme point");
        printf("%ld m=%d conv=%lld canonical=%s\n", lineNo, m, (long long)convOf(inf, m), keyToString(k, m).c_str());
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc >= 2 && string(argv[1]) == "points") return runPoints(argc - 1, argv + 1);
    if (argc >= 2 && string(argv[1]) == "check") return runCheck(argc - 1, argv + 1);
    return runSearch(argc, argv);
}
