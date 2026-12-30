#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64;
constexpr int W = 21;
constexpr int MAXR = 20;
constexpr int NC = 9;

struct Bits {
    u64 w[W];
};

static inline bool testBit(const Bits& b, int i) { return (b.w[i >> 6] >> (i & 63)) & 1ULL; }
static inline void setBit(Bits& b, int i) { b.w[i >> 6] |= 1ULL << (i & 63); }
static inline void clearBit(Bits& b, int i) { b.w[i >> 6] &= ~(1ULL << (i & 63)); }

int N, K;
int splitDepth;
int useExclusion;
int wrongBound;
vector<char> isPrime;
vector<Bits> cov, covUp, rev;
Bits classMask[6];

struct Task {
    Bits U, L;
    int r;
    vector<int> chosen;
};

struct ShiftValues {
    int a, g1, g2, b2, b3, tot;
};

struct Requirement {
    int req2, req3, x, y, opp, tot;
};

struct Search {
    u64 nodes = 0;
    u64 nodesByR[MAXR + 1] = {};
    u64 excluded = 0;
    vector<int> chosen;
    vector<int> solution;
    bool found = false;
    bool stopOnFirst = true;
    u64 solutionsCount = 0;
    vector<Task>* collect = nullptr;
    int collectDepth = -1;
    const atomic<bool>* globalStop = nullptr;

    struct TopList {
        int v[MAXR];
        int cnt;
    };

    static inline void pushTop(TopList& t, int value, int r) {
        if (r == 0) return;
        if (t.cnt < r) {
            int i = t.cnt++;
            while (i > 0 && t.v[i - 1] < value) { t.v[i] = t.v[i - 1]; --i; }
            t.v[i] = value;
            return;
        }
        if (value <= t.v[r - 1]) return;
        int i = r - 1;
        while (i > 0 && t.v[i - 1] < value) { t.v[i] = t.v[i - 1]; --i; }
        t.v[i] = value;
    }

    int contrib[6][NC][MAXR + 1];

    static void prefixOf(const TopList& t, int r, int* out) {
        out[0] = 0;
        for (int j = 1; j <= r; ++j) out[j] = out[j - 1] + (j <= t.cnt ? t.v[j - 1] : 0);
    }

    template <class F>
    void forEachVector(int R, const int* lhs, F&& visit) {
        int n[6];
        int partial[7][NC];
        for (int i = 0; i < NC; ++i) partial[0][i] = 0;
        int level = 0;
        n[0] = -1;
        int used[7];
        used[0] = 0;
        while (level >= 0) {
            ++n[level];
            if (level < 5) {
                if (used[level] + n[level] > R) { --level; continue; }
            } else {
                if (n[level] > 0) { --level; continue; }
                n[5] = R - used[5];
            }
            for (int i = 0; i < NC; ++i) partial[level + 1][i] = partial[level][i] + contrib[level][i][n[level]];
            if (level == 5) {
                int d[NC];
                for (int i = 0; i < NC; ++i) d[i] = lhs[i] - partial[6][i] + wrongBound;
                if (visit(n, d)) return;
                n[5] = 0;
                --level;
                continue;
            }
            used[level + 1] = used[level] + n[level];
            ++level;
            n[level] = -1;
        }
    }

    static inline bool coverAllSingle(const Bits& U, const Bits& L, int lo, int hi) {
        Bits X = L;
        for (int i = lo; i <= hi; ++i) {
            u64 word = U.w[i];
            while (word) {
                int n = i * 64 + __builtin_ctzll(word);
                word &= word - 1;
                u64 any = 0;
                for (int k = 0; k <= (n >> 6); ++k) { X.w[k] &= rev[n].w[k]; any |= X.w[k]; }
                for (int k = (n >> 6) + 1; k < W; ++k) X.w[k] = 0;
                if (!any) return false;
            }
        }
        return true;
    }

