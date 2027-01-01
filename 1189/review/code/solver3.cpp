#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64;

static int breakMode = 0;
static bool noTreeSym = false;
static bool noRowSym = false;
static bool noRowMemo = false;
static bool noPareto = false;
static bool countOnly = false;
static u64 progressEvery = 0;
static size_t dedupeCap = 10000000;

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

static long crt3(long m, long d1, long r1, long d2, long r2, long d3, long r3) {
    for (long t = 0; t < m; ++t)
        if (t % d1 == r1 % d1 && t % d2 == r2 % d2 && t % d3 == r3 % d3) return t;
    return -1;
}

struct Stats {
    u64 a0Leaves = 0, distinctC0 = 0, nCalls = 0, rootRejected = 0, rowNodes = 0;
    u64 oracleCalls = 0, oracleMemoHits = 0, coverDfsNodes = 0, rowMemoHits = 0;
};
static Stats st;

struct ColumnOracle {
    long q = 1, Pr = 1, Q = 1;
    int nB = 0;
    vector<long> mods, dpp, m0;
    unordered_map<string, char> memo;

    struct Pt { long c, z; };

    bool coverRec(const vector<Pt>& pts, vector<int>& cnt, int mask, vector<int>& used,
                  vector<pair<long, long>>* choice) {
        ++st.coverDfsNodes;
        int first = -1;
        for (size_t i = 0; i < pts.size(); ++i)
            if (cnt[i] == 0) { first = (int)i; break; }
        if (first < 0) return true;
        for (int b = 0; b < nB; ++b) {
            if (!((mask >> b) & 1) || used[b]) continue;
            long rr = pts[first].c % dpp[b], ss = pts[first].z % m0[b];
            used[b] = 1;
            for (size_t i = 0; i < pts.size(); ++i)
                if (pts[i].c % dpp[b] == rr && pts[i].z % m0[b] == ss) ++cnt[i];
            bool ok = coverRec(pts, cnt, mask, used, choice);
            if (ok && choice) (*choice)[b] = {rr, ss};
            for (size_t i = 0; i < pts.size(); ++i)
                if (pts[i].c % dpp[b] == rr && pts[i].z % m0[b] == ss) --cnt[i];
            used[b] = 0;
            if (ok) return true;
        }
        return false;
    }

    bool covers(const vector<Pt>& pts, int mask, vector<pair<long, long>>* choice = nullptr) {
        vector<int> cnt(pts.size(), 0), used(nB, 0);
        return coverRec(pts, cnt, mask, used, choice);
    }

    int needGroups() const { return (int)q + (breakMode == 4 ? 1 : 0) - (breakMode == 6 ? 1 : 0); }

    bool packCheck(const vector<char>& ok, vector<int>* groups) {
        int full = (1 << nB) - 1;
        vector<int> best(1 << nB, -1), pick(1 << nB, 0);
        function<int(int)> f = [&](int mask) -> int {
            if (best[mask] >= 0) return best[mask];
            if (mask == 0) return best[mask] = 0;
            int low = mask & -mask;
            int res = f(mask & ~low);
            int choice = 0;
            for (int sub = mask; sub; sub = (sub - 1) & mask) {
                if (!(sub & low) || !ok[sub]) continue;
                int v = 1 + f(mask & ~sub);
                if (v > res) { res = v; choice = sub; }
            }
            pick[mask] = choice;
            return best[mask] = res;
        };
        int total = f(full);
        if (groups && total >= needGroups()) {
            int mask = full;
            while (mask && (int)groups->size() < needGroups()) {
                if (pick[mask]) { groups->push_back(pick[mask]); mask &= ~pick[mask]; }
                else mask &= ~(mask & -mask);
            }
        }
        return total >= needGroups();
    }

