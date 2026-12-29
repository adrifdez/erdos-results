#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64;
typedef long long ll;

static const int MX = 16;

struct Key {
    u64 w[8];
    bool operator==(const Key& o) const { return memcmp(w, o.w, sizeof w) == 0; }
    bool operator<(const Key& o) const {
        for (int i = 0; i < 8; i++)
            if (w[i] != o.w[i]) return w[i] < o.w[i];
        return false;
    }
};
struct KeyHash {
    size_t operator()(const Key& k) const {
        u64 h = 1469598103934665603ULL;
        for (int i = 0; i < 8; i++) {
            h ^= k.w[i];
            h *= 1099511628211ULL;
            h ^= h >> 29;
        }
        return h;
    }
};

typedef int8_t Chi[MX][MX][MX];

static ll binom(int n, int k) {
    if (k < 0 || k > n) return 0;
    ll r = 1;
    for (int i = 1; i <= k; i++) r = r * (n - k + i) / i;
    return r;
}

static inline void setTriple(Chi chi, int a, int b, int c, int s) {
    chi[a][b][c] = s; chi[b][c][a] = s; chi[c][a][b] = s;
    chi[b][a][c] = -s; chi[a][c][b] = -s; chi[c][b][a] = -s;
}

static vector<array<int, 3>> lexTriples(int n) {
    vector<array<int, 3>> t;
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            for (int c = b + 1; c < n; c++) t.push_back({a, b, c});
    return t;
}

static inline int quadType(const Chi chi, int a, int b, int c, int d) {
    int la = chi[b][c][d], lb = -chi[a][c][d], lc = chi[a][b][d], ld = -chi[a][b][c];
    int s = la + lb + lc + ld;
    if (s == 4 || s == -4) return -1;
    if (s == 0) return 0;
    int odd = (s > 0) ? -1 : 1;
    if (la == odd) return 1 + a;
    if (lb == odd) return 1 + b;
    if (lc == odd) return 1 + c;
    return 1 + d;
}

static inline bool gp5(const Chi chi, int e0, int e1, int e2, int e3, int e4) {
    int e[5] = {e0, e1, e2, e3, e4};
    for (int i = 0; i < 5; i++) {
        int x = e[i], o[4], q = 0;
        for (int j = 0; j < 5; j++)
            if (j != i) o[q++] = e[j];
        int t1 = chi[x][o[0]][o[1]] * chi[x][o[2]][o[3]];
        int t2 = -chi[x][o[0]][o[2]] * chi[x][o[1]][o[3]];
        int t3 = chi[x][o[0]][o[3]] * chi[x][o[1]][o[2]];
        if (t1 == t2 && t2 == t3) return false;
    }
    return true;
}

static bool validFull(const Chi chi, int n) {
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            for (int c = b + 1; c < n; c++) {
                if (chi[a][b][c] != 1 && chi[a][b][c] != -1) return false;
                for (int d = c + 1; d < n; d++) {
                    if (quadType(chi, a, b, c, d) < 0) return false;
                    for (int e = d + 1; e < n; e++)
                        if (!gp5(chi, a, b, c, d, e)) return false;
                }
            }
    return true;
}

typedef uint16_t QuadMask[MX][MX][MX];

