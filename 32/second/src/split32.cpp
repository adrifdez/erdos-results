#include <bits/stdc++.h>
using namespace std;
typedef uint64_t u64;

constexpr int CW = 4;
constexpr int FW = 12;
constexpr int MAXT = 3 * 64 * CW;
constexpr int MAXR = 24;
constexpr int MAXD = 64;

static inline int pc(u64 x) { return __builtin_popcountll(x); }

bool brokenBound = false;
bool noExclusion = false;
bool noCross = false;

struct ClassSet {
    u64 w[3][CW];
};

struct Geometry {
    int X = 0, T = 0;
    vector<ClassSet> cov;
    vector<array<u64, FW>> flatCov, candMask;
    void build(int x, const vector<char>& isPrime) {
        X = x;
        T = X >= 3 ? (X - 1) / 2 : 0;
        if (T > MAXT) { fprintf(stderr, "N too large\n"); exit(2); }
        cov.assign(max(T, 1), ClassSet{});
        flatCov.assign(max(T, 1), array<u64, FW>{});
        candMask.assign(max(T, 1), array<u64, FW>{});
        for (auto& c : cov) memset(&c, 0, sizeof c);
        vector<int> Q;
        for (int p = 3; p <= X; p += 2) if (isPrime[p]) Q.push_back((p - 3) / 2);
        for (int u = 0; u < T; u++) {
            for (int q : Q) {
                int t = u + q;
                if (t >= T) break;
                cov[u].w[t % 3][(t / 3) >> 6] |= 1ULL << ((t / 3) & 63);
                flatCov[u][t >> 6] |= 1ULL << (t & 63);
                candMask[t][u >> 6] |= 1ULL << (u & 63);
            }
        }
    }
};

struct USet {
    ClassSet c;
    u64 f[FW];
    void clear() { memset(this, 0, sizeof *this); }
    void fill(int T) {
        clear();
        for (int t = 0; t < T; t++) add(t);
    }
    void add(int t) {
        c.w[t % 3][(t / 3) >> 6] |= 1ULL << ((t / 3) & 63);
        f[t >> 6] |= 1ULL << (t & 63);
    }
    void remove(int t) {
        c.w[t % 3][(t / 3) >> 6] &= ~(1ULL << ((t / 3) & 63));
        f[t >> 6] &= ~(1ULL << (t & 63));
    }
    bool has(int t) const { return (f[t >> 6] >> (t & 63)) & 1; }
    void minus(const Geometry& G, int u) {
        if (u < 0 || u >= G.T) return;
        const ClassSet& cu = G.cov[u];
        for (int k = 0; k < 3; k++) for (int i = 0; i < CW; i++) c.w[k][i] &= ~cu.w[k][i];
        for (int i = 0; i < FW; i++) f[i] &= ~G.flatCov[u][i];
    }
    void counts(int Uc[3]) const {
        for (int k = 0; k < 3; k++) { Uc[k] = 0; for (int i = 0; i < CW; i++) Uc[k] += pc(c.w[k][i]); }
    }
    int size() const { int s = 0; for (int i = 0; i < FW; i++) s += pc(f[i]); return s; }
};

