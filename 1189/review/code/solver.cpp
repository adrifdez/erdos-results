#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64;

static int breakMode = 0;
static bool noSymmetry = false;
static unsigned long long progressEvery = 0;
static bool verboseN = false;
static bool countOnly = false;
static vector<unsigned long long> c0Hist(5000, 0);

static long gcdl(long a, long b) { return b ? gcdl(b, a % b) : a; }
static long lcml(long a, long b) { return a / gcdl(a, b) * b; }

static vector<pair<long, int>> factorize(long n) {
    vector<pair<long, int>> f;
    for (long p = 2; p * p <= n; ++p) {
        if (n % p) continue;
        int e = 0;
        while (n % p == 0) { n /= p; ++e; }
        f.push_back({p, e});
    }
    if (n > 1) f.push_back({n, 1});
    return f;
}

static int vp(long n, long p) {
    int e = 0;
    while (n % p == 0) { n /= p; ++e; }
    return e;
}

struct Bits {
    vector<u64> w;
    void init(size_t nbits) { w.assign((nbits + 63) / 64, 0); }
    void set(size_t i) { w[i >> 6] |= 1ULL << (i & 63); }
    bool get(size_t i) const { return (w[i >> 6] >> (i & 63)) & 1; }
};

struct Stats {
    u64 a0Leaves = 0;
    u64 distinctC0 = 0;
    u64 nProblemsRootPruned = 0;
    u64 nNodes = 0;
    u64 nProblemsSolved = 0;
};

static Stats stats;

struct NSolver {
    int nMod = 0;
    int nPts = 0;
    int nWords = 0;
    vector<long> mods;
    vector<long> dpart;
    vector<long> m0part;
    vector<vector<u64>> masks;
    vector<vector<int>> classOfPoint;
    vector<int> assigned;
    vector<vector<char>> forbidden;
    vector<u64> uncovered;
    u64 nodeLimit = 0;
    bool aborted = false;

    void build(const vector<long>& nmods, long P, const vector<long>& c0) {
        mods = nmods;
        nMod = (int)mods.size();
        int nz = (int)c0.size();
        nPts = (int)(P * nz);
        nWords = (nPts + 63) / 64;
        dpart.assign(nMod, 0);
        m0part.assign(nMod, 0);
        masks.assign(nMod, {});
        classOfPoint.assign(nMod, vector<int>(nPts));
        for (int i = 0; i < nMod; ++i) {
            long m = mods[i];
            long d = gcdl(m, P);
            dpart[i] = d;
            m0part[i] = m / d;
            masks[i].assign((size_t)m * nWords, 0);
            for (int zi = 0; zi < nz; ++zi) {
                for (long c = 0; c < P; ++c) {
                    int pt = zi * (int)P + (int)c;
                    long t = -1;
                    for (long cand = c % d; cand < m; cand += d) {
                        if (cand % m0part[i] == c0[zi] % m0part[i]) { t = cand; break; }
                    }
                    classOfPoint[i][pt] = (int)t;
                    masks[i][(size_t)t * nWords + (pt >> 6)] |= 1ULL << (pt & 63);
                }
            }
        }
        assigned.assign(nMod, -1);
        forbidden.assign(nMod, {});
        for (int i = 0; i < nMod; ++i) forbidden[i].assign(mods[i], 0);
        uncovered.assign(nWords, 0);
        for (int pt = 0; pt < nPts; ++pt) uncovered[pt >> 6] |= 1ULL << (pt & 63);
    }

    int popUnc() const {
        int s = 0;
        for (int k = 0; k < nWords; ++k) s += __builtin_popcountll(uncovered[k]);
        return s;
    }

    bool boundOk() {
        int need = popUnc();
        long total = 0;
        vector<u64> avail(nWords, 0);
        for (int i = 0; i < nMod; ++i) {
            if (assigned[i] >= 0) continue;
            int best = 0;
            const u64* base = masks[i].data();
            for (long t = 0; t < mods[i]; ++t) {
                if (forbidden[i][t]) continue;
                const u64* mk = base + (size_t)t * nWords;
                int c = 0;
                for (int k = 0; k < nWords; ++k) {
                    c += __builtin_popcountll(mk[k] & uncovered[k]);
                    avail[k] |= mk[k];
                }
                if (c > best) best = c;
            }
            total += best;
        }
        if (breakMode == 1) total -= 1;
        if (total < need) return false;
        for (int k = 0; k < nWords; ++k)
            if (uncovered[k] & ~avail[k]) return false;
        return true;
    }