    bool feasible(const vector<Pt>& pts, vector<int>* groups = nullptr,
                  vector<pair<long, long>>* choice = nullptr) {
        ++st.oracleCalls;
        if (pts.empty()) return true;
        if (nB < needGroups()) return false;
        string key;
        if (!groups) {
            vector<pair<long, long>> sorted;
            for (auto& p : pts) sorted.push_back({p.c, p.z});
            sort(sorted.begin(), sorted.end());
            key.assign((const char*)sorted.data(), sorted.size() * sizeof(pair<long, long>));
            auto it = memo.find(key);
            if (it != memo.end()) { ++st.oracleMemoHits; return it->second; }
        }
        vector<char> ok(1 << nB, 0);
        for (int mask = 1; mask < (1 << nB); ++mask) {
            bool r = false;
            for (int b = 0; b < nB && !r; ++b)
                if (((mask >> b) & 1) && ok[mask ^ (1 << b)]) r = true;
            if (!r) r = covers(pts, mask);
            ok[mask] = r;
        }
        bool res = packCheck(ok, groups);
        if (groups && res && choice) {
            choice->assign(nB, {0, 0});
            for (int g : *groups) {
                vector<pair<long, long>> ch(nB, {0, 0});
                covers(pts, g, &ch);
                for (int b = 0; b < nB; ++b)
                    if ((g >> b) & 1) (*choice)[b] = ch[b];
            }
        }
        if (!groups) {
            if (memo.size() > 5000000) memo.clear();
            memo.emplace(key, res);
        }
        return res;
    }
};

struct RowSolver {
    long Pr = 1;
    bool rowPrime = false;
    int nz = 0, nPts = 0, nW = 0;
    long chat = 0, chat0 = 0;
    int eCount = 0;
    const vector<vector<long>>* pareto = nullptr;
    vector<long> mods, dr, m0;
    int nM = 0;
    vector<long> c0;
    vector<vector<u64>> masks;
    vector<vector<int>> classOf;
    vector<int> classRow;
    vector<vector<int>> classRowOf;
    vector<int> capC0;
    vector<vector<u64>> rowMask;
    vector<int> assigned;
    vector<vector<char>> forbidden;
    vector<u64> unc;
    vector<int> commits;
    vector<int> keyRow;
    vector<ColumnOracle::Pt> td;
    ColumnOracle* oracle = nullptr;
    const vector<vector<int>>* crtTabs = nullptr;

    static int capOf(const vector<long>& zs, long mm) {
        static vector<int> cnt;
        cnt.assign(mm, 0);
        int best = 0;
        for (long z : zs) best = max(best, ++cnt[z % mm]);
        return best;
    }

    void build(const vector<long>& rowMods, long PrIn, bool prime, long chatIn, long chat0In, int eIn,
               const vector<long>& zs, ColumnOracle* orc) {
        Pr = PrIn;
        rowPrime = prime;
        chat = chatIn;
        chat0 = chat0In;
        eCount = eIn;
        oracle = orc;
        c0 = zs;
        nz = (int)zs.size();
        nPts = (int)(Pr * nz);
        nW = (nPts + 63) / 64;
        mods = rowMods;
        nM = (int)mods.size();
        dr.resize(nM);
        m0.resize(nM);
        masks.assign(nM, {});
        classOf.assign(nM, vector<int>(nPts));
        classRowOf.assign(nM, {});
        capC0.assign(nM, 0);
        for (int i = 0; i < nM; ++i) {
            long m = mods[i];
            dr[i] = gcdl(m, Pr);
            m0[i] = m / dr[i];
            masks[i].assign((size_t)m * nW, 0);
            classRowOf[i].assign(m, 0);
            for (long t = 0; t < m; ++t) classRowOf[i][t] = (int)(t % dr[i]);
            const vector<int>& tab = (*crtTabs)[i];
            for (long c = 0; c < Pr; ++c)
                for (int zi = 0; zi < nz; ++zi) {
                    int pt = (int)c * nz + zi;
                    int t = tab[(size_t)(c % dr[i]) * m0[i] + zs[zi] % m0[i]];
                    classOf[i][pt] = t;
                    masks[i][(size_t)t * nW + (pt >> 6)] |= 1ULL << (pt & 63);
                }
            capC0[i] = capOf(zs, m0[i]);
        }
        rowMask.assign(Pr, vector<u64>(nW, 0));
        for (long c = 0; c < Pr; ++c)
            for (int zi = 0; zi < nz; ++zi) {
                int pt = (int)c * nz + zi;
                rowMask[c][pt >> 6] |= 1ULL << (pt & 63);
            }
        assigned.assign(nM, -1);
        forbidden.assign(nM, {});
        for (int i = 0; i < nM; ++i) forbidden[i].assign(mods[i], 0);
        unc.assign(nW, 0);
        for (int pt = 0; pt < nPts; ++pt) unc[pt >> 6] |= 1ULL << (pt & 63);
        commits.assign(Pr, 0);
        keyRow.assign(Pr, INT_MAX);
        td.clear();
    }