struct Tops {
    int r;
    int t1[3][MAXR], t2[3][MAXR], t3[3][MAXR], tT[3][MAXR];
    void init(int rr) {
        r = rr;
        for (int d = 0; d < 3; d++) for (int i = 0; i < r; i++) t1[d][i] = t2[d][i] = t3[d][i] = tT[d][i] = 0;
    }
    static inline void ins(int* tp, int r, int v) {
        if (v <= tp[r - 1]) return;
        int i = r - 1;
        while (i > 0 && tp[i - 1] < v) { tp[i] = tp[i - 1]; i--; }
        tp[i] = v;
    }
    inline void add(int d, int g1, int g2, int g3) {
        ins(t1[d], r, g1); ins(t2[d], r, g2); ins(t3[d], r, g3); ins(tT[d], r, g1 + g2 + g3);
    }
    bool feasible(int b, const int Uc[3]) const {
        int Usum = Uc[0] + Uc[1] + Uc[2];
        if (r == 0) return Usum <= b;
        int K1[3][MAXR + 1], K2[3][MAXR + 1], K3[3][MAXR + 1], KT[3][MAXR + 1];
        for (int d = 0; d < 3; d++) {
            K1[d][0] = K2[d][0] = K3[d][0] = KT[d][0] = 0;
            for (int i = 0; i < r; i++) {
                K1[d][i + 1] = K1[d][i] + t1[d][i];
                K2[d][i + 1] = K2[d][i] + t2[d][i];
                K3[d][i + 1] = K3[d][i] + t3[d][i];
                KT[d][i + 1] = KT[d][i] + tT[d][i];
            }
        }
        int s1 = brokenBound ? 1 : 2, s2 = brokenBound ? 2 : 1;
        for (int n0 = 0; n0 <= r; n0++) for (int n1 = 0; n0 + n1 <= r; n1++) {
            int n[3] = {n0, n1, r - n0 - n1};
            int tot = Usum - KT[0][n[0]] - KT[1][n[1]] - KT[2][n[2]];
            if (tot > b) continue;
            int def = 0;
            for (int c = 0; c < 3; c++) {
                int a = (c + s1) % 3, e = (c + s2) % 3;
                int cv = K1[a][n[a]] + K2[e][n[e]] + K3[c][n[c]];
                if (Uc[c] > cv) def += Uc[c] - cv;
            }
            if (def <= b) return true;
        }
        return false;
    }
};

static inline void shiftGains(const Geometry& G, const USet& U, int u, int& g1, int& g2, int& g3) {
    int d = u % 3, c1 = (d + 1) % 3, c2 = (d + 2) % 3;
    const ClassSet& cu = G.cov[u];
    g1 = 0; g2 = 0;
    for (int k = 0; k < CW; k++) { g1 += pc(U.c.w[c1][k] & cu.w[c1][k]); g2 += pc(U.c.w[c2][k] & cu.w[c2][k]); }
    int v = u / 3;
    g3 = (U.c.w[d][v >> 6] >> (v & 63)) & 1;
}

bool boundAll(const Geometry& G, const USet& U, int r, int b) {
    int Uc[3]; U.counts(Uc);
    int Usum = Uc[0] + Uc[1] + Uc[2];
    if (Usum <= b) return true;
    if (r <= 0) return false;
    Tops tp; tp.init(min(r, MAXR));
    if (r > MAXR) return true;
    for (int u = 0; u < G.T; u++) {
        int g1, g2, g3; shiftGains(G, U, u, g1, g2, g3);
        if (g1 + g2 + g3) tp.add(u % 3, g1, g2, g3);
    }
    return tp.feasible(b, Uc);
}

struct Leaf {
    vector<int> shifts;
    vector<int> holes;
    int extra;
};

struct Engine {
    const Geometry* G = nullptr;
    const Geometry* P = nullptr;
    int dS = 0, dH = 0;
    int partnerBudget = 0;
    int crossR = 2;
    bool existenceOnly = false;
    bool stop = false;
    long long nodes = 0, leaves = 0;
    vector<int> chosen, holes, forcedP;
    vector<unsigned char> forbidden;
    vector<int> act, gT;
    vector<int> actCount;
    vector<USet> Us, Ps;
    vector<int> prefix;
    int listDepth = -1;
    vector<string> listed;
    vector<int> path;
    function<bool(Engine&, int depth, int extra)> onLeaf;

    void init(const Geometry* g, const Geometry* p) {
        G = g; P = p;
        forbidden.assign(MAXT, 0);
        act.assign((size_t)MAXD * MAXT, 0);
        gT.assign((size_t)MAXD * MAXT, 0);
        actCount.assign(MAXD, 0);
        Us.assign(MAXD, USet{});
        Ps.assign(MAXD, USet{});
    }

    string pathString() const {
        string s;
        for (size_t i = 0; i < path.size(); i++) {
            if (i) s += '/';
            s += path[i] < 0 ? string("h") : to_string(path[i]);
        }
        return s.empty() ? string(".") : s;
    }