    int firstUncovered() const {
        for (int k = 0; k < nWords; ++k)
            if (uncovered[k]) return k * 64 + __builtin_ctzll(uncovered[k]);
        return -1;
    }

    bool dfs() {
        ++stats.nNodes;
        if (nodeLimit && stats.nNodes > nodeLimit) { aborted = true; return false; }
        int x = firstUncovered();
        if (x < 0) return true;
        if (!boundOk()) return false;
        vector<pair<int, int>> madeForbidden;
        bool found = false;
        int lastUnassigned = -1;
        for (int i = 0; i < nMod; ++i) if (assigned[i] < 0) lastUnassigned = i;
        for (int i = 0; i < nMod && !found; ++i) {
            if (assigned[i] >= 0) continue;
            if (breakMode == 4 && i == lastUnassigned) continue;
            int t = classOfPoint[i][x];
            if (forbidden[i][t]) continue;
            vector<u64> saved = uncovered;
            const u64* mk = masks[i].data() + (size_t)t * nWords;
            for (int k = 0; k < nWords; ++k) uncovered[k] &= ~mk[k];
            assigned[i] = t;
            if (dfs()) { found = true; break; }
            assigned[i] = -1;
            uncovered = saved;
            if (aborted) break;
            forbidden[i][t] = 1;
            madeForbidden.push_back({i, t});
        }
        if (breakMode != 2)
            for (auto& pr : madeForbidden) forbidden[pr.first][pr.second] = 0;
        return found;
    }
};

struct Tree {
    long p;
    int e;
    vector<long> offset;
    vector<int> touched;
    void init(long prime, int exponent) {
        p = prime;
        e = exponent;
        offset.assign(e + 2, 0);
        long pw = 1;
        for (int i = 0; i <= e; ++i) { offset[i + 1] = offset[i] + pw; pw *= p; }
        touched.assign(offset[e + 1], 0);
    }
    long powp(int i) const { long r = 1; while (i--) r *= p; return r; }
    int nodeId(int depth, long value) const { return (int)(offset[depth] + value); }
    void mark(int depth, long value, int delta) {
        for (int i = depth; i >= 0; --i) touched[nodeId(i, value % powp(i))] += delta;
    }
};

struct Problem {
    vector<long> moduli;
    long L = 1, P = 1, Q = 1;
    vector<long> a0, nmods;
    vector<Tree> trees;
    vector<vector<int>> depthOf;
    vector<vector<u64>> classMasks;
    int qWords = 0;
    unordered_set<string> seenC0;
    bool found = false;
    vector<long> foundA0Res;
    vector<long> foundNRes;
    vector<long> foundC0;
    vector<long> a0Res;
    vector<u64> coveredQ;
    u64 nodeLimitPerN = 0;
    bool anyAborted = false;

    void setup(const vector<long>& ms) {
        moduli = ms;
        L = 1;
        for (long m : ms) L = lcml(L, m);
        auto f = factorize(L);
        P = 1;
        Q = 1;
        for (auto& pe : f) {
            if (pe.second == 1) P *= pe.first;
            else {
                long pw = 1;
                for (int i = 0; i < pe.second; ++i) pw *= pe.first;
                Q *= pw;
                Tree t;
                t.init(pe.first, pe.second);
                trees.push_back(t);
            }
        }
        for (long m : ms) {
            if (Q % m == 0) a0.push_back(m);
            else nmods.push_back(m);
        }
        sort(a0.begin(), a0.end());
        qWords = (int)((Q + 63) / 64);
        for (long m : a0) {
            vector<int> dep;
            for (auto& t : trees) dep.push_back(vp(m, t.p));
            depthOf.push_back(dep);
            vector<u64> cm((size_t)m * qWords, 0);
            for (long z = 0; z < Q; ++z) cm[(size_t)(z % m) * qWords + (z >> 6)] |= 1ULL << (z & 63);
            classMasks.push_back(cm);
        }
        a0Res.assign(a0.size(), -1);
        coveredQ.assign(qWords, 0);
    }