    int firstUnc() const {
        for (int k = 0; k < nW; ++k)
            if (unc[k]) return k * 64 + __builtin_ctzll(unc[k]);
        return -1;
    }

    int heavyBefore(int y) const {
        int h = 0;
        for (int r = 0; r < y; ++r) if (commits[r] > chat0) ++h;
        return h;
    }

    long allowanceRaw(int y) const {
        long cap = chat;
        if (rowPrime && heavyBefore(y) >= eCount) cap = chat0;
        return cap - commits[y] - (breakMode == 1 ? 1 : 0);
    }

    bool boundsOk(int y) {
        long allow = allowanceRaw(y);
        if (allow < 0 && breakMode != 1) return false;
        if (allow < 0) allow = 0;
        int cntU = 0;
        for (int k = 0; k < nW; ++k) cntU += __builtin_popcountll(unc[k] & rowMask[y][k]);
        long needY = cntU - allow;
        long sumBest = 0, sumCap = 0;
        for (int i = 0; i < nM; ++i) {
            if (assigned[i] >= 0) continue;
            sumCap += capC0[i];
            int best = 0;
            for (long t = 0; t < mods[i]; ++t) {
                if (forbidden[i][t] || classRowOf[i][t] != (int)(y % dr[i])) continue;
                const u64* mk = masks[i].data() + (size_t)t * nW;
                int c = 0;
                for (int k = 0; k < nW; ++k) c += __builtin_popcountll(mk[k] & unc[k] & rowMask[y][k]);
                best = max(best, c);
            }
            sumBest += best;
        }
        if (sumBest < needY) return false;
        if (rowPrime) {
            long fresh = Pr - 1 - y;
            long slots = max(0, eCount - heavyBefore(y));
            long heavyFresh = min(fresh, slots);
            long needFresh = heavyFresh * max(0L, (long)nz - chat) + (fresh - heavyFresh) * max(0L, (long)nz - chat0);
            if (sumCap < max(0L, needY) + needFresh) return false;
        }
        if (rowPrime && pareto && !pareto->empty())
            if (!paretoFeasible(y, cntU, sumBest, sumCap)) return false;
        return true;
    }

    bool paretoFeasible(int y, long cntU, long sumBest, long sumCap) const {
        vector<long> done(commits.begin(), commits.begin() + y);
        sort(done.begin(), done.end());
        long fresh = Pr - 1 - y;
        for (const auto& v : *pareto) {
            vector<long> avail(v.begin(), v.end());
            sort(avail.begin(), avail.end());
            vector<char> usedSlot(avail.size(), 0);
            bool ok = true;
            for (long c : done) {
                int pick = -1;
                for (size_t j = 0; j < avail.size(); ++j)
                    if (!usedSlot[j] && avail[j] >= c) { pick = (int)j; break; }
                if (pick < 0) { ok = false; break; }
                usedSlot[pick] = 1;
            }
            if (!ok) continue;
            long maxR = -1, sumR = 0;
            for (size_t j = 0; j < avail.size(); ++j)
                if (!usedSlot[j]) { maxR = max(maxR, avail[j]); sumR += avail[j]; }
            if (breakMode == 1) { maxR -= 1; sumR -= 1; }
            if (maxR < commits[y]) continue;
            long allowCur = maxR - commits[y];
            if (sumBest < cntU - allowCur) continue;
            long totalNeed = cntU + fresh * (long)nz - (sumR - commits[y]);
            if (sumCap < totalNeed) continue;
            return true;
        }
        return false;
    }

    unordered_set<string> failMemo;

    string rowStartKey(int y) const {
        vector<long> parts;
        parts.push_back(y);
        parts.push_back(keyRow[y - 1]);
        u64 mask = 0;
        for (int i = 0; i < nM; ++i) if (assigned[i] >= 0) mask |= 1ULL << i;
        parts.push_back((long)mask);
        vector<pair<long, long>> pts;
        for (auto& p : td) pts.push_back({p.c, p.z});
        sort(pts.begin(), pts.end());
        for (auto& p : pts) { parts.push_back(p.first); parts.push_back(p.second); }
        return string((const char*)parts.data(), parts.size() * sizeof(long));
    }