static void buildQuad(const Chi chi, int n, QuadMask q) {
    memset(q, 0, sizeof(QuadMask));
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            for (int c = b + 1; c < n; c++)
                for (int d = c + 1; d < n; d++)
                    if (quadType(chi, a, b, c, d) == 0) {
                        int v[4] = {a, b, c, d};
                        for (int i = 0; i < 4; i++) {
                            int o[3], k = 0;
                            for (int j = 0; j < 4; j++)
                                if (j != i) o[k++] = v[j];
                            int perm[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
                            for (auto& p : perm) q[o[p[0]]][o[p[1]]][o[p[2]]] |= (uint16_t)(1u << v[i]);
                        }
                    }
}

static void dfsCount(const QuadMask q, int* S, int sz, uint32_t cand, ll* cnt) {
    while (cand) {
        int j = __builtin_ctz(cand);
        cand &= cand - 1;
        uint32_t nc = cand;
        for (int x = 0; x < sz && nc; x++)
            for (int y = x + 1; y < sz && nc; y++) nc &= q[S[x]][S[y]][j];
        cnt[sz + 1]++;
        S[sz] = j;
        dfsCount(q, S, sz + 1, nc, cnt);
    }
}

static void convCounts(const Chi chi, int n, ll* cnt) {
    static thread_local QuadMask q;
    buildQuad(chi, n, q);
    for (int i = 0; i <= MX; i++) cnt[i] = 0;
    cnt[0] = 1;
    int S[MX];
    dfsCount(q, S, 0, (1u << n) - 1, cnt);
}

static ll convTotal(const ll* cnt) {
    ll t = 0;
    for (int i = 0; i <= MX; i++) t += cnt[i];
    return t;
}

static inline void keySetBit(Key& k, int i) { k.w[i >> 6] |= 1ULL << (63 - (i & 63)); }
static inline bool keyGetBit(const Key& k, int i) { return (k.w[i >> 6] >> (63 - (i & 63))) & 1ULL; }

static Key canon(const Chi chi, int n, int* hullCount = nullptr) {
    bool interior[MX] = {};
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            for (int c = b + 1; c < n; c++)
                for (int d = c + 1; d < n; d++) {
                    int t = quadType(chi, a, b, c, d);
                    if (t < 0) { fprintf(stderr, "cyclic quad in canon\n"); exit(2); }
                    if (t > 0) interior[t - 1] = true;
                }
    Key best;
    memset(best.w, 0xff, sizeof best.w);
    int hc = 0;
    for (int h = 0; h < n; h++) {
        if (interior[h]) continue;
        hc++;
        for (int sigma = 1; sigma >= -1; sigma -= 2) {
            int L[MX], m = 0;
            L[m++] = h;
            for (int x = 0; x < n; x++)
                if (x != h) L[m++] = x;
            for (int i = 2; i < n; i++) {
                int v = L[i], j = i - 1;
                while (j >= 1 && sigma * chi[h][v][L[j]] == 1) {
                    L[j + 1] = L[j];
                    j--;
                }
                L[j + 1] = v;
            }
            for (int i = 1; i < n; i++)
                for (int j = i + 1; j < n; j++)
                    if (sigma * chi[h][L[i]][L[j]] != 1) { fprintf(stderr, "radial order not total\n"); exit(2); }
            Key k;
            memset(k.w, 0, sizeof k.w);
            int idx = 0;
            bool decided = false, smaller = false;
            for (int a = 0; a < n && !(decided && !smaller); a++)
                for (int b = a + 1; b < n && !(decided && !smaller); b++)
                    for (int c = b + 1; c < n; c++) {
                        bool bit = sigma * chi[L[a]][L[b]][L[c]] == 1;
                        if (bit) keySetBit(k, idx);
                        if (!decided) {
                            bool bb = keyGetBit(best, idx);
                            if (bit != bb) {
                                decided = true;
                                smaller = !bit;
                                if (!smaller) break;
                            }
                        }
                        idx++;
                    }
            if (decided && smaller) best = k;
        }
    }
    if (hullCount) *hullCount = hc;
    int total = (int)binom(n, 3);
    for (int i = total; i < 512; i++)
        if (keyGetBit(best, i)) best.w[i >> 6] &= ~(1ULL << (63 - (i & 63)));
    return best;
}

static void keyToChi(const Key& k, int n, Chi chi) {
    int idx = 0;
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            for (int c = b + 1; c < n; c++) {
                setTriple(chi, a, b, c, keyGetBit(k, idx) ? 1 : -1);
                idx++;
            }
}

struct ShardedSet {
    static const int NS = 256;
    unordered_set<Key, KeyHash> s[NS];
    mutex mu[NS];
    bool insert(const Key& k) {
        size_t h = KeyHash()(k);
        int i = (h >> 48) & (NS - 1);
        lock_guard<mutex> g(mu[i]);
        return s[i].insert(k).second;
    }
    size_t size() {
        size_t t = 0;
        for (int i = 0; i < NS; i++) t += s[i].size();
        return t;
    }
    vector<Key> toVector() {
        vector<Key> v;
        v.reserve(size());
        for (int i = 0; i < NS; i++)
            for (auto& k : s[i]) v.push_back(k);
        sort(v.begin(), v.end());
        return v;
    }
};

struct Params {
    int N;
    ll T;
    ll X;
    bool noPrune;
    ll finalT;
};

struct Extender {
    int n;
    Chi chi;
    QuadMask q;
    uint16_t qp[MX][MX];
    ll baseCnt[MX + 1];
    ll baseConv;
    vector<pair<int, int>> pairs;
    int target;
    bool isFinal;
    ll A[MX + 1];
    ll D;
    ll baseW;
    ll limitW;
    ll quadAllow;
    ll finalT;
    bool noPrune;
    ll leaves = 0, passed = 0;
    ll minConvSeen = LLONG_MAX;
    function<void(Extender&, const ll*, ll)> onPass;

    void setup(const Chi src, int nn, const Params& P) {
        n = nn;
        memcpy(chi, src, sizeof(Chi));
        buildQuad(chi, n, q);
        for (int i = 0; i <= MX; i++) baseCnt[i] = 0;
        baseCnt[0] = 1;
        int S[MX];
        dfsCount(q, S, 0, (1u << n) - 1, baseCnt);
        baseConv = convTotal(baseCnt);
        pairs.clear();
        for (int b = 1; b < n; b++)
            for (int a = 0; a < b; a++) pairs.push_back({a, b});
        int m1 = n + 1;
        isFinal = (m1 == P.N);
        noPrune = P.noPrune;
        D = 1;
        for (int k = 4; k <= 8 && k <= m1; k++) D = lcm(D, binom(m1, k));
        for (int k = 0; k <= MX; k++) A[k] = 0;
        for (int k = 4; k <= 8 && k <= m1; k++) A[k] = binom(P.N, k) * (D / binom(m1, k));
        baseW = 0;
        for (int k = 4; k <= 8 && k <= n; k++) baseW += A[k] * baseCnt[k];
        limitW = P.X * D;
        finalT = P.finalT;
        quadAllow = P.finalT - baseConv - 1 - n - binom(n, 2);
    }

    bool boundOk(ll q4, ll q5) const {
        if (noPrune) return true;
        if (isFinal) return q4 + q5 <= quadAllow;
        return baseW + A[4] * q4 + A[5] * q5 <= limitW;
    }

    void leaf(ll q4, ll q5) {
        leaves++;
        ll cp[MX + 2];
        for (int i = 0; i < MX + 2; i++) cp[i] = 0;
        int S[MX];
        dfsP(S, 0, (1u << n) - 1, cp);
        ll newCnt[MX + 1];
        for (int k = 0; k <= MX; k++) newCnt[k] = baseCnt[k];
        newCnt[1] += 1;
        newCnt[2] += n;
        newCnt[3] += binom(n, 2);
        for (int k = 4; k <= n + 1; k++) newCnt[k] += cp[k - 1];
        if (newCnt[4] - baseCnt[4] != q4) { fprintf(stderr, "q4 mismatch\n"); exit(3); }
        if (n + 1 >= 5 && newCnt[5] - baseCnt[5] != q5) { fprintf(stderr, "q5 mismatch\n"); exit(3); }
        ll conv = convTotal(newCnt);
        if (conv < minConvSeen) minConvSeen = conv;
        bool pass;
        if (noPrune) pass = true;
        else if (isFinal) pass = conv <= finalT;
        else {
            ll w = 0;
            for (int k = 4; k <= 8 && k <= n + 1; k++) w += A[k] * newCnt[k];
            pass = w <= limitW;
        }
        if (pass) {
            passed++;
            onPass(*this, newCnt, conv);
        }
    }

    void dfsP(int* S, int sz, uint32_t cand, ll* cp) {
        while (cand) {
            int j = __builtin_ctz(cand);
            cand &= cand - 1;
            uint32_t nc = cand;
            for (int x = 0; x < sz && nc; x++) {
                nc &= qp[S[x]][j];
                for (int y = x + 1; y < sz && nc; y++) nc &= q[S[x]][S[y]][j];
            }
            cp[sz + 1]++;
            S[sz] = j;
            dfsP(S, sz + 1, nc, cp);
        }
    }

    uint16_t P[MX];
    uint16_t Bm[MX][MX];

    static inline uint32_t F(uint32_t bit) { return bit ? 0xFFFFu : 0u; }
    static inline uint32_t XN(uint32_t u, uint32_t v) { return ~(u ^ v); }

    bool gpVector(int a, int b) const {
        uint32_t ALLX = (1u << a) - 1;
        uint32_t pab = (P[a] >> b) & 1, bap = (P[b] >> a) & 1;
        for (int x = 0; x + 1 < a; x++) {
            uint32_t ALLY = ALLX & ~((2u << x) - 1);
            uint32_t pxa = (P[x] >> a) & 1, pxb = (P[x] >> b) & 1;
            uint32_t xab = (Bm[x][a] >> b) & 1, axb = (Bm[a][x] >> b) & 1, bxa = (Bm[b][x] >> a) & 1;
            uint32_t axp = (P[a] >> x) & 1, bxp = (P[b] >> x) & 1;
            uint32_t Px = P[x], Pa = P[a], Pb = P[b];
            uint32_t Bxa = Bm[x][a], Bxb = Bm[x][b], Bab = Bm[a][b], Bax = Bm[a][x], Bbx = Bm[b][x];
            uint32_t fail = 0, t1, t2, t3;
            t1 = XN(Px, F(pab)); t2 = ~XN(F(pxa), ~Pb); t3 = XN(F(pxb), ~Pa);
            fail |= (t1 & t2 & t3) | ~(t1 | t2 | t3);
            t1 = XN(~Bxa, F(pxb)); t2 = ~XN(~Bxb, F(pxa)); t3 = XN(Px, F(xab));
            fail |= (t1 & t2 & t3) | ~(t1 | t2 | t3);
            t1 = XN(Bxa, ~Pb); t2 = ~XN(Bxb, ~Pa); t3 = XN(~Px, Bab);
            fail |= (t1 & t2 & t3) | ~(t1 | t2 | t3);
            t1 = XN(Bax, F(pab)); t2 = ~XN(F(axb), Pa); t3 = XN(F(axp), ~Bab);
            fail |= (t1 & t2 & t3) | ~(t1 | t2 | t3);
            t1 = XN(Bbx, F(bap)); t2 = ~XN(F(bxa), Pb); t3 = XN(F(bxp), Bab);
            fail |= (t1 & t2 & t3) | ~(t1 | t2 | t3);
            if (fail & ALLY) return false;
        }
        return true;
    }

    void rec(size_t t, ll q4, ll q5) {
        if (t == pairs.size()) {
            leaf(q4, q5);
            return;
        }
        int a = pairs[t].first, b = pairs[t].second, p = n;
        uint32_t ALLX = (1u << a) - 1;
        for (int s = 1; s >= -1; s -= 2) {
            setTriple(chi, a, b, p, s);
            if (s == 1) { P[a] |= (uint16_t)(1u << b); P[b] &= (uint16_t)~(1u << a); }
            else { P[a] &= (uint16_t)~(1u << b); P[b] |= (uint16_t)(1u << a); }
            uint32_t Lx = F(s == 1), La = P[b], Lb = ~(uint32_t)P[a], Lp = ~(uint32_t)Bm[a][b];
            uint32_t cyc = ((Lx & La & Lb & Lp) | ~(Lx | La | Lb | Lp)) & ALLX;
            uint32_t s1 = Lx ^ La, c1 = Lx & La, s2 = Lb ^ Lp, c2 = Lb & Lp;
            uint32_t convex = ((s1 & s2) | (c1 & ~(Lb | Lp)) | (c2 & ~(Lx | La))) & ALLX;
#ifdef CHECK_BOTH
            {
                uint32_t cyc2 = 0, conv2 = 0;
                for (int x = 0; x < a; x++) {
                    int tp = quadType(chi, x, a, b, p);
                    if (tp < 0) cyc2 |= 1u << x;
                    if (tp == 0) conv2 |= 1u << x;
                }
                if (cyc2 != cyc || (cyc == 0 && conv2 != convex)) { fprintf(stderr, "quad vector mismatch\n"); exit(4); }
            }
#endif
            if (cyc) continue;
            uint16_t ba = 1u << a, bb = 1u << b;
            qp[a][b] = qp[b][a] = (uint16_t)((qp[a][b] & ~ALLX) | convex);
            for (int x = 0; x < a; x++) {
                if (convex >> x & 1) {
                    qp[x][b] |= ba; qp[b][x] |= ba;
                    qp[x][a] |= bb; qp[a][x] |= bb;
                } else {
                    qp[x][b] &= ~ba; qp[b][x] &= ~ba;
                    qp[x][a] &= ~bb; qp[a][x] &= ~bb;
                }
            }
            ll add = __builtin_popcount(convex);
            if (!boundOk(q4 + add, q5)) continue;
            ll add5 = 0;
            uint16_t m1 = qp[a][b] & (uint16_t)ALLX;
            for (uint16_t mx = m1; mx; mx &= mx - 1) {
                int x = __builtin_ctz(mx);
                uint16_t ys = m1 & (uint16_t)~((2u << x) - 1) & q[x][a][b] & qp[x][a] & qp[x][b];
                add5 += __builtin_popcount(ys);
            }
            if (!boundOk(q4 + add, q5 + add5)) continue;
            bool ok = gpVector(a, b);
#ifdef CHECK_BOTH
            {
                bool ok2 = true;
                for (int x = 0; x < a && ok2; x++)
                    for (int y = x + 1; y < a; y++)
                        if (!gp5(chi, x, y, a, b, p)) { ok2 = false; break; }
                if (ok2 != ok) { fprintf(stderr, "gp vector mismatch\n"); exit(4); }
            }
#endif
            if (!ok) continue;
            rec(t + 1, q4 + add, q5 + add5);
        }
    }

    void run() {
        for (int i = 0; i < MX; i++) {
            P[i] = 0;
            for (int j = 0; j < MX; j++) {
                qp[i][j] = 0;
                uint16_t m = 0;
                if (i < n && j < n && i != j)
                    for (int w = 0; w < n; w++)
                        if (w != i && w != j && chi[i][j][w] == 1) m |= (uint16_t)(1u << w);
                Bm[i][j] = m;
            }
        }
        rec(0, 0, 0);
    }
};

static vector<Key> readKeys(const string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { fprintf(stderr, "cannot open %s\n", path.c_str()); exit(1); }
    vector<Key> v;
    Key k;
    while (fread(&k, sizeof k, 1, f) == 1) v.push_back(k);
    fclose(f);
    return v;
}

static void writeKeys(const string& path, const vector<Key>& v) {
    FILE* f = fopen(path.c_str(), "wb");
    fwrite(v.data(), sizeof(Key), v.size(), f);
    fclose(f);
}

static Key triangleKey() {
    Chi chi;
    memset(chi, 0, sizeof chi);
    setTriple(chi, 0, 1, 2, 1);
    return canon(chi, 3);
}

struct LevelResult {
    vector<Key> keys;
    ll leaves = 0, passed = 0, minConv = LLONG_MAX;
    map<ll, ll> convHist;
};

static LevelResult extendLevel(const vector<Key>& in, int n, const Params& P, int threads, bool collect = true) {
    ShardedSet set;
    atomic<size_t> next(0);
    atomic<ll> leaves(0), passed(0);
    mutex hm;
    map<ll, ll> hist;
    ll minConv = LLONG_MAX;
    auto worker = [&]() {
        Extender E;
        map<ll, ll> lh;
        ll lmin = LLONG_MAX;
        ll ll_leaves = 0, ll_passed = 0;
        E.onPass = [&](Extender& ex, const ll* cnt, ll conv) {
            Chi c2;
            memcpy(c2, ex.chi, sizeof(Chi));
            if (collect) set.insert(canon(c2, ex.n + 1));
            lh[conv]++;
        };
        while (true) {
            size_t i = next++;
            if (i >= in.size()) break;
            if (in.size() >= 1000 && i % (in.size() / 100) == 0) {
                fprintf(stderr, "progress %zu/%zu at %ld\n", i, in.size(), (long)time(nullptr));
                fflush(stderr);
            }
            Chi chi;
            memset(chi, 0, sizeof chi);
            keyToChi(in[i], n, chi);
            E.leaves = 0;
            E.passed = 0;
            E.minConvSeen = LLONG_MAX;
            E.setup(chi, n, P);
            E.run();
            ll_leaves += E.leaves;
            ll_passed += E.passed;
            lmin = min(lmin, E.minConvSeen);
        }
        leaves += ll_leaves;
        passed += ll_passed;
        lock_guard<mutex> g(hm);
        for (auto& kv : lh) hist[kv.first] += kv.second;
        minConv = min(minConv, lmin);
    };
    vector<thread> th;
    for (int t = 0; t < threads; t++) th.emplace_back(worker);
    for (auto& t : th) t.join();
    LevelResult r;
    if (collect) r.keys = set.toVector();
    r.leaves = leaves;
    r.passed = passed;
    r.minConv = minConv;
    r.convHist = hist;
    return r;
}

static void cmdChain(int argc, char** argv) {
    Params P;
    P.N = atoi(argv[2]);
    P.T = atoll(argv[3]);
    int upto = atoi(argv[4]);
    int threads = atoi(argv[5]);
    string dir = argv[6];
    P.noPrune = (P.T < 0);
    P.X = P.T - (1 + P.N + binom(P.N, 2) + binom(P.N, 3));
    P.finalT = P.T;
    int startLevel = argc > 7 ? atoi(argv[7]) : 3;
    printf("chain N=%d T=%lld X=%lld noPrune=%d upto=%d\n", P.N, P.T, P.X, (int)P.noPrune, upto);
    vector<Key> cur;
    if (startLevel == 3) {
        cur.push_back(triangleKey());
        writeKeys(dir + "/level3.bin", cur);
    } else {
        cur = readKeys(dir + "/level" + to_string(startLevel) + ".bin");
    }
    printf("level %d kept %zu\n", startLevel, cur.size());
    fflush(stdout);
    for (int n = startLevel; n < upto; n++) {
        auto t0 = chrono::steady_clock::now();
        LevelResult r = extendLevel(cur, n, P, threads);
        double secs = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        printf("level %d kept %zu leaves %lld passed %lld minConvAmongLeaves %lld time %.1fs\n", n + 1, r.keys.size(), r.leaves, r.passed, r.minConv, secs);
        if (n + 1 == P.N || P.noPrune) {
            ll mc = LLONG_MAX;
            for (auto& k : r.keys) {
                Chi chi;
                memset(chi, 0, sizeof chi);
                keyToChi(k, n + 1, chi);
                ll cnt[MX + 1];
                convCounts(chi, n + 1, cnt);
                mc = min(mc, convTotal(cnt));
            }
            printf("  min conv among kept classes at level %d: %lld\n", n + 1, r.keys.empty() ? -1 : mc);
        }
        fflush(stdout);
        writeKeys(dir + "/level" + to_string(n + 1) + ".bin", r.keys);
        cur.swap(r.keys);
    }
}

static void cmdCheckList(int argc, char** argv) {
    string path = argv[2];
    int N = atoi(argv[3]);
    ll T = atoll(argv[4]);
    ll finalT = atoll(argv[5]);
    int threads = atoi(argv[6]);
    string outKeys = argv[7];
    ll X = T - (1 + N + binom(N, 2) + binom(N, 3));
    ifstream in(path);
    string line;
    vector<Key> keys;
    ll lines = 0, bad = 0, convMismatch = 0, wFail = 0;
    map<ll, ll> convHist;
    ll maxWnum = 0, Dlast = 1;
    int levelN = 0;
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        int n;
        ll conv;
        string bits;
        ss >> n >> conv >> bits;
        levelN = n;
        lines++;
        auto tr = lexTriples(n);
        if ((ll)bits.size() != (ll)tr.size()) { bad++; continue; }
        Chi chi;
        memset(chi, 0, sizeof chi);
        for (size_t i = 0; i < tr.size(); i++) setTriple(chi, tr[i][0], tr[i][1], tr[i][2], bits[i] == '1' ? 1 : -1);
        if (!validFull(chi, n)) { bad++; continue; }
        ll cnt[MX + 1];
        convCounts(chi, n, cnt);
        ll c = convTotal(cnt);
        if (c != conv) convMismatch++;
        convHist[c]++;
        ll D = 1;
        for (int k = 4; k <= 8 && k <= n; k++) D = lcm(D, binom(n, k));
        ll w = 0;
        for (int k = 4; k <= 8 && k <= n; k++) w += binom(N, k) * (D / binom(n, k)) * cnt[k];
        if (w > X * D) wFail++;
        maxWnum = max(maxWnum, w);
        Dlast = D;
        keys.push_back(canon(chi, n));
    }
    vector<Key> sorted = keys;
    sort(sorted.begin(), sorted.end());
    ll dups = sorted.size() - (unique(sorted.begin(), sorted.end()) - sorted.begin());
    sorted.erase(unique(sorted.begin(), sorted.end()), sorted.end());
    printf("lines %lld invalid %lld convMismatch %lld W>X %lld duplicates %lld distinct %zu\n", lines, bad, convMismatch, wFail, dups, sorted.size());
    printf("max W = %lld/%lld = %.4f (X=%lld)\n", maxWnum, Dlast, (double)maxWnum / Dlast, X);
    for (auto& kv : convHist) printf("  conv %lld : %lld\n", kv.first, kv.second);
    writeKeys(outKeys, sorted);
    if (finalT > 0) {
        Params P;
        P.N = N;
        P.T = T;
        P.X = X;
        P.noPrune = false;
        P.finalT = finalT;
        int n = levelN;
        if (sorted.empty()) return;
        auto t0 = chrono::steady_clock::now();
        LevelResult r = extendLevel(sorted, n, P, threads, true);
        double secs = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        printf("extension to %d with conv <= %lld: classes %zu leaves(after pruning) %lld passed %lld time %.1fs\n", n + 1, finalT, r.keys.size(), r.leaves, r.passed, secs);
        for (auto& kv : r.convHist) printf("  ext conv %lld : %lld labeled extensions\n", kv.first, kv.second);
        map<ll, ll> classHist;
        for (auto& k : r.keys) {
            Chi chi;
            memset(chi, 0, sizeof chi);
            keyToChi(k, n + 1, chi);
            ll cnt[MX + 1];
            convCounts(chi, n + 1, cnt);
            classHist[convTotal(cnt)]++;
        }
        for (auto& kv : classHist) printf("  ext classes conv %lld : %lld\n", kv.first, kv.second);
        writeKeys(outKeys + ".ext", r.keys);
    }
}