    long crtResidue(int idx, const vector<long>& values) const {
        long m = a0[idx];
        for (long r = 0; r < m; ++r) {
            bool ok = true;
            for (size_t k = 0; k < trees.size(); ++k) {
                long pw = trees[k].powp(depthOf[idx][k]);
                if (r % pw != values[k] % pw) { ok = false; break; }
            }
            if (ok) return r;
        }
        return -1;
    }

    void childCandidates(const Tree& t, int depth, long value, vector<long>& out) const {
        long pw = t.powp(depth);
        bool untouchedTaken = false;
        for (long j = 0; j < t.p; ++j) {
            long child = value + pw * j;
            bool touched = t.touched[t.nodeId(depth + 1, child)] > 0;
            if (noSymmetry || touched || !untouchedTaken) {
                out.push_back(child);
                if (!touched) untouchedTaken = true;
            }
            if (breakMode == 3 && j == 0) break;
        }
    }

    void pathCandidates(const Tree& t, int targetDepth, vector<long>& out) const {
        vector<long> frontier = {0};
        for (int d = 0; d < targetDepth; ++d) {
            vector<long> next;
            for (long v : frontier) childCandidates(t, d, v, next);
            frontier.swap(next);
        }
        out = frontier;
    }

    void solveC0() {
        vector<long> c0;
        for (long z = 0; z < Q; ++z)
            if (!((coveredQ[z >> 6] >> (z & 63)) & 1)) c0.push_back(z);
        string key((const char*)coveredQ.data(), coveredQ.size() * 8);
        if (!seenC0.insert(key).second) return;
        ++stats.distinctC0;
        if (countOnly) { if (c0.size() < c0Hist.size()) ++c0Hist[c0.size()]; if (!c0.empty()) return; }
        if (c0.empty()) {
            found = true;
            foundA0Res = a0Res;
            foundNRes.assign(nmods.size(), 0);
            foundC0 = c0;
            return;
        }
        if (nmods.empty()) return;
        NSolver ns;
        ns.build(nmods, P, c0);
        ns.nodeLimit = nodeLimitPerN ? stats.nNodes + nodeLimitPerN : 0;
        ++stats.nProblemsSolved;
        if (!ns.boundOk()) { ++stats.nProblemsRootPruned; return; }
        u64 before = stats.nNodes;
        bool ok = ns.dfs();
        if (verboseN)
            fprintf(stderr, "nproblem |C0|=%zu nodes=%llu result=%d aborted=%d\n", c0.size(),
                    (unsigned long long)(stats.nNodes - before), (int)ok, (int)ns.aborted);
        if (ok) {
            found = true;
            foundA0Res = a0Res;
            foundNRes.assign(nmods.size(), 0);
            for (size_t i = 0; i < nmods.size(); ++i) foundNRes[i] = ns.assigned[i] < 0 ? 0 : ns.assigned[i];
            foundC0 = c0;
        }
        if (ns.aborted) anyAborted = true;
    }

    void enumA0(size_t idx) {
        if (found) return;
        if (idx == a0.size()) {
            ++stats.a0Leaves;
            if (progressEvery && stats.a0Leaves % progressEvery == 0)
                fprintf(stderr, "progress a0leaves=%llu distinctC0=%llu nproblems=%llu rootpruned=%llu nnodes=%llu\n",
                        (unsigned long long)stats.a0Leaves, (unsigned long long)stats.distinctC0,
                        (unsigned long long)stats.nProblemsSolved, (unsigned long long)stats.nProblemsRootPruned,
                        (unsigned long long)stats.nNodes);
            solveC0();
            return;
        }
        vector<vector<long>> perTree(trees.size());
        for (size_t k = 0; k < trees.size(); ++k) pathCandidates(trees[k], depthOf[idx][k], perTree[k]);
        vector<size_t> pos(trees.size(), 0);
        while (true) {
            vector<long> values(trees.size());
            for (size_t k = 0; k < trees.size(); ++k) values[k] = perTree[k][pos[k]];
            long r = crtResidue((int)idx, values);
            for (size_t k = 0; k < trees.size(); ++k) trees[k].mark(depthOf[idx][k], values[k], +1);
            vector<u64> saved = coveredQ;
            const u64* mk = classMasks[idx].data() + (size_t)r * qWords;
            for (int k = 0; k < qWords; ++k) coveredQ[k] |= mk[k];
            a0Res[idx] = r;
            enumA0(idx + 1);
            coveredQ = saved;
            a0Res[idx] = -1;
            for (size_t k = 0; k < trees.size(); ++k) trees[k].mark(depthOf[idx][k], values[k], -1);
            if (found) return;
            size_t k = 0;
            while (k < trees.size()) {
                if (++pos[k] < perTree[k].size()) break;
                pos[k] = 0;
                ++k;
            }
            if (k == trees.size()) break;
        }
    }
};