    bool solve(const Bits& U, Bits L, int r, int depth) {
        ++nodes;
        ++nodesByR[r];
        if (globalStop && globalStop->load(memory_order_relaxed)) return false;
        int lo = -1, hi = -1;
        for (int i = 0; i < W; ++i) if (U.w[i]) { if (lo < 0) lo = i; hi = i; }
        if (lo < 0) {
            ++solutionsCount;
            if (!found) { found = true; solution = chosen; }
            return stopOnFirst;
        }
        if (r == 0) return false;
        if (collect && depth == collectDepth) {
            collect->push_back(Task{U, L, r, chosen});
            return false;
        }
        if (r == 1 && wrongBound == 0) {
            Bits X = L;
            bool ok = coverAllSingle(U, X, lo, hi);
            if (ok) {
                for (int i = 0; i < W; ++i) X.w[i] = L.w[i];
                for (int i = lo; i <= hi; ++i) {
                    u64 word = U.w[i];
                    while (word) {
                        int n = i * 64 + __builtin_ctzll(word);
                        word &= word - 1;
                        for (int k = 0; k < W; ++k) X.w[k] &= (k <= (n >> 6)) ? rev[n].w[k] : 0ULL;
                    }
                }
                for (int k = 0; k < W; ++k) if (X.w[k]) {
                    int a = k * 64 + __builtin_ctzll(X.w[k]);
                    chosen.push_back(a);
                    ++solutionsCount;
                    if (!found) { found = true; solution = chosen; }
                    chosen.pop_back();
                    break;
                }
            }
            return ok;
        }
        int maxU = hi * 64 + 63 - __builtin_clzll(U.w[hi]);
        int lhs[NC];
        for (int t = 0; t < 6; ++t) {
            lhs[t] = 0;
            for (int i = lo; i <= hi; ++i) lhs[t] += __builtin_popcountll(U.w[i] & classMask[t].w[i]);
        }
        lhs[6] = lhs[0] + lhs[2] + lhs[4];
        lhs[7] = lhs[1] + lhs[3] + lhs[5];
        lhs[8] = lhs[6] + lhs[7];

        TopList up[6], down[6], opp[6], tot[6];
        int s2[6] = {0, 0, 0, 0, 0, 0}, s3[6] = {0, 0, 0, 0, 0, 0};
        for (int c = 0; c < 6; ++c) { up[c].cnt = down[c].cnt = opp[c].cnt = tot[c].cnt = 0; }
        static thread_local vector<ShiftValues> vals;
        static thread_local vector<int> totOf;
        if ((int)totOf.size() < N + 2) totOf.assign(N + 2, 0);
        vals.clear();
        Bits Lnew = L;
        for (int i = 0; i < W; ++i) {
            u64 word = L.w[i];
            while (word) {
                int a = i * 64 + __builtin_ctzll(word);
                word &= word - 1;
                if (a + 2 > maxU) { clearBit(Lnew, a); continue; }
                int start = max(lo, (a + 2) >> 6);
                int t = 0, g1 = 0;
                const Bits& ca = cov[a];
                const Bits& cu = covUp[a];
                for (int k = start; k <= hi; ++k) {
                    t += __builtin_popcountll(ca.w[k] & U.w[k]);
                    g1 += __builtin_popcountll(cu.w[k] & U.w[k]);
                }
                if (t == 0) { clearBit(Lnew, a); continue; }
                int b2 = testBit(U, a + 2);
                int b3 = (a + 3 <= N) ? testBit(U, a + 3) : 0;
                int g2 = t - g1 - b2 - b3;
                int c = a % 6;
                totOf[a] = t;
                vals.push_back(ShiftValues{a, g1, g2, b2, b3, t});
                pushTop(up[c], g1, r);
                pushTop(down[c], g2, r);
                pushTop(opp[c], g1 + g2 + b3, r);
                pushTop(tot[c], t, r);
                s2[c] += b2;
                s3[c] += b3;
            }
        }
        L = Lnew;
        for (int c = 0; c < 6; ++c) {
            int pu[MAXR + 1], pd[MAXR + 1], po[MAXR + 1], pt[MAXR + 1];
            prefixOf(up[c], r, pu);
            prefixOf(down[c], r, pd);
            prefixOf(opp[c], r, po);
            prefixOf(tot[c], r, pt);
            for (int i = 0; i < NC; ++i) for (int j = 0; j <= r; ++j) contrib[c][i][j] = 0;
            for (int j = 0; j <= r; ++j) {
                contrib[c][(c + 1) % 6][j] += pu[j];
                contrib[c][(c + 5) % 6][j] += pd[j];
                contrib[c][(c + 2) % 6][j] += min(j, s2[c]);
                contrib[c][(c + 3) % 6][j] += min(j, s3[c]);
                contrib[c][6 + (c & 1)][j] += min(j, s2[c]);
                contrib[c][6 + ((c + 1) & 1)][j] += po[j];
                contrib[c][8][j] += pt[j];
            }
        }
        bool feasible = false;
        forEachVector(r, lhs, [&](const int*, const int* d) {
            for (int i = 0; i < NC; ++i) if (d[i] > 0) return false;
            feasible = true;
            return true;
        });
        if (!feasible) return false;
        if (useExclusion && r >= 2) {
            static thread_local vector<Requirement> reqs[6];
            for (int c = 0; c < 6; ++c) reqs[c].clear();
            forEachVector(r - 1, lhs, [&](const int*, const int* d) {
                for (int c = 0; c < 6; ++c) {
                    if (d[c] > 0 || d[(c + 4) % 6] > 0) continue;
                    int req2 = max(d[(c + 2) % 6], d[6 + (c & 1)]);
                    int req3 = d[(c + 3) % 6];
                    if (req2 > 1 || req3 > 1) continue;
                    reqs[c].push_back(Requirement{max(req2, 0), max(req3, 0), d[(c + 1) % 6], d[(c + 5) % 6], d[6 + ((c + 1) & 1)], d[8]});
                }
                return false;
            });
            for (const ShiftValues& v : vals) {
                int c = v.a % 6;
                bool pass = false;
                for (const Requirement& q : reqs[c]) {
                    if (v.b2 >= q.req2 && v.b3 >= q.req3 && v.g1 >= q.x && v.g2 >= q.y && v.g1 + v.g2 + v.b3 >= q.opp && v.tot >= q.tot) { pass = true; break; }
                }
                if (!pass) { clearBit(L, v.a); ++excluded; }
            }
        }
        int bestN = -1, bestCount = INT_MAX;
        for (int i = lo; i <= hi && bestCount > 1; ++i) {
            u64 word = U.w[i];
            while (word) {
                int n = i * 64 + __builtin_ctzll(word);
                word &= word - 1;
                int cnt = 0;
                const Bits& rn = rev[n];
                int top = n >> 6;
                for (int k = 0; k <= top; ++k) cnt += __builtin_popcountll(rn.w[k] & L.w[k]);
                if (cnt < bestCount) { bestCount = cnt; bestN = n; if (cnt <= 1) break; }
            }
        }
        if (bestCount == 0) return false;
        int cands[1400];
        int m = 0;
        for (int k = 0; k <= (bestN >> 6); ++k) {
            u64 word = rev[bestN].w[k] & L.w[k];
            while (word) {
                cands[m++] = k * 64 + __builtin_ctzll(word);
                word &= word - 1;
            }
        }
        sort(cands, cands + m, [&](int x, int y) { return totOf[x] != totOf[y] ? totOf[x] > totOf[y] : x < y; });
        Bits Lchild = L;
        bool any = false;
        for (int idx = 0; idx < m; ++idx) {
            int a = cands[idx];
            clearBit(Lchild, a);
            Bits Uc;
            for (int i = 0; i < W; ++i) Uc.w[i] = U.w[i] & ~cov[a].w[i];
            chosen.push_back(a);
            bool res = solve(Uc, Lchild, r - 1, depth + 1);
            chosen.pop_back();
            if (res) { any = true; if (stopOnFirst) return true; }
        }
        return any;
    }
};