static void cmdCompare(int argc, char** argv) {
    vector<Key> a = readKeys(argv[2]), b = readKeys(argv[3]);
    sort(a.begin(), a.end());
    sort(b.begin(), b.end());
    vector<Key> ab, ba;
    set_difference(a.begin(), a.end(), b.begin(), b.end(), back_inserter(ab));
    set_difference(b.begin(), b.end(), a.begin(), a.end(), back_inserter(ba));
    printf("A %zu B %zu A-B %zu B-A %zu\n", a.size(), b.size(), ab.size(), ba.size());
}

static void cmdStats(int argc, char** argv) {
    vector<Key> a = readKeys(argv[2]);
    int n = atoi(argv[3]);
    int N = atoi(argv[4]);
    ll T = atoll(argv[5]);
    ll X = T - (1 + N + binom(N, 2) + binom(N, 3));
    map<ll, ll> hist;
    ll wcount = 0;
    ll D = 1;
    for (int k = 4; k <= 8 && k <= n; k++) D = lcm(D, binom(n, k));
    for (auto& k : a) {
        Chi chi;
        memset(chi, 0, sizeof chi);
        keyToChi(k, n, chi);
        ll cnt[MX + 1];
        convCounts(chi, n, cnt);
        hist[convTotal(cnt)]++;
        ll w = 0;
        for (int kk = 4; kk <= 8 && kk <= n; kk++) w += binom(N, kk) * (D / binom(n, kk)) * cnt[kk];
        if (w <= X * D) wcount++;
    }
    printf("n=%d classes %zu with W_n<=X(N=%d,T=%lld,X=%lld): %lld\n", n, a.size(), N, T, X, wcount);
    int shown = 0;
    for (auto& kv : hist) {
        if (shown++ < 8) printf("  conv %lld : %lld\n", kv.first, kv.second);
    }
}