static bool verifyCovering(const vector<long>& ms, const vector<long>& res, long L) {
    vector<char> cov(L, 0);
    for (size_t i = 0; i < ms.size(); ++i)
        for (long x = ((res[i] % ms[i]) + ms[i]) % ms[i]; x < L; x += ms[i]) cov[x] = 1;
    for (long x = 0; x < L; ++x)
        if (!cov[x]) return false;
    return true;
}

static long fullResidue(long m, long P, long Q, long nres, long qres, bool isA0) {
    (void)P; (void)Q;
    (void)isA0;
    (void)qres;
    return nres % m;
}

int main(int argc, char** argv) {
    u64 nodeLimit = 0;
    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        if (a.rfind("--break=", 0) == 0) breakMode = atoi(a.c_str() + 8);
        if (a == "--nosym") noSymmetry = true;
        if (a == "--verboseN") verboseN = true;
        if (a == "--countonly") countOnly = true;
        if (a.rfind("--progress=", 0) == 0) progressEvery = strtoull(a.c_str() + 11, nullptr, 10);
        if (a.rfind("--nlimit=", 0) == 0) nodeLimit = strtoull(a.c_str() + 9, nullptr, 10);
    }
    string line;
    while (getline(cin, line)) {
        if (line.empty() || line[0] == '#') continue;
        istringstream iss(line);
        vector<long> ms;
        long v;
        while (iss >> v) ms.push_back(v);
        if (ms.empty()) continue;
        stats = Stats();
        auto t0 = chrono::steady_clock::now();
        Problem pr;
        pr.nodeLimitPerN = nodeLimit;
        pr.setup(ms);
        pr.enumA0(0);
        double secs = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        string verdict = pr.found ? "COVERS" : (pr.anyAborted ? "UNKNOWN" : "NOCOVER");
        string witness;
        if (pr.found) {
            vector<long> all;
            vector<long> res;
            for (size_t i = 0; i < pr.a0.size(); ++i) { all.push_back(pr.a0[i]); res.push_back(pr.foundA0Res[i]); }
            for (size_t i = 0; i < pr.nmods.size(); ++i) {
                long m = pr.nmods[i];
                long d = gcdl(m, pr.P), m0 = m / d;
                long t = pr.foundNRes[i];
                long rP = t % d, rQ = pr.foundC0.empty() ? 0 : t % m0;
                long full = -1;
                for (long cand = 0; cand < m; ++cand) {
                    if (cand % d == rP && cand % m0 == rQ) { full = cand; break; }
                }
                (void)fullResidue;
                all.push_back(m);
                res.push_back(full);
            }
            bool ok = verifyCovering(all, res, pr.L);
            ostringstream os;
            for (size_t i = 0; i < all.size(); ++i) os << (i ? " " : "") << all[i] << ":" << res[i];
            witness = string(" verified=") + (ok ? "yes" : "NO") + " witness=" + os.str();
        }
        printf("k=%zu L=%ld P=%ld Q=%ld |A0|=%zu |N|=%zu result=%s a0leaves=%llu distinctC0=%llu nproblems=%llu rootpruned=%llu nnodes=%llu time=%.2fs%s | %s\n",
               ms.size(), pr.L, pr.P, pr.Q, pr.a0.size(), pr.nmods.size(), verdict.c_str(),
               (unsigned long long)stats.a0Leaves, (unsigned long long)stats.distinctC0,
               (unsigned long long)stats.nProblemsSolved, (unsigned long long)stats.nProblemsRootPruned,
               (unsigned long long)stats.nNodes, secs, witness.c_str(), line.c_str());
        if (countOnly) {
            for (size_t s = 0; s < c0Hist.size(); ++s) if (c0Hist[s]) printf("  |C0|=%zu count=%llu\n", s, c0Hist[s]);
            c0Hist.assign(5000, 0);
        }
        fflush(stdout);
    }
    return 0;
}
