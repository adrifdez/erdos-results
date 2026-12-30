#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64;
constexpr int W = 21;
constexpr int MAXR = 20;

struct Bits {
    u64 w[W];
};

static inline bool testBit(const Bits& b, int i) { return (b.w[i >> 6] >> (i & 63)) & 1ULL; }
static inline void setBit(Bits& b, int i) { b.w[i >> 6] |= 1ULL << (i & 63); }
static inline void clearBit(Bits& b, int i) { b.w[i >> 6] &= ~(1ULL << (i & 63)); }

int N, K;
int splitDepth;
int boundMode;
int wrongBound;
vector<char> isPrime;
vector<Bits> cov, covUp, rev;
Bits classMask[6];

struct Task {
    Bits U, L;
    int r;
    vector<int> chosen;
};

struct Search {
    u64 nodes = 0;
    u64 nodesByR[MAXR + 1] = {};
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

    struct Tables {
        int up[6][MAXR + 1];
        int down[6][MAXR + 1];
        int opp[6][MAXR + 1];
        int tot[6][MAXR + 1];
        int s2[6], s3[6];
    };

    static void prefixOf(const TopList& t, int r, int* out) {
        out[0] = 0;
        for (int j = 1; j <= r; ++j) out[j] = out[j - 1] + (j <= t.cnt ? t.v[j - 1] : 0);
    }

    static inline int capped(int j, int c) { return j < c ? j : c; }