static void cmdPoints(int argc, char** argv) {
    string path = argv[2];
    int N = atoi(argv[3]);
    ll T = atoll(argv[4]);
    string keysPath = argc > 5 ? argv[5] : "";
    ll X = T - (1 + N + binom(N, 2) + binom(N, 3));
    vector<Key> listKeys;
    if (!keysPath.empty()) {
        listKeys = readKeys(keysPath);
        sort(listKeys.begin(), listKeys.end());
    }
    ifstream in(path);
    string line;
    ll sets = 0, wOk = 0, inList = 0;
    set<Key> distinctOk;
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        int n;
        ss >> n;
        vector<ll> x(n), y(n);
        for (int i = 0; i < n; i++) ss >> x[i] >> y[i];
        Chi chi;
        memset(chi, 0, sizeof chi);
        bool coll = false;
        for (int a = 0; a < n; a++)
            for (int b = a + 1; b < n; b++)
                for (int c = b + 1; c < n; c++) {
                    __int128 d = (__int128)(x[b] - x[a]) * (y[c] - y[a]) - (__int128)(y[b] - y[a]) * (x[c] - x[a]);
                    if (d == 0) coll = true;
                    setTriple(chi, a, b, c, d > 0 ? 1 : -1);
                }
        sets++;
        if (coll) { printf("set %lld collinear\n", sets); continue; }
        if (!validFull(chi, n)) { printf("set %lld INVALID chirotope from points\n", sets); continue; }
        ll cnt[MX + 1];
        convCounts(chi, n, cnt);
        ll D = 1;
        for (int k = 4; k <= 8 && k <= n; k++) D = lcm(D, binom(n, k));
        ll w = 0;
        for (int k = 4; k <= 8 && k <= n; k++) w += binom(N, k) * (D / binom(n, k)) * cnt[k];
        bool ok = w <= X * D;
        Key k = canon(chi, n);
        bool found = !listKeys.empty() && binary_search(listKeys.begin(), listKeys.end(), k);
        if (ok) wOk++;
        if (found) inList++;
        if (ok) distinctOk.insert(k);
        printf("set %lld n=%d conv=%lld c4..c8=%lld,%lld,%lld,%lld,%lld W=%.4f Wok=%d inList=%d\n", sets, n, convTotal(cnt), cnt[4], cnt[5], cnt[6], cnt[7], cnt[8], (double)w / D, (int)ok, (int)found);
    }
    printf("sets %lld Wok %lld inList %lld distinctWokClasses %zu\n", sets, wOk, inList, distinctOk.size());
}