    void start(const USet& U0, const USet& P0, int r, int b) {
        Us[0] = U0;
        Ps[0] = P0;
        actCount[0] = G->T;
        for (int u = 0; u < G->T; u++) act[u] = u;
        Us[1] = U0; Ps[1] = P0;
        dfs(1, r, b, true);
    }

    bool partnerOk(int depth, int r) {
        if (!P) return true;
        int rP = partnerBudget - (int)forcedP.size();
        if (rP < 0) return false;
        return boundAll(*P, Ps[depth], rP, r);
    }

    void leaf(int depth, int extra) {
        leaves++;
        if (onLeaf && onLeaf(*this, depth, extra)) stop = true;
    }

    void enterChild(int depth, int u, int ci) {
        USet& V = Us[depth + 1];
        V = Us[depth]; V.minus(*G, u);
        if (P) { Ps[depth + 1] = Ps[depth]; int pt = u + dS; if (pt >= 0 && pt < P->T) Ps[depth + 1].remove(pt); }
        chosen.push_back(u);
        path.push_back(ci);
    }

    void leaveChild() {
        path.pop_back();
        chosen.pop_back();
    }

    void lastLevel(int depth, int b, int Usum, int candStart, int nc) {
        const USet& U = Us[depth];
        int* cact = &act[(size_t)depth * MAXT];
        int* cg = &gT[(size_t)depth * MAXT];
        int na = actCount[depth];
        int maxCand = 0;
        for (int ci = 0; ci < nc; ci++) maxCand = max(maxCand, -candBufRef()[candStart + ci].first);
        int floorTh = max(1, Usum - maxCand - b);
        byGain.clear();
        for (int i = 0; i < na; i++) if (cg[i] >= floorTh) byGain.push_back({-cg[i], cact[i]});
        sort(byGain.begin(), byGain.end());
        for (int ci = 0; ci < nc && !stop; ci++) {
            int u1 = candBufRef()[candStart + ci].second;
            nodes++;
            u64 V[FW];
            int s1 = 0;
            for (int w = 0; w < FW; w++) { V[w] = U.f[w] & ~G->flatCov[u1][w]; s1 += pc(V[w]); }
            int th = max(1, s1 - b);
            bool entered = false;
            if (s1 <= b) {
                enterChild(depth, u1, ci); entered = true;
                leaf(depth + 1, -1);
            }
            for (size_t i = 0; i < byGain.size() && !stop; i++) {
                if (-byGain[i].first < th) break;
                int u2 = byGain[i].second;
                if (u2 == u1 || forbidden[u2]) continue;
                int g = 0;
                const auto& fc = G->flatCov[u2];
                for (int w = 0; w < FW; w++) g += pc(V[w] & fc[w]);
                if (g < th) continue;
                if (!entered) { enterChild(depth, u1, ci); entered = true; }
                leaf(depth + 1, u2);
            }
            if (entered) leaveChild();
            forbidden[u1] = 1;
        }
        int best = holeTarget;
        if (b > 0 && !stop) {
            USet& W = Us[depth + 1];
            W = U; W.remove(best);
            if (P) { Ps[depth + 1] = Ps[depth]; Ps[depth + 1].minus(*P, best + dH); forcedP.push_back(best + dH); }
            holes.push_back(best);
            path.push_back(-1);
            dfs(depth + 1, 2, b - 1, true);
            path.pop_back();
            holes.pop_back();
            if (P) forcedP.pop_back();
        }
        auto& cb = candBufRef();
        for (int ci = 0; ci < nc; ci++) forbidden[cb[candStart + ci].second] = 0;
        cb.resize(candStart);
    }

    static vector<pair<int, int>>& candBufRef() {
        static thread_local vector<pair<int, int>> buf;
        return buf;
    }

    int holeTarget = -1;
    vector<pair<int, int>> byGain;