static void setup() {
    isPrime.assign(N + 1, 1);
    isPrime[0] = 0;
    if (N >= 1) isPrime[1] = 0;
    for (int i = 2; (long long)i * i <= N; ++i)
        if (isPrime[i]) for (int j = i * i; j <= N; j += i) isPrime[j] = 0;
    for (int t = 0; t < 6; ++t) {
        memset(&classMask[t], 0, sizeof(Bits));
        for (int n = 0; n <= N; ++n) if (n % 6 == t) setBit(classMask[t], n);
    }
    cov.assign(N + 1, Bits{});
    covUp.assign(N + 1, Bits{});
    rev.assign(N + 1, Bits{});
    for (int a = 0; a <= N; ++a) {
        memset(&cov[a], 0, sizeof(Bits));
        memset(&covUp[a], 0, sizeof(Bits));
        memset(&rev[a], 0, sizeof(Bits));
    }
    for (int a = 0; a + 2 <= N; ++a)
        for (int p = 2; a + p <= N; ++p)
            if (isPrime[p]) {
                setBit(cov[a], a + p);
                setBit(rev[a + p], a);
                if ((a + p) % 6 == (a + 1) % 6 && p >= 5) setBit(covUp[a], a + p);
            }
}

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: %s N K threads [splitDepth] [exclusion] [wrongBound] [mode] [log]\n", argv[0]);
        return 1;
    }
    N = atoi(argv[1]);
    K = atoi(argv[2]);
    int threads = atoi(argv[3]);
    splitDepth = argc > 4 ? atoi(argv[4]) : 3;
    useExclusion = argc > 5 ? atoi(argv[5]) : 1;
    wrongBound = argc > 6 ? atoi(argv[6]) : 0;
    string mode = argc > 7 ? argv[7] : "first";
    string logPath = argc > 8 ? argv[8] : "";
    if (N + 1 > W * 64 || K > MAXR) { fprintf(stderr, "limits\n"); return 1; }
    setup();
    Bits U0, L0;
    memset(&U0, 0, sizeof(Bits));
    memset(&L0, 0, sizeof(Bits));
    for (int n = 2; n <= N; ++n) setBit(U0, n);
    for (int a = 0; a + 2 <= N; ++a) setBit(L0, a);
    if (mode == "planted") {
        int seeds = atoi(logPath.c_str());
        int okCount = 0, badCount = 0;
        u64 plantedNodes = 0;
        for (int seed = 1; seed <= seeds; ++seed) {
            mt19937_64 rng(seed * 1000003ULL + N * 31ULL + K);
            vector<int> T;
            set<int> picked;
            picked.insert(0);
            while ((int)picked.size() < K) {
                int a = (rng() % 3 == 0) ? (int)(rng() % (N - 1)) : (int)(rng() % min(N - 1, 64));
                picked.insert(a);
            }
            T.assign(picked.begin(), picked.end());
            Bits U;
            memset(&U, 0, sizeof(Bits));
            for (int a : T) for (int i = 0; i < W; ++i) U.w[i] |= cov[a].w[i];
            Search s;
            s.stopOnFirst = true;
            s.solve(U, L0, K, 0);
            plantedNodes += s.nodes;
            bool verified = false;
            if (s.found && (int)s.solution.size() <= K) {
                Bits C;
                memset(&C, 0, sizeof(Bits));
                for (int a : s.solution) for (int i = 0; i < W; ++i) C.w[i] |= cov[a].w[i];
                verified = true;
                for (int i = 0; i < W; ++i) if (U.w[i] & ~C.w[i]) verified = false;
            }
            if (verified) ++okCount; else ++badCount;
            printf("seed %d nodes %llu found %d\n", seed, (unsigned long long)s.nodes, verified ? 1 : 0);
            fflush(stdout);
        }
        printf("planted N=%d K=%d excl=%d wrong=%d seeds=%d found=%d missed=%d nodes=%llu\n", N, K, useExclusion, wrongBound, seeds, okCount, badCount, (unsigned long long)plantedNodes);
        return 0;
    }
    auto t0 = chrono::steady_clock::now();
    vector<Task> tasks;
    Search root;
    root.stopOnFirst = (mode == "first");
    root.collect = &tasks;
    root.collectDepth = splitDepth;
    root.solve(U0, L0, K, 0);
    u64 totalNodes = root.nodes;
    u64 totalByR[MAXR + 1] = {};
    for (int q = 0; q <= MAXR; ++q) totalByR[q] = root.nodesByR[q];
    fprintf(stderr, "split: %zu tasks at depth %d, root nodes %llu\n", tasks.size(), splitDepth, (unsigned long long)root.nodes);
    vector<char> doneFlag(tasks.size(), 0);
    u64 resumedNodes = 0;
    size_t done = 0;
    FILE* logFile = nullptr;
    if (!logPath.empty()) {
        FILE* in = fopen(logPath.c_str(), "r");
        if (in) {
            size_t idx; unsigned long long nn; int res;
            char line[256];
            while (fgets(line, sizeof line, in)) {
                if (sscanf(line, "task %zu nodes %llu result %d", &idx, &nn, &res) == 3 && idx < tasks.size() && !doneFlag[idx]) {
                    doneFlag[idx] = 1; resumedNodes += nn; ++done;
                }
            }
            fclose(in);
        }
        logFile = fopen(logPath.c_str(), "a");
        fprintf(stderr, "resumed %zu done tasks\n", done);
    }
    totalNodes += resumedNodes;
    atomic<size_t> next(0);
    atomic<bool> stop(false);
    mutex mtx;
    vector<int> bestSolution = root.solution;
    bool found = root.found;
    u64 solutionsCount = root.solutionsCount;
    u64 excludedTotal = root.excluded;
    if (found && root.stopOnFirst) stop = true;
    vector<thread> pool;
    for (int th = 0; th < threads; ++th) {
        pool.emplace_back([&]() {
            while (true) {
                if (stop.load()) return;
                size_t i = next.fetch_add(1);
                if (i >= tasks.size()) return;
                if (doneFlag[i]) continue;
                Search s;
                s.stopOnFirst = (mode == "first");
                s.globalStop = &stop;
                s.chosen = tasks[i].chosen;
                bool res = s.solve(tasks[i].U, tasks[i].L, tasks[i].r, splitDepth);
                lock_guard<mutex> g(mtx);
                if (s.globalStop->load() && !res && !s.found) return;
                totalNodes += s.nodes;
                excludedTotal += s.excluded;
                for (int q = 0; q <= MAXR; ++q) totalByR[q] += s.nodesByR[q];
                solutionsCount += s.solutionsCount;
                ++done;
                if (logFile) {
                    fprintf(logFile, "task %zu nodes %llu result %d\n", i, (unsigned long long)s.nodes, s.found ? 1 : 0);
                    if (s.found) {
                        fprintf(logFile, "cover");
                        for (int x : s.solution) fprintf(logFile, " %d", x);
                        fprintf(logFile, "\n");
                    }
                    fflush(logFile);
                }
                if (s.found && !found) { found = true; bestSolution = s.solution; }
                if (res && s.stopOnFirst) stop = true;
                if (done % 5000 == 0) {
                    double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
                    fprintf(stderr, "progress %zu/%zu tasks nodes %llu elapsed %.1f\n", done, tasks.size(), (unsigned long long)totalNodes, el);
                }
            }
        });
    }
    for (auto& t : pool) t.join();
    if (logFile) fclose(logFile);
    double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    bool complete = (done == tasks.size()) || found;
    printf("N=%d K=%d excl=%d wrong=%d result=%s complete=%d tasks=%zu done=%zu nodes=%llu excluded=%llu solutions=%llu time=%.2f",
           N, K, useExclusion, wrongBound, found ? "COVER" : "NONE", complete ? 1 : 0, tasks.size(), done,
           (unsigned long long)totalNodes, (unsigned long long)excludedTotal, (unsigned long long)solutionsCount, el);
    if (found) {
        vector<int> s = bestSolution;
        sort(s.begin(), s.end());
        printf(" witness=");
        for (size_t i = 0; i < s.size(); ++i) printf("%s%d", i ? "," : "", s[i]);
    }
    printf("\n");
    fprintf(stderr, "nodes by r:");
    for (int q = 0; q <= K; ++q) fprintf(stderr, " %d:%llu", q, (unsigned long long)totalByR[q]);
    fprintf(stderr, "\n");
    return 0;
}