static void cmdTest5(int argc, char** argv) {
    auto tr = lexTriples(5);
    set<int> valid;
    for (int mask = 0; mask < (1 << 10); mask++) {
        Chi chi;
        memset(chi, 0, sizeof chi);
        for (int i = 0; i < 10; i++) setTriple(chi, tr[i][0], tr[i][1], tr[i][2], (mask >> i & 1) ? 1 : -1);
        if (validFull(chi, 5)) valid.insert(mask);
    }
    mt19937_64 rng(12345);
    set<int> real;
    map<int, set<int>> convByMask;
    for (int it = 0; it < 2000000; it++) {
        ll x[5], y[5];
        for (int i = 0; i < 5; i++) { x[i] = (ll)(rng() % 2001) - 1000; y[i] = (ll)(rng() % 2001) - 1000; }
        int mask = 0;
        bool coll = false;
        for (int i = 0; i < 10; i++) {
            int a = tr[i][0], b = tr[i][1], c = tr[i][2];
            ll d = (x[b] - x[a]) * (y[c] - y[a]) - (y[b] - y[a]) * (x[c] - x[a]);
            if (d == 0) coll = true;
            if (d > 0) mask |= 1 << i;
        }
        if (!coll) real.insert(mask);
    }
    int both = 0;
    for (int m : valid) if (real.count(m)) both++;
    printf("test5: valid(GP+acyclic) %zu realizable(sampled) %zu common %d\n", valid.size(), real.size(), both);
    set<int> all4valid;
    auto tr4 = lexTriples(4);
    int acyc4 = 0;
    for (int mask = 0; mask < 16; mask++) {
        Chi chi;
        memset(chi, 0, sizeof chi);
        for (int i = 0; i < 4; i++) setTriple(chi, tr4[i][0], tr4[i][1], tr4[i][2], (mask >> i & 1) ? 1 : -1);
        if (validFull(chi, 4)) acyc4++;
    }
    printf("test4: acyclic labeled 4-point chirotopes %d (expected 14)\n", acyc4);
}