    void dfs(int depth, int r, int b, bool holesChanged) {
        if (stop) return;
        nodes++;
        USet& U = Us[depth];
        int Uc[3]; U.counts(Uc);
        int Usum = Uc[0] + Uc[1] + Uc[2];
        bool listing = listDepth >= 0;
        int pd = depth - 1;
        bool replaying = pd < (int)prefix.size();
        if (Usum == 0 || r == 0) {
            if (Usum > b) return;
            if (listing) { listed.push_back(pathString()); return; }
            leaf(depth, -1);
            return;
        }
        if (depth + 2 >= MAXD) { fprintf(stderr, "depth overflow\n"); exit(3); }
        int* pact = &act[(size_t)(depth - 1) * MAXT];
        int pn = actCount[depth - 1];
        int* cact = &act[(size_t)depth * MAXT];
        int* cg = &gT[(size_t)depth * MAXT];
        Tops tp; tp.init(min(r, MAXR));
        int na = 0;
        for (int i = 0; i < pn; i++) {
            int u = pact[i];
            if (forbidden[u]) continue;
            int g1, g2, g3; shiftGains(*G, U, u, g1, g2, g3);
            int g = g1 + g2 + g3;
            if (!g) continue;
            cact[na] = u; cg[na] = g; na++;
            if (r <= MAXR) tp.add(u % 3, g1, g2, g3);
        }
        actCount[depth] = na;
        if (r <= MAXR && !tp.feasible(b, Uc)) return;
        if (r >= 2 && r <= MAXR && !noExclusion) {
            int ia = 0, ib = 0, ic = 0, others = 0;
            for (int k = 0; k < r - 1; k++) {
                int va = tp.tT[0][ia], vb = tp.tT[1][ib], vc = tp.tT[2][ic];
                if (va >= vb && va >= vc) { others += va; ia++; }
                else if (vb >= vc) { others += vb; ib++; }
                else { others += vc; ic++; }
            }
            int thr = Usum - b - others;
            if (thr > 1) {
                int m = 0;
                for (int i = 0; i < na; i++) if (cg[i] >= thr) { cact[m] = cact[i]; cg[m] = cg[i]; m++; }
                na = m;
                actCount[depth] = na;
            }
        }
        if (P && !noCross && (holesChanged || r <= crossR) && !partnerOk(depth, r)) return;
        if (listing && (r <= 2 || pd == listDepth)) { listed.push_back(pathString()); return; }
        if (r == 1 && !replaying) {
            if (Usum <= b) { leaf(depth, -1); if (stop) return; }
            for (int i = 0; i < na && !stop; i++) if (cg[i] >= Usum - b) leaf(depth, cact[i]);
            return;
        }
        u64 actMask[FW];
        memset(actMask, 0, sizeof actMask);
        for (int i = 0; i < na; i++) actMask[cact[i] >> 6] |= 1ULL << (cact[i] & 63);
        int best = -1, bestCnt = INT_MAX, scanned = 0, zeroCnt = 0;
        int scanLimit = Usum <= 64 ? Usum : 32;
        for (int k = 0; k < FW && scanned < scanLimit; k++) {
            u64 x = U.f[k];
            while (x && scanned < scanLimit) {
                int t = k * 64 + __builtin_ctzll(x); x &= x - 1; scanned++;
                int cnt = 0;
                const auto& cm = G->candMask[t];
                for (int j = 0; j <= (t >> 6); j++) cnt += pc(cm[j] & actMask[j]);
                if (cnt == 0) zeroCnt++;
                if (cnt < bestCnt) { bestCnt = cnt; best = t; }
            }
        }
        if (zeroCnt > b) return;
        auto& candBuf = candBufRef();
        int candStart = (int)candBuf.size();
        const auto& cm = G->candMask[best];
        for (int i = 0; i < na; i++) {
            int u = cact[i];
            if ((cm[u >> 6] >> (u & 63)) & 1) candBuf.push_back({-cg[i], u});
        }
        int candEnd = (int)candBuf.size();
        sort(candBuf.begin() + candStart, candBuf.begin() + candEnd);
        int nc = candEnd - candStart;
        if (r == 2 && !replaying) {
            holeTarget = best;
            lastLevel(depth, b, Usum, candStart, nc);
            return;
        }
        int want = replaying ? prefix[pd] : INT_MIN;
        for (int ci = 0; ci < nc && !stop; ci++) {
            int u = candBuf[candStart + ci].second;
            if (!replaying || want == ci) {
                USet& V = Us[depth + 1];
                V = U; V.minus(*G, u);
                if (P) { Ps[depth + 1] = Ps[depth]; int pt = u + dS; if (pt >= 0 && pt < P->T) Ps[depth + 1].remove(pt); }
                chosen.push_back(u);
                path.push_back(ci);
                dfs(depth + 1, r - 1, b, false);
                path.pop_back();
                chosen.pop_back();
            }
            forbidden[u] = 1;
        }
        if (b > 0 && !stop && (!replaying || want == -1)) {
            USet& V = Us[depth + 1];
            V = U; V.remove(best);
            if (P) { Ps[depth + 1] = Ps[depth]; Ps[depth + 1].minus(*P, best + dH); forcedP.push_back(best + dH); }
            holes.push_back(best);
            path.push_back(-1);
            dfs(depth + 1, r, b - 1, true);
            path.pop_back();
            holes.pop_back();
            if (P) forcedP.pop_back();
        }
        for (int ci = 0; ci < nc; ci++) forbidden[candBuf[candStart + ci].second] = 0;
        candBuf.resize(candStart);
    }
};