    bool dfs() {
        ++st.rowNodes;
        int x = firstUnc();
        if (x < 0) return true;
        int y = x / nz;
        bool atRowStart = rowPrime && !noRowMemo && nM <= 64 && y > 0 && commits[y] == 0 && keyRow[y] == INT_MAX;
        string memoKey;
        if (atRowStart) {
            memoKey = rowStartKey(y);
            if (failMemo.count(memoKey)) { ++st.rowMemoHits; return false; }
        }
        if (!boundsOk(y)) {
            if (atRowStart) failMemo.insert(memoKey);
            return false;
        }
        bool useSym = rowPrime && !noRowSym;
        int prevKey = (y > 0) ? keyRow[y - 1] : -1;
        vector<pair<int, int>> made;
        bool found = false;
        for (int i = 0; i < nM && !found; ++i) {
            if (assigned[i] >= 0) continue;
            int t = classOf[i][x];
            if (forbidden[i][t]) continue;
            bool symOk = !useSym || y == 0 || (prevKey != INT_MAX && i > prevKey);
            if (symOk) {
                vector<u64> saved = unc;
                const u64* mk = masks[i].data() + (size_t)t * nW;
                for (int k = 0; k < nW; ++k) unc[k] &= ~mk[k];
                assigned[i] = t;
                int oldKey = keyRow[y];
                keyRow[y] = min(keyRow[y], i);
                if (dfs()) found = true;
                if (!found) {
                    keyRow[y] = oldKey;
                    assigned[i] = -1;
                    unc = saved;
                }
            }
            if (!found) {
                forbidden[i][t] = 1;
                made.push_back({i, t});
            }
        }
        if (!found) {
            for (int i = 0; i < nM; ++i) {
                if (assigned[i] >= 0) continue;
                int t = classOf[i][x];
                if (!forbidden[i][t]) { forbidden[i][t] = 1; made.push_back({i, t}); }
            }
            td.push_back({(long)y, c0[x % nz]});
            commits[y]++;
            unc[x >> 6] &= ~(1ULL << (x & 63));
            if (oracle->feasible(td)) found = dfs();
            if (!found) {
                unc[x >> 6] |= 1ULL << (x & 63);
                commits[y]--;
                td.pop_back();
            }
        }
        if (!found && breakMode != 2)
            for (auto& pr : made) forbidden[pr.first][pr.second] = 0;
        if (!found && atRowStart) failMemo.insert(memoKey);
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
    long L = 1, P = 1, Q = 1, q = 1, Pr = 1;
    bool PrPrime = false;
    vector<long> a0, rowMods, colMods;
    vector<Tree> trees;
    vector<vector<int>> depthOf;
    vector<vector<u64>> classMasks;
    int qWords = 0;
    unordered_set<string> seen;
    ColumnOracle oracle;
    long chat = 0, chat0 = 0;
    int eCount = 0;
    vector<vector<long>> pareto;
    bool paretoValid = false;
    bool found = false;
    vector<long> a0Res;
    vector<u64> coveredQ;
    vector<long> witnessMods, witnessRes;
    vector<vector<int>> rowCrt;
    vector<long> rowM0;

    void setup(const vector<long>& ms) {
        moduli = ms;
        for (long m : ms) L = lcml(L, m);
        auto f = factorize(L);
        for (auto& pe : f) {
            if (pe.second == 1) { P *= pe.first; q = pe.first; }
            else {
                long pw = 1;
                for (int i = 0; i < pe.second; ++i) pw *= pe.first;
                Q *= pw;
                Tree t;
                t.init(pe.first, pe.second);
                trees.push_back(t);
            }
        }
        Pr = (P > 1) ? P / q : 1;
        PrPrime = Pr > 1 && factorize(Pr).size() == 1;
        for (long m : ms) {
            if (Q % m == 0) a0.push_back(m);
            else if (m % q == 0 && P > 1) colMods.push_back(m);
            else rowMods.push_back(m);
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
        oracle.q = q;
        oracle.Pr = Pr;
        oracle.Q = Q;
        oracle.nB = (int)colMods.size();
        for (long m : colMods) {
            long d = gcdl(m, P);
            oracle.mods.push_back(m);
            oracle.dpp.push_back(gcdl(m, Pr));
            oracle.m0.push_back(m / d);
        }
        for (long m : rowMods) {
            long d = gcdl(m, Pr), mm = m / d;
            rowM0.push_back(mm);
            vector<int> tab((size_t)d * mm, -1);
            for (long t = 0; t < m; ++t) tab[(size_t)(t % d) * mm + t % mm] = (int)t;
            rowCrt.push_back(tab);
        }
        computeChat();
        computePareto();
    }

    void computePareto() {
        pareto.clear();
        paretoValid = false;
        if (!PrPrime || noPareto) return;
        int nB = (int)colMods.size();
        int need = (int)q + (breakMode == 4 ? 1 : 0) - (breakMode == 6 ? 1 : 0);
        if (nB < need) { pareto.push_back(vector<long>(Pr, 0)); paretoValid = true; return; }
        int W = qWords;
        vector<int> eIdx;
        for (int b = 0; b < nB; ++b) if (oracle.dpp[b] > 1) eIdx.push_back(b);
        vector<vector<u64>> classBits(nB);
        for (int b = 0; b < nB; ++b) {
            long mm = oracle.m0[b];
            classBits[b].assign((size_t)mm * W, 0);
            for (long z = 0; z < Q; ++z) classBits[b][(size_t)(z % mm) * W + (z >> 6)] |= 1ULL << (z & 63);
        }
        set<vector<long>> vecs;
        u64 work = 0;
        bool tooBig = false;
        vector<int> block(nB, 0), label(nB, -1);
        vector<long> res(nB, 0);
        auto evalConfig = [&](int nLabels) {
            res.assign(nB, 0);
            while (true) {
                vector<long> caps;
                for (int j = -1; j < nLabels; ++j) {
                    vector<u64> V(W, ~0ULL);
                    for (int g = 0; g < need; ++g) {
                        vector<u64> U(W, 0);
                        for (int b = 0; b < nB; ++b) {
                            if (block[b] != g) continue;
                            if (oracle.dpp[b] > 1 && label[b] != j) continue;
                            const u64* cb = classBits[b].data() + (size_t)res[b] * W;
                            for (int w = 0; w < W; ++w) U[w] |= cb[w];
                        }
                        for (int w = 0; w < W; ++w) V[w] &= U[w];
                    }
                    long c = 0;
                    for (long z = 0; z < Q; ++z) c += (V[z >> 6] >> (z & 63)) & 1;
                    if (j == -1) {
                        for (long r = 0; r < Pr - nLabels; ++r) caps.push_back(c);
                    } else {
                        caps.push_back(c);
                    }
                }
                sort(caps.rbegin(), caps.rend());
                vecs.insert(caps);
                if (++work > 40000000ULL) { tooBig = true; return; }
                int k = 0;
                while (k < nB) {
                    if (++res[k] < oracle.m0[k]) break;
                    res[k] = 0;
                    ++k;
                }
                if (k == nB) break;
            }
        };
        function<void(size_t, int)> labelRec = [&](size_t i, int used) {
            if (tooBig) return;
            if (i == eIdx.size()) { evalConfig(used); return; }
            for (int j = 0; j < min(used + 1, (int)Pr); ++j) {
                label[eIdx[i]] = j;
                labelRec(i + 1, max(used, j + 1));
                if (tooBig) return;
            }
        };
        function<void(int, int)> rec = [&](int idx, int used) {
            if (tooBig) return;
            if (idx == nB) {
                if (used == need) labelRec(0, 0);
                return;
            }
            if (nB - idx < need - used) return;
            for (int g = 0; g < min(used + 1, need); ++g) {
                block[idx] = g;
                rec(idx + 1, max(used, g + 1));
                if (tooBig) return;
            }
        };
        rec(0, 0);
        if (tooBig) return;
        vector<vector<long>> all(vecs.begin(), vecs.end());
        for (size_t i = 0; i < all.size(); ++i) {
            bool dominated = false;
            for (size_t j = 0; j < all.size() && !dominated; ++j) {
                if (i == j) continue;
                bool ge = true, gt = false;
                for (size_t k = 0; k < all[i].size(); ++k) {
                    if (all[j][k] < all[i][k]) { ge = false; break; }
                    if (all[j][k] > all[i][k]) gt = true;
                }
                if (ge && (gt || j < i)) dominated = true;
            }
            if (!dominated) pareto.push_back(all[i]);
        }
        paretoValid = true;
    }

    void computeChat() {
        vector<int> all, pure;
        for (int b = 0; b < (int)colMods.size(); ++b) {
            all.push_back(b);
            if (oracle.dpp[b] == 1) pure.push_back(b);
            else ++eCount;
        }
        chat = computeCap(all);
        chat0 = computeCap(pure);
        if (breakMode == 5) { chat = 0; chat0 = 0; }
    }

    long computeCap(const vector<int>& which) {
        int nB = (int)which.size();
        if (P == 1) return 0;
        int need = (int)q + (breakMode == 4 ? 1 : 0) - (breakMode == 6 ? 1 : 0);
        if (nB < need) return 0;
        int W = qWords;
        long best = 0;
        u64 work = 0;
        bool tooBig = false;
        vector<int> block(nB, 0);
        vector<vector<u64>> classBits(nB);
        for (int b = 0; b < nB; ++b) {
            long mm = oracle.m0[which[b]];
            classBits[b].assign((size_t)mm * W, 0);
            for (long z = 0; z < Q; ++z) classBits[b][(size_t)(z % mm) * W + (z >> 6)] |= 1ULL << (z & 63);
        }
        auto evalPartition = [&]() {
            vector<vector<vector<u64>>> options(need);
            for (int g = 0; g < need; ++g) {
                vector<int> members;
                for (int b = 0; b < nB; ++b) if (block[b] == g) members.push_back(b);
                set<vector<u64>> uniq;
                vector<long> res(members.size(), 0);
                while (true) {
                    vector<u64> u(W, 0);
                    for (size_t k = 0; k < members.size(); ++k) {
                        const u64* cb = classBits[members[k]].data() + (size_t)res[k] * W;
                        for (int w = 0; w < W; ++w) u[w] |= cb[w];
                    }
                    uniq.insert(u);
                    if (++work > 300000000ULL) { tooBig = true; return; }
                    size_t k = 0;
                    while (k < members.size()) {
                        if (++res[k] < oracle.m0[which[members[k]]]) break;
                        res[k] = 0;
                        ++k;
                    }
                    if (k == members.size()) break;
                }
                options[g].assign(uniq.begin(), uniq.end());
            }
            sort(options.begin(), options.end(), [](const vector<vector<u64>>& a, const vector<vector<u64>>& b) { return a.size() < b.size(); });
            function<void(int, const vector<u64>&)> inter = [&](int g, const vector<u64>& cur) {
                int c = 0;
                for (int w = 0; w < W; ++w) c += __builtin_popcountll(cur[w]);
                if (c <= best) return;
                if (g == need) { best = c; return; }
                if (++work > 300000000ULL) { tooBig = true; return; }
                for (auto& opt : options[g]) {
                    vector<u64> nx(W);
                    for (int w = 0; w < W; ++w) nx[w] = cur[w] & opt[w];
                    inter(g + 1, nx);
                    if (tooBig) return;
                }
            };
            vector<u64> all(W, 0);
            for (long z = 0; z < Q; ++z) all[z >> 6] |= 1ULL << (z & 63);
            inter(0, all);
        };
        function<void(int, int)> rec = [&](int idx, int used) {
            if (tooBig) return;
            if (idx == nB) {
                if (used == need) evalPartition();
                return;
            }
            if (nB - idx < need - used) return;
            for (int g = 0; g < min(used + 1, need); ++g) {
                block[idx] = g;
                rec(idx + 1, max(used, g + 1));
                if (tooBig) return;
            }
        };
        rec(0, 0);
        return tooBig ? Q : best;
    }

    void buildWitness(RowSolver& rs) {
        witnessMods.clear();
        witnessRes.clear();
        for (size_t i = 0; i < a0.size(); ++i) { witnessMods.push_back(a0[i]); witnessRes.push_back(a0Res[i]); }
        for (int i = 0; i < rs.nM; ++i) {
            witnessMods.push_back(rs.mods[i]);
            witnessRes.push_back(rs.assigned[i] < 0 ? 0 : rs.assigned[i]);
        }
        vector<int> groups;
        vector<pair<long, long>> choice;
        if (!colMods.empty()) {
            if (!rs.td.empty()) oracle.feasible(rs.td, &groups, &choice);
            vector<long> col(colMods.size(), 0);
            vector<pair<long, long>> ch(colMods.size(), {0, 0});
            for (size_t g = 0; g < groups.size(); ++g)
                for (size_t b = 0; b < colMods.size(); ++b)
                    if ((groups[g] >> b) & 1) { col[b] = (long)g; ch[b] = choice[b]; }
            for (size_t b = 0; b < colMods.size(); ++b) {
                long m = colMods[b];
                long t = crt3(m, q, col[b], oracle.dpp[b], ch[b].first, oracle.m0[b], ch[b].second);
                witnessMods.push_back(m);
                witnessRes.push_back(t);
            }
        }
    }

    void solveC0() {
        string key((const char*)coveredQ.data(), coveredQ.size() * 8);
        if (seen.size() > dedupeCap) seen.clear();
        if (!seen.insert(key).second) return;
        ++st.distinctC0;
        vector<long> zs;
        for (long z = 0; z < Q; ++z)
            if (!((coveredQ[z >> 6] >> (z & 63)) & 1)) zs.push_back(z);
        if (countOnly && !zs.empty()) return;
        ++st.nCalls;
        if (zs.empty()) {
            found = true;
            RowSolver rs;
            rs.nM = 0;
            buildWitness(rs);
            return;
        }
        if (P == 1) return;
        long sumCap = 0;
        for (size_t i = 0; i < rowMods.size(); ++i) sumCap += RowSolver::capOf(zs, rowM0[i]);
        long nzl = (long)zs.size();
        long rootNeed;
        if (PrPrime) {
            long heavy = min((long)eCount, Pr);
            rootNeed = heavy * max(0L, nzl - chat) + (Pr - heavy) * max(0L, nzl - chat0);
        } else {
            rootNeed = max(0L, nzl - chat);
        }
        if (breakMode == 1) rootNeed += 1;
        if (sumCap < rootNeed) { ++st.rootRejected; return; }
        if (paretoValid && PrPrime) {
            bool any = false;
            for (const auto& v : pareto) {
                long mx = v.empty() ? 0 : *max_element(v.begin(), v.end());
                long sm = 0;
                for (long c : v) sm += c;
                if (breakMode == 1) { mx -= 1; sm -= 1; }
                if (sumCap < nzl - mx) continue;
                if (sumCap < nzl * Pr - sm) continue;
                any = true;
                break;
            }
            if (!any) { ++st.rootRejected; return; }
        }
        RowSolver rs;
        rs.crtTabs = &rowCrt;
        rs.build(rowMods, Pr, PrPrime, chat, chat0, eCount, zs, &oracle);
        if (paretoValid) rs.pareto = &pareto;
        if (!rs.boundsOk(0)) { ++st.rootRejected; return; }
        if (rs.dfs()) {
            found = true;
            buildWitness(rs);
        }
    }

    void childCandidates(const Tree& t, int depth, long value, vector<long>& out) const {
        long pw = t.powp(depth);
        bool untouchedTaken = false;
        for (long j = 0; j < t.p; ++j) {
            long child = value + pw * j;
            bool touched = t.touched[t.nodeId(depth + 1, child)] > 0;
            if (noTreeSym || touched || !untouchedTaken) {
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

    long a0Residue(int idx, const vector<long>& values) const {
        long m = a0[idx];
        for (long r = 0; r < m; ++r) {
            bool ok = true;
            for (size_t k = 0; k < trees.size() && ok; ++k) {
                long pw = trees[k].powp(depthOf[idx][k]);
                if (r % pw != values[k] % pw) ok = false;
            }
            if (ok) return r;
        }
        return -1;
    }

    void enumA0(size_t idx) {
        if (found) return;
        if (idx == a0.size()) {
            ++st.a0Leaves;
            if (progressEvery && st.a0Leaves % progressEvery == 0)
                fprintf(stderr, "progress a0leaves=%llu distinctC0=%llu calls=%llu rootRejected=%llu rowNodes=%llu oracle=%llu memo=%llu\n",
                        (unsigned long long)st.a0Leaves, (unsigned long long)st.distinctC0,
                        (unsigned long long)st.nCalls, (unsigned long long)st.rootRejected,
                        (unsigned long long)st.rowNodes, (unsigned long long)st.oracleCalls,
                        (unsigned long long)st.oracleMemoHits);
            solveC0();
            return;
        }
        vector<vector<long>> perTree(trees.size());
        for (size_t k = 0; k < trees.size(); ++k) pathCandidates(trees[k], depthOf[idx][k], perTree[k]);
        vector<size_t> pos(trees.size(), 0);
        while (true) {
            vector<long> values(trees.size());
            for (size_t k = 0; k < trees.size(); ++k) values[k] = perTree[k][pos[k]];
            long r = a0Residue((int)idx, values);
            for (size_t k = 0; k < trees.size(); ++k) trees[k].mark(depthOf[idx][k], values[k], +1);
            vector<u64> saved = coveredQ;
            const u64* mk = classMasks[idx].data() + (size_t)r * qWords;
            for (int k = 0; k < qWords; ++k) coveredQ[k] |= mk[k];
            a0Res[idx] = r;
            enumA0(idx + 1);
            if (found) return;
            coveredQ = saved;
            a0Res[idx] = -1;
            for (size_t k = 0; k < trees.size(); ++k) trees[k].mark(depthOf[idx][k], values[k], -1);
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

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        if (a.rfind("--break=", 0) == 0) breakMode = atoi(a.c_str() + 8);
        if (a == "--notreesym") noTreeSym = true;
        if (a == "--norowsym") noRowSym = true;
        if (a == "--norowmemo") noRowMemo = true;
        if (a == "--nopareto") noPareto = true;
        if (a == "--countonly") countOnly = true;
        if (a.rfind("--progress=", 0) == 0) progressEvery = strtoull(a.c_str() + 11, nullptr, 10);
        if (a.rfind("--dedupecap=", 0) == 0) dedupeCap = strtoull(a.c_str() + 12, nullptr, 10);
    }
    string line;
    while (getline(cin, line)) {
        if (line.empty() || line[0] == '#') continue;
        istringstream iss(line);
        vector<long> ms;
        long v;
        while (iss >> v) ms.push_back(v);
        if (ms.empty()) continue;
        st = Stats();
        auto t0 = chrono::steady_clock::now();
        Problem pr;
        pr.setup(ms);
        pr.enumA0(0);
        double secs = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        string extra;
        if (pr.found) {
            bool ok = verifyCovering(pr.witnessMods, pr.witnessRes, pr.L);
            ostringstream os;
            for (size_t i = 0; i < pr.witnessMods.size(); ++i)
                os << (i ? " " : "") << pr.witnessMods[i] << ":" << pr.witnessRes[i];
            extra = string(" verified=") + (ok ? "yes" : "NO") + " witness=" + os.str();
        }
        string pv;
        for (auto& v : pr.pareto) { pv += "("; for (size_t i = 0; i < v.size(); ++i) pv += (i ? "," : "") + to_string(v[i]); pv += ")"; }
        printf("pareto=%s ", pr.paretoValid ? pv.c_str() : "none");
        printf("result=%s k=%zu L=%ld P=%ld Q=%ld q=%ld |A0|=%zu |row|=%zu |col|=%zu chat=%ld chat0=%ld e=%d a0leaves=%llu distinctC0=%llu calls=%llu rootRejected=%llu rowNodes=%llu oracleCalls=%llu oracleMemoHits=%llu coverDfsNodes=%llu rowMemoHits=%llu time=%.2fs%s | %s\n",
               pr.found ? "COVERS" : "NOCOVER", ms.size(), pr.L, pr.P, pr.Q, pr.q, pr.a0.size(),
               pr.rowMods.size(), pr.colMods.size(), pr.chat, pr.chat0, pr.eCount,
               (unsigned long long)st.a0Leaves, (unsigned long long)st.distinctC0,
               (unsigned long long)st.nCalls, (unsigned long long)st.rootRejected,
               (unsigned long long)st.rowNodes, (unsigned long long)st.oracleCalls,
               (unsigned long long)st.oracleMemoHits, (unsigned long long)st.coverDfsNodes, (unsigned long long)st.rowMemoHits, secs,
               extra.c_str(), line.c_str());
        fflush(stdout);
    }
    return 0;
}