    bool vectorFeasible(const Tables& T, const int* partCount, const int* parityCount, int totalCount, int r) const {
        int n[6];
        int slack = wrongBound;
        for (n[0] = 0; n[0] <= r; ++n[0])
        for (n[1] = 0; n[0] + n[1] <= r; ++n[1])
        for (n[2] = 0; n[0] + n[1] + n[2] <= r; ++n[2])
        for (n[3] = 0; n[0] + n[1] + n[2] + n[3] <= r; ++n[3])
        for (n[4] = 0; n[0] + n[1] + n[2] + n[3] + n[4] <= r; ++n[4]) {
            n[5] = r - n[0] - n[1] - n[2] - n[3] - n[4];
            int total = 0;
            for (int c = 0; c < 6; ++c) total += T.tot[c][n[c]];
            if (total < totalCount + slack) continue;
            bool ok = true;
            for (int q = 0; q < 2 && ok; ++q) {
                int s = 0;
                for (int c = 0; c < 6; ++c) {
                    if ((c & 1) != q) s += T.opp[c][n[c]];
                    else s += capped(n[c], T.s2[c]);
                }
                if (s < parityCount[q] + slack) ok = false;
            }
            if (!ok) continue;
            if (boundMode >= 2) {
                for (int t = 0; t < 6 && ok; ++t) {
                    int cm1 = (t + 5) % 6, cp1 = (t + 1) % 6, cm2 = (t + 4) % 6, cm3 = (t + 3) % 6;
                    int s = T.up[cm1][n[cm1]] + T.down[cp1][n[cp1]] + capped(n[cm2], T.s2[cm2]) + capped(n[cm3], T.s3[cm3]);
                    if (s < partCount[t] + slack) ok = false;
                }
            }
            if (ok) return true;
        }
        return false;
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
        int maxU = hi * 64 + 63 - __builtin_clzll(U.w[hi]);
        int partCount[6] = {0, 0, 0, 0, 0, 0};
        for (int t = 0; t < 6; ++t)
            for (int i = lo; i <= hi; ++i) partCount[t] += __builtin_popcountll(U.w[i] & classMask[t].w[i]);
        int parityCount[2] = {partCount[0] + partCount[2] + partCount[4], partCount[1] + partCount[3] + partCount[5]};
        int totalCount = parityCount[0] + parityCount[1];

        TopList up[6], down[6], opp[6], tot[6];
        int s2[6] = {0, 0, 0, 0, 0, 0}, s3[6] = {0, 0, 0, 0, 0, 0};
        for (int c = 0; c < 6; ++c) { up[c].cnt = down[c].cnt = opp[c].cnt = tot[c].cnt = 0; }
        static thread_local vector<int> totOf;
        if ((int)totOf.size() < N + 2) totOf.assign(N + 2, 0);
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
                pushTop(up[c], g1, r);
                pushTop(down[c], g2, r);
                pushTop(opp[c], g1 + g2 + b3, r);
                pushTop(tot[c], t, r);
                s2[c] += b2;
                s3[c] += b3;
            }
        }
        L = Lnew;
        if (boundMode >= 1) {
            Tables T;
            for (int c = 0; c < 6; ++c) {
                prefixOf(up[c], r, T.up[c]);
                prefixOf(down[c], r, T.down[c]);
                prefixOf(opp[c], r, T.opp[c]);
                prefixOf(tot[c], r, T.tot[c]);
                T.s2[c] = s2[c];
                T.s3[c] = s3[c];
            }
            if (!vectorFeasible(T, partCount, parityCount, totalCount, r)) return false;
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
        fprintf(stderr, "usage: %s N K threads [splitDepth] [boundMode] [wrongBound] [mode]\n", argv[0]);
        return 1;
    }
    N = atoi(argv[1]);
    K = atoi(argv[2]);
    int threads = atoi(argv[3]);
    splitDepth = argc > 4 ? atoi(argv[4]) : 3;
    boundMode = argc > 5 ? atoi(argv[5]) : 2;
    wrongBound = argc > 6 ? atoi(argv[6]) : 0;
    string mode = argc > 7 ? argv[7] : "first";
    if (N + 1 > W * 64 || K > MAXR) { fprintf(stderr, "limits\n"); return 1; }
    setup();
    Bits U0, L0;
    memset(&U0, 0, sizeof(Bits));
    memset(&L0, 0, sizeof(Bits));
    for (int n = 2; n <= N; ++n) setBit(U0, n);
    for (int a = 0; a + 2 <= N; ++a) setBit(L0, a);
    auto t0 = chrono::steady_clock::now();
    vector<Task> tasks;
    Search root;
    root.stopOnFirst = (mode == "first");
    root.collect = &tasks;
    root.collectDepth = splitDepth;
    bool rootFound = root.solve(U0, L0, K, 0);
    u64 totalNodes = root.nodes;
    fprintf(stderr, "split: %zu tasks at depth %d, root nodes %llu\n", tasks.size(), splitDepth, (unsigned long long)root.nodes);
    atomic<size_t> next(0);
    atomic<bool> stop(false);
    mutex mtx;
    vector<int> bestSolution = root.solution;
    bool found = root.found;
    u64 solutionsCount = root.solutionsCount;
    if (found && root.stopOnFirst) stop = true;
    size_t done = 0;
    u64 totalByR[MAXR + 1] = {};
    vector<thread> pool;
    for (int th = 0; th < threads; ++th) {
        pool.emplace_back([&]() {
            while (true) {
                if (stop.load()) return;
                size_t i = next.fetch_add(1);
                if (i >= tasks.size()) return;
                Search s;
                s.stopOnFirst = (mode == "first");
                s.globalStop = &stop;
                s.chosen = tasks[i].chosen;
                bool res = s.solve(tasks[i].U, tasks[i].L, tasks[i].r, splitDepth);
                lock_guard<mutex> g(mtx);
                totalNodes += s.nodes;
                for (int q = 0; q <= MAXR; ++q) totalByR[q] += s.nodesByR[q];
                solutionsCount += s.solutionsCount;
                ++done;
                if (s.found && !found) { found = true; bestSolution = s.solution; }
                if (res && s.stopOnFirst) stop = true;
                if (done % 2000 == 0) {
                    double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
                    fprintf(stderr, "progress %zu/%zu tasks nodes %llu elapsed %.1f\n", done, tasks.size(), (unsigned long long)totalNodes, el);
                }
            }
        });
    }
    for (auto& t : pool) t.join();
    double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    bool complete = (done == tasks.size()) || found;
    printf("N=%d K=%d bound=%d wrong=%d result=%s complete=%d tasks=%zu done=%zu nodes=%llu solutions=%llu time=%.2f",
           N, K, boundMode, wrongBound, found ? "COVER" : "NONE", complete ? 1 : 0, tasks.size(), done,
           (unsigned long long)totalNodes, (unsigned long long)solutionsCount, el);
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
    (void)rootFound;
    return 0;
}