struct Problem {
    int N, k;
    vector<char> isPrime;
    Geometry GA, GB;
    void setup(int n, int kk) {
        N = n; k = kk;
        isPrime.assign(N + 2, 1);
        isPrime[0] = 0; if (N + 1 >= 1) isPrime[1] = 0;
        for (long i = 2; i * i <= N + 1; i++) if (isPrime[i]) for (long j = i * i; j <= N + 1; j += i) isPrime[j] = 0;
        int XA = (N % 2) ? N : N - 1;
        int XB = (N % 2) ? N - 2 : N - 1;
        GA.build(XA, isPrime);
        GB.build(XB, isPrime);
    }
    bool verify(const vector<int>& A) const {
        if ((int)A.size() > k) return false;
        for (int n = 2; n <= N; n++) {
            bool ok = false;
            for (int a : A) { int p = n - a; if (p >= 2 && isPrime[p]) { ok = true; break; } }
            if (!ok) return false;
        }
        return true;
    }
};

struct SplitResult {
    long long outerNodes = 0, outerLeaves = 0, innerRuns = 0, innerNodes = 0;
    bool found = false;
    vector<int> cover;
    vector<string> pieces;
};

SplitResult runSplit(const Problem& pr, int j, const vector<int>* prefix, int listDepth, int crossR) {
    SplitResult res;
    int k = pr.k;
    if (j < 1 || j > k) return res;
    bool outerA = j <= k - j;
    const Geometry& GO = outerA ? pr.GA : pr.GB;
    const Geometry& GP = outerA ? pr.GB : pr.GA;
    int outerBudget = outerA ? j : k - j;
    int partnerBudget = outerA ? k - j : j;
    int dS = outerA ? -1 : 0;
    int dH = outerA ? 0 : 1;
    Engine E;
    E.init(&GO, &GP);
    E.dS = dS; E.dH = dH; E.partnerBudget = partnerBudget; E.crossR = crossR;
    if (prefix) E.prefix = *prefix;
    E.listDepth = listDepth;
    USet U0; U0.fill(GO.T);
    USet P0; P0.fill(GP.T);
    int r0 = outerBudget;
    if (outerA) {
        U0.minus(GO, 0);
        E.chosen.push_back(0);
        r0--;
    } else {
        P0.minus(GP, 0);
        E.forcedP.push_back(0);
    }
    if (r0 < 0) return res;
    int b0 = partnerBudget - (int)E.forcedP.size();
    if (b0 < 0) return res;
    Engine I;
    I.init(&GP, nullptr);
    E.onLeaf = [&](Engine& e, int depth, int extra) -> bool {
        vector<int> H = e.holes;
        const USet& U = e.Us[depth];
        for (int w = 0; w < FW; w++) {
            u64 x = U.f[w];
            if (extra >= 0) x &= ~GO.flatCov[extra][w];
            while (x) { H.push_back(w * 64 + __builtin_ctzll(x)); x &= x - 1; }
        }
        vector<int> S = e.chosen;
        if (extra >= 0) S.push_back(extra);
        vector<int> F = e.forcedP;
        for (size_t i = e.holes.size(); i < H.size(); i++) F.push_back(H[i] + dH);
        int rP = partnerBudget - (int)F.size();
        if (rP < 0) return false;
        USet PU = e.Ps[depth];
        if (extra >= 0) { int pt = extra + dS; if (pt >= 0 && pt < GP.T) PU.remove(pt); }
        for (size_t i = e.holes.size(); i < H.size(); i++) PU.minus(GP, H[i] + dH);
        int pads = outerBudget - (int)S.size();
        res.innerRuns++;
        I.stop = false;
        I.existenceOnly = true;
        I.chosen.clear(); I.holes.clear(); I.path.clear();
        bool got = false;
        vector<int> innerS, innerH;
        I.onLeaf = [&](Engine& ie, int idepth, int iextra) -> bool {
            innerS = ie.chosen;
            if (iextra >= 0) innerS.push_back(iextra);
            innerH = ie.holes;
            const USet& IU = ie.Us[idepth];
            for (int w = 0; w < FW; w++) {
                u64 x = IU.f[w];
                if (iextra >= 0) x &= ~GP.flatCov[iextra][w];
                while (x) { innerH.push_back(w * 64 + __builtin_ctzll(x)); x &= x - 1; }
            }
            got = true;
            return true;
        };
        long long before = I.nodes;
        I.start(PU, USet{}, rP, pads);
        res.innerNodes += I.nodes - before;
        if (!got) return false;
        vector<int> outerShiftVals, partnerShiftVals;
        for (int u : S) outerShiftVals.push_back(2 * u);
        for (int t : innerH) outerShiftVals.push_back(2 * (t - dS));
        for (int u : F) partnerShiftVals.push_back(2 * u);
        for (int u : innerS) partnerShiftVals.push_back(2 * u);
        vector<int> A;
        if (outerA) {
            for (int v : outerShiftVals) A.push_back(v);
            for (int v : partnerShiftVals) A.push_back(v + 1);
        } else {
            for (int v : outerShiftVals) A.push_back(v + 1);
            for (int v : partnerShiftVals) A.push_back(v);
        }
        sort(A.begin(), A.end());
        A.erase(unique(A.begin(), A.end()), A.end());
        if (!pr.verify(A)) {
            fprintf(stderr, "internal error: produced set fails verification\n");
            exit(4);
        }
        res.found = true;
        res.cover = A;
        return true;
    };
    E.start(U0, P0, r0, b0);
    res.outerNodes = E.nodes;
    res.outerLeaves = E.leaves;
    res.pieces = E.listed;
    return res;
}