static void cmdRandPoints(int argc, char** argv) {
    int n = atoi(argv[2]);
    int count = atoi(argv[3]);
    int range = atoi(argv[4]);
    mt19937_64 rng(atoi(argv[5]));
    for (int it = 0; it < count; it++) {
        printf("%d", n);
        for (int i = 0; i < n; i++) printf(" %lld %lld", (ll)(rng() % range), (ll)(rng() % range));
        printf("\n");
    }
}

static void cmdSample(int argc, char** argv) {
    vector<Key> a = readKeys(argv[2]);
    size_t k = atoll(argv[3]);
    mt19937_64 rng(atoll(argv[4]));
    size_t skip = argc > 6 ? atoll(argv[6]) : 0;
    shuffle(a.begin(), a.end(), rng);
    if (a.size() > skip + k) a.resize(skip + k);
    a.erase(a.begin(), a.begin() + min(skip, a.size()));
    sort(a.begin(), a.end());
    writeKeys(argv[5], a);
    printf("sampled %zu\n", a.size());
}

static void cmdDeleteCheck(int argc, char** argv) {
    vector<Key> child = readKeys(argv[2]);
    int n = atoi(argv[3]);
    vector<Key> parent = readKeys(argv[4]);
    sort(parent.begin(), parent.end());
    int N = atoi(argv[5]);
    ll T = atoll(argv[6]);
    ll X = T - (1 + N + binom(N, 2) + binom(N, 3));
    int m = n - 1;
    ll D = 1;
    for (int k = 4; k <= 8 && k <= m; k++) D = lcm(D, binom(m, k));
    ll withKeptParent = 0, withWokDeletion = 0, wokNotInParent = 0;
    for (auto& key : child) {
        Chi chi;
        memset(chi, 0, sizeof chi);
        keyToChi(key, n, chi);
        bool anyKept = false, anyWok = false;
        for (int v = 0; v < n; v++) {
            Chi sub;
            memset(sub, 0, sizeof sub);
            int idx[MX], q = 0;
            for (int i = 0; i < n; i++)
                if (i != v) idx[q++] = i;
            for (int a = 0; a < m; a++)
                for (int b = a + 1; b < m; b++)
                    for (int c = b + 1; c < m; c++) setTriple(sub, a, b, c, chi[idx[a]][idx[b]][idx[c]]);
            ll cnt[MX + 1];
            convCounts(sub, m, cnt);
            ll w = 0;
            for (int k = 4; k <= 8 && k <= m; k++) w += binom(N, k) * (D / binom(m, k)) * cnt[k];
            bool wok = w <= X * D;
            if (!wok) continue;
            anyWok = true;
            Key pk = canon(sub, m);
            if (binary_search(parent.begin(), parent.end(), pk)) anyKept = true;
            else wokNotInParent++;
        }
        if (anyWok) withWokDeletion++;
        if (anyKept) withKeptParent++;
    }
    printf("children %zu with a W-ok deletion %lld with a deletion in parent set %lld; W-ok deletions missing from parent set %lld\n", child.size(), withWokDeletion, withKeptParent, wokNotInParent);
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    string cmd = argv[1];
    if (cmd == "chain") cmdChain(argc, argv);
    else if (cmd == "checklist") cmdCheckList(argc, argv);
    else if (cmd == "compare") cmdCompare(argc, argv);
    else if (cmd == "stats") cmdStats(argc, argv);
    else if (cmd == "points") cmdPoints(argc, argv);
    else if (cmd == "test5") cmdTest5(argc, argv);
    else if (cmd == "sample") cmdSample(argc, argv);
    else if (cmd == "deletecheck") cmdDeleteCheck(argc, argv);
    else if (cmd == "randpoints") cmdRandPoints(argc, argv);
    return 0;
}