vector<int> parsePath(const string& s) {
    vector<int> p;
    if (s == "." || s.empty()) return p;
    stringstream ss(s);
    string tok;
    while (getline(ss, tok, '/')) p.push_back(tok == "h" ? -1 : stoi(tok));
    return p;
}

string coverString(const vector<int>& A) {
    string s;
    for (size_t i = 0; i < A.size(); i++) { if (i) s += ','; s += to_string(A[i]); }
    return s;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage:\n  split32 decide N k [crossR]\n  split32 pieces N k j depth [crossR]\n  split32 run N k j path [crossR]\n  split32 serve N k [crossR]   (stdin lines: j path)\n  options: --broken --no-exclusion --no-cross\n");
        return 1;
    }
    vector<string> args;
    for (int i = 1; i < argc; i++) {
        string a = argv[i];
        if (a == "--broken") brokenBound = true;
        else if (a == "--no-exclusion") noExclusion = true;
        else if (a == "--no-cross") noCross = true;
        else args.push_back(a);
    }
    string mode = args[0];
    auto t0 = chrono::steady_clock::now();
    auto secs = [&]() { return chrono::duration<double>(chrono::steady_clock::now() - t0).count(); };
    if (mode == "decide") {
        int N = stoi(args[1]), k = stoi(args[2]);
        int crossR = args.size() > 3 ? stoi(args[3]) : 2;
        Problem pr; pr.setup(N, k);
        long long totOuter = 0, totInner = 0;
        if (N < 2) { printf("decide N=%d k=%d result=cover cover= nodes=0 secs=0\n", N, k); return 0; }
        vector<int> order;
        for (int j = 1; j <= k; j++) order.push_back(j);
        stable_sort(order.begin(), order.end(), [&](int a, int b) { return abs(2 * a - k) < abs(2 * b - k); });
        for (int j : order) {
            SplitResult r = runSplit(pr, j, nullptr, -1, crossR);
            totOuter += r.outerNodes; totInner += r.innerNodes;
            printf("split N=%d k=%d j=%d outer_nodes=%lld outer_leaves=%lld inner_runs=%lld inner_nodes=%lld found=%d secs=%.3f\n", N, k, j, r.outerNodes, r.outerLeaves, r.innerRuns, r.innerNodes, (int)r.found, secs());
            fflush(stdout);
            if (r.found) {
                printf("decide N=%d k=%d result=cover cover=%s nodes=%lld secs=%.3f\n", N, k, coverString(r.cover).c_str(), totOuter + totInner, secs());
                return 0;
            }
        }
        printf("decide N=%d k=%d result=none nodes=%lld secs=%.3f\n", N, k, totOuter + totInner, secs());
        return 0;
    }
    if (mode == "pieces") {
        int N = stoi(args[1]), k = stoi(args[2]), j = stoi(args[3]), depth = stoi(args[4]);
        int crossR = args.size() > 5 ? stoi(args[5]) : 2;
        Problem pr; pr.setup(N, k);
        SplitResult r = runSplit(pr, j, nullptr, depth, crossR);
        for (auto& s : r.pieces) printf("%s\n", s.c_str());
        fprintf(stderr, "pieces=%zu listing_nodes=%lld\n", r.pieces.size(), r.outerNodes);
        return 0;
    }
    if (mode == "serve") {
        int N = stoi(args[1]), k = stoi(args[2]);
        int crossR = args.size() > 3 ? stoi(args[3]) : 2;
        Problem pr; pr.setup(N, k);
        char line[4096];
        while (fgets(line, sizeof line, stdin)) {
            int j; char ps[4000];
            if (sscanf(line, "%d %3999s", &j, ps) != 2) continue;
            auto ts = chrono::steady_clock::now();
            vector<int> p = parsePath(ps);
            SplitResult r = runSplit(pr, j, &p, -1, crossR);
            double el = chrono::duration<double>(chrono::steady_clock::now() - ts).count();
            printf("piece N=%d k=%d j=%d path=%s outer_nodes=%lld outer_leaves=%lld inner_runs=%lld inner_nodes=%lld result=%s cover=%s secs=%.3f\n",
                   N, k, j, ps, r.outerNodes, r.outerLeaves, r.innerRuns, r.innerNodes, r.found ? "cover" : "none",
                   r.found ? coverString(r.cover).c_str() : "-", el);
            fflush(stdout);
        }
        return 0;
    }
    if (mode == "run") {
        int N = stoi(args[1]), k = stoi(args[2]), j = stoi(args[3]);
        string ps = args[4];
        int crossR = args.size() > 5 ? stoi(args[5]) : 2;
        Problem pr; pr.setup(N, k);
        vector<int> p = parsePath(ps);
        SplitResult r = runSplit(pr, j, &p, -1, crossR);
        printf("piece N=%d k=%d j=%d path=%s outer_nodes=%lld outer_leaves=%lld inner_runs=%lld inner_nodes=%lld result=%s cover=%s secs=%.3f\n",
               N, k, j, ps.c_str(), r.outerNodes, r.outerLeaves, r.innerRuns, r.innerNodes, r.found ? "cover" : "none",
               r.found ? coverString(r.cover).c_str() : "-", secs());
        return 0;
    }
    fprintf(stderr, "unknown mode\n");
    return 1;
}
