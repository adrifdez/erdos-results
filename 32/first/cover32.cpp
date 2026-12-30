#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

using u64 = uint64_t;

constexpr int MAXR = 24;
constexpr int MAXSHIFTS = 2048;
constexpr int INF = 1 << 28;

struct Options {
    int n = 0;
    int k = 0;
    int threads = 1;
    int split = 0;
    int mod6MaxR = 12;
    int rounds = 3;
    int order = 0;
    int lazy = 8;
    bool broken = false;
    bool useParity = true;
    bool useMod6 = true;
    bool useExclusion = true;
    bool stats = false;
    bool precheck = true;
    int pairMaxR = 6;
    bool pairExclusion = true;
    bool pairCritical = true;
    bool pairSkipZero = false;
    long long sampleStride = 1;
    long long sampleOffset = 0;
    int pairExclMaxR = 5;
    std::string doneFile;
};

static Options opt;
static std::vector<uint8_t> isPrime;

struct ShiftInfo {
    uint8_t c, ia, ib, c2, c3;
    uint16_t w2, w3;
    u64 m2, m3;
};

static std::vector<ShiftInfo> shiftInfo;

static std::atomic<long long> nextClaim{0};
static std::atomic<bool> foundFlag{false};
static std::set<long long> donePieces;
static std::mutex outMutex;
static FILE* doneOut = nullptr;
static std::vector<int> foundSet;
static std::vector<uint8_t> followSet;
static std::string followText;
static std::vector<uint8_t> locateSet;
static std::string locateText;

static inline int popc(u64 x) { return __builtin_popcountll(x); }

static void sieve(int limit) {
    isPrime.assign(limit + 1, 1);
    isPrime[0] = 0;
    if (limit >= 1) isPrime[1] = 0;
    for (int i = 2; (long long)i * i <= limit; i++)
        if (isPrime[i])
            for (int j = i * i; j <= limit; j += i) isPrime[j] = 0;
}

struct NodeBound {
    int r;
    int cnt[6];
    int uOdd, uEven;
    int ka[6][MAXR + 1];
    int kb[6][MAXR + 1];
    int te[MAXR + 1];
    int to[MAXR + 1];
    int s2[6];
    int s3[6];
};

struct Thresholds {
    int even;
    int odd;
    int needEven[MAXR + 1];
    int needOdd[MAXR + 1];
    int pairEven[MAXR + 1];
    int pairOdd[MAXR + 1];
};

static inline void pushTop(int* buf, int r, int v) {
    if (v <= buf[r - 1]) return;
    int i = r - 1;
    while (i > 0 && buf[i - 1] < v) {
        buf[i] = buf[i - 1];
        i--;
    }
    buf[i] = v;
}

static void toPrefix(int* buf, int r) {
    int acc = 0;
    int tmp[MAXR + 1];
    tmp[0] = 0;
    for (int i = 0; i < r; i++) {
        acc += buf[i];
        tmp[i + 1] = acc;
    }
    for (int i = 0; i <= r; i++) buf[i] = tmp[i];
}

static void clearLists(NodeBound& b, int r) {
    b.r = r;
    for (int t = 0; t < 6; t++) {
        b.s2[t] = 0;
        b.s3[t] = 0;
        for (int i = 0; i <= r; i++) {
            b.ka[t][i] = 0;
            b.kb[t][i] = 0;
        }
    }
    for (int i = 0; i <= r; i++) {
        b.te[i] = 0;
        b.to[i] = 0;
    }
}

static inline void addShift(NodeBound& b, int r, int a, int g1, int g2, int b2, int b3) {
    int c = shiftInfo[a].c;
    pushTop(b.ka[c], r, g1);
    pushTop(b.kb[c], r, g2);
    b.s2[c] += b2;
    b.s3[c] += b3;
    if (a & 1)
        pushTop(b.to, r, g1 + g2 + b3);
    else
        pushTop(b.te, r, g1 + g2 + b3);
}

static void finishLists(NodeBound& b, int r) {
    for (int t = 0; t < 6; t++) {
        toPrefix(b.ka[t], r);
        toPrefix(b.kb[t], r);
    }
    toPrefix(b.te, r);
    toPrefix(b.to, r);
}

static void sideDeficits(const NodeBound& b, int targetParity, int* best) {
    int r = b.r;
    for (int m = 0; m <= r; m++) best[m] = INF;
    int gA = 1 - targetParity, gB = gA + 2, gC = gA + 4;
    int t0 = gA + 1, t1 = gA + 3, t2 = (gA + 5) % 6;
    int s20 = b.s2[(gA + 5) % 6], s21 = b.s2[gA + 1], s22 = b.s2[gA + 3];
    const int* kaA = b.ka[gA];
    const int* kaB = b.ka[gB];
    const int* kaC = b.ka[gC];
    const int* kbA = b.kb[gA];
    const int* kbB = b.kb[gB];
    const int* kbC = b.kb[gC];
    int s3A = b.s3[gA], s3B = b.s3[gB], s3C = b.s3[gC];
    for (int xa = 0; xa <= r; xa++) {
        for (int xb = 0; xa + xb <= r; xb++) {
            int p0 = b.cnt[t0] - kaA[xa] - kbB[xb];
            int p1 = b.cnt[t1] - kaB[xb] - std::min(xa, s3A);
            int p2 = b.cnt[t2] - kbA[xa] - std::min(xb, s3B);
            for (int xc = 0; xa + xb + xc <= r; xc++) {
                int d0 = p0 - std::min(xc, s3C);
                int d1 = p1 - kbC[xc];
                int d2 = p2 - kaC[xc];
                int total = 0;
                if (d0 > 0) {
                    if (d0 > s20) continue;
                    total += d0;
                }
                if (d1 > 0) {
                    if (d1 > s21) continue;
                    total += d1;
                }
                if (d2 > 0) {
                    if (d2 > s22) continue;
                    total += d2;
                }
                int m = xa + xb + xc;
                if (total < best[m]) best[m] = total;
            }
        }
    }
}

static bool evaluateBound(const NodeBound& b, Thresholds& th) {
    int r = b.r;
    int s2odd = b.s2[1] + b.s2[3] + b.s2[5];
    int s2even = b.s2[0] + b.s2[2] + b.s2[4];
    int singleSlack = opt.broken ? 0 : 1;
    th.even = INF;
    th.odd = INF;
    for (int m = 0; m <= r; m++) {
        th.needEven[m] = INF;
        th.needOdd[m] = INF;
        th.pairEven[m] = INF;
        th.pairOdd[m] = INF;
    }
    if (opt.useParity) {
        bool anyBoth = false;
        for (int ne = 0; ne <= r; ne++) {
            int no = r - ne;
            bool okOdd = b.uOdd <= b.te[ne] + singleSlack * std::min(no, s2odd);
            bool okEven = b.uEven <= b.to[no] + singleSlack * std::min(ne, s2even);
            anyBoth |= okOdd && okEven;
        }
        if (!anyBoth) return false;
    }
    int bestOdd[MAXR + 1], bestEven[MAXR + 1];
    bool mod6 = opt.useMod6 && r <= opt.mod6MaxR;
    if (mod6) {
        sideDeficits(b, 1, bestOdd);
        sideDeficits(b, 0, bestEven);
    }
    bool feasible = false;
    for (int ne = 0; ne <= r; ne++) {
        int no = r - ne;
        int oddSingles = singleSlack * std::min(no, s2odd);
        int evenSingles = singleSlack * std::min(ne, s2even);
        bool okOdd, okEven;
        if (opt.useParity) {
            okOdd = b.uOdd <= b.te[ne] + oddSingles;
            okEven = b.uEven <= b.to[no] + evenSingles;
        } else {
            okOdd = b.uOdd + b.uEven <= b.te[ne] + b.to[no] + oddSingles + evenSingles;
            okEven = true;
        }
        bool okModOdd = true, okModEven = true;
        if (mod6) {
            okModOdd = bestOdd[ne] <= no;
            okModEven = bestEven[no] <= ne;
        }
        if (okOdd && okEven && okModOdd && okModEven) feasible = true;
        if (opt.useParity) {
            if (ne >= 1 && okEven && okModEven && okModOdd) {
                int need = b.uOdd - b.te[ne - 1] - oddSingles;
                if (need < th.even) th.even = need;
                th.needEven[ne] = need;
                if (ne >= 2) th.pairEven[ne] = b.uOdd - b.te[ne - 2] - oddSingles;
            }
            if (no >= 1 && okOdd && okModOdd && okModEven) {
                int need = b.uEven - b.to[no - 1] - evenSingles;
                if (need < th.odd) th.odd = need;
                th.needOdd[no] = need;
                if (no >= 2) th.pairOdd[no] = b.uEven - b.to[no - 2] - evenSingles;
            }
        }
    }
    if (!opt.useParity) {
        th.even = -INF;
        th.odd = -INF;
    }
    return feasible;
}

static int ceilDiv(int a, int b) { return a <= 0 ? 0 : (a + b - 1) / b; }

static void criticalPairs(const NodeBound& b, int& critEven, int& critOdd) {
    int r = b.r;
    int s2odd = b.s2[1] + b.s2[3] + b.s2[5];
    int s2even = b.s2[0] + b.s2[2] + b.s2[4];
    int singleSlack = opt.broken ? 0 : 1;
    int bestOdd[MAXR + 1], bestEven[MAXR + 1];
    bool mod6 = opt.useMod6 && r <= opt.mod6MaxR;
    if (mod6) {
        sideDeficits(b, 1, bestOdd);
        sideDeficits(b, 0, bestEven);
    }
    critEven = INF;
    critOdd = INF;
    for (int ne = 0; ne <= r; ne++) {
        int no = r - ne;
        bool okMod = !mod6 || (bestOdd[ne] <= no && bestEven[no] <= ne);
        if (!okMod) continue;
        int reqOdd = b.uOdd - singleSlack * std::min(no, s2odd);
        int reqEven = b.uEven - singleSlack * std::min(ne, s2even);
        bool okOdd = b.te[ne] >= reqOdd;
        bool okEven = b.to[no] >= reqEven;
        if (okOdd && okEven) {
            int pe = 0, po = 0;
            for (int j = 1; 2 * j <= ne; j++) pe = std::max(pe, ceilDiv(reqOdd - b.te[ne - 2 * j], j));
            for (int j = 1; 2 * j <= no; j++) po = std::max(po, ceilDiv(reqEven - b.to[no - 2 * j], j));
            critEven = std::min(critEven, pe);
            critOdd = std::min(critOdd, po);
        }
    }
}

static long long claimNext() {
    while (true) {
        long long id = nextClaim.fetch_add(1);
        if (opt.sampleStride > 1 && id % opt.sampleStride != opt.sampleOffset) continue;
        std::lock_guard<std::mutex> lock(outMutex);
        if (!donePieces.count(id)) return id;
    }
}

static void recordPiece(long long id, unsigned long long nodes, double sec, const std::vector<int>* sol) {
    std::lock_guard<std::mutex> lock(outMutex);
    donePieces.insert(id);
    if (!doneOut) return;
    if (sol) {
        fprintf(doneOut, "piece %lld nodes %llu sec %.3f FOUND", id, nodes, sec);
        for (size_t i = 0; i < sol->size(); i++) fprintf(doneOut, "%c%d", i ? ',' : ' ', (*sol)[i]);
        fprintf(doneOut, "\n");
    } else {
        fprintf(doneOut, "piece %lld nodes %llu sec %.3f NONE\n", id, nodes, sec);
    }
    fflush(doneOut);
}

struct Stats {
    std::vector<unsigned long long> nodes, evals, lenBefore, lenAfter, lazyCuts, preCuts, pairCuts;
    unsigned long long lazyRounds = 0;
    void init(int k) {
        pairCuts.assign(k + 2, 0);
        preCuts.assign(k + 2, 0);
        nodes.assign(k + 2, 0);
        evals.assign(k + 2, 0);
        lenBefore.assign(k + 2, 0);
        lenAfter.assign(k + 2, 0);
        lazyCuts.assign(k + 2, 0);
    }
};

template <int CW>
struct Engine {
    struct Uset {
        u64 w[6][CW];
    };

    struct Frame {
        int16_t list[MAXSHIFTS];
        uint16_t g1[MAXSHIFTS];
        uint16_t g2[MAXSHIFTS];
        uint8_t b2[MAXSHIFTS];
        uint8_t b3[MAXSHIFTS];
        int len;
        int16_t sorted[MAXSHIFTS];
        uint16_t sortedGen[MAXSHIFTS];
        int nEvenSorted;
        int nOddSorted;
    };

    struct Worker {
        std::vector<uint8_t> dead;
        std::vector<u64> pairBuf;
        std::vector<uint8_t> pairBuilt;
        std::vector<uint8_t> excludeMark;
        std::vector<int> bucketEven;
        std::vector<int> bucketOdd;
        std::vector<Frame> frames;
        Stats st;
        unsigned long long nodes = 0;
        unsigned long long prefixNodes = 0;
        int chosen[MAXR + 1];
        long long pieceCounter = 0;
        long long myClaim = -1;
        bool inPiece = false;
        bool located = false;
        std::vector<int> solution;
    };

    static inline std::vector<u64> covA;
    static inline std::vector<u64> covB;

    static void build() {
        int n = opt.n;
        int shifts = n - 1;
        covA.assign((size_t)shifts * CW, 0);
        covB.assign((size_t)shifts * CW, 0);
        shiftInfo.assign(shifts, ShiftInfo{});
        for (int a = 0; a < shifts; a++) {
            ShiftInfo& s = shiftInfo[a];
            s.c = a % 6;
            s.ia = (a + 1) % 6;
            s.ib = (a + 5) % 6;
            s.c2 = (a + 2) % 6;
            s.c3 = (a + 3) % 6;
            s.w2 = (uint16_t)(((a + 2) / 6) >> 6);
            s.w3 = (uint16_t)(((a + 3) / 6) >> 6);
            s.m2 = (a + 2 <= n) ? (u64(1) << (((a + 2) / 6) & 63)) : 0;
            s.m3 = (a + 3 <= n) ? (u64(1) << (((a + 3) / 6) & 63)) : 0;
            if (a + 2 > n) s.w2 = 0;
            if (a + 3 > n) s.w3 = 0;
            for (int p = 5; a + p <= n; p++) {
                if (!isPrime[p]) continue;
                int t = a + p;
                u64* dst = (p % 6 == 1) ? &covA[(size_t)a * CW] : &covB[(size_t)a * CW];
                dst[(t / 6) >> 6] |= u64(1) << ((t / 6) & 63);
            }
        }
    }

    static inline void gains(const Uset& u, int a, int& g1, int& g2, int& b2, int& b3) {
        const ShiftInfo& s = shiftInfo[a];
        const u64* ga = &covA[(size_t)a * CW];
        const u64* gb = &covB[(size_t)a * CW];
        const u64* ua = u.w[s.ia];
        const u64* ub = u.w[s.ib];
        int x1 = 0, x2 = 0;
        for (int x = 0; x < CW; x++) {
            x1 += popc(ga[x] & ua[x]);
            x2 += popc(gb[x] & ub[x]);
        }
        g1 = x1;
        g2 = x2;
        b2 = (u.w[s.c2][s.w2] & s.m2) != 0;
        b3 = (u.w[s.c3][s.w3] & s.m3) != 0;
    }

    static inline void applyShift(Uset& v, int a) {
        const ShiftInfo& s = shiftInfo[a];
        const u64* ga = &covA[(size_t)a * CW];
        const u64* gb = &covB[(size_t)a * CW];
        for (int x = 0; x < CW; x++) {
            v.w[s.ia][x] &= ~ga[x];
            v.w[s.ib][x] &= ~gb[x];
        }
        v.w[s.c2][s.w2] &= ~s.m2;
        v.w[s.c3][s.w3] &= ~s.m3;
    }

    static bool coversAll(const Uset& u, int a) {
        Uset v = u;
        applyShift(v, a);
        u64 acc = 0;
        for (int t = 0; t < 6; t++)
            for (int x = 0; x < CW; x++) acc |= v.w[t][x];
        return acc == 0;
    }

    static int smallestUncovered(const Uset& u) {
        int best = INF;
        for (int t = 0; t < 6; t++) {
            for (int x = 0; x < CW; x++) {
                if (u.w[t][x]) {
                    int n = 6 * (x * 64 + __builtin_ctzll(u.w[t][x])) + t;
                    if (n < best) best = n;
                    break;
                }
            }
        }
        return best;
    }

    static void counts(const Uset& u, NodeBound& b) {
        int odd = 0, even = 0;
        for (int t = 0; t < 6; t++) {
            int c = 0;
            for (int x = 0; x < CW; x++) c += popc(u.w[t][x]);
            b.cnt[t] = c;
            if (t & 1)
                odd += c;
            else
                even += c;
        }
        b.uOdd = odd;
        b.uEven = even;
    }

    static void reportFound(Worker& w, int depth) {
        std::vector<int> s(w.chosen, w.chosen + depth);
        std::sort(s.begin(), s.end());
        std::lock_guard<std::mutex> lock(outMutex);
        if (!foundFlag.load()) {
            foundSet = s;
            foundFlag.store(true);
        }
        w.solution = s;
    }

    static inline void processShift(const Uset& u, int a, int r, Frame& f, NodeBound& base) {
        int g1, g2, b2, b3;
        gains(u, a, g1, g2, b2, b3);
        if (g1 + g2 + b2 + b3 == 0) return;
        int len = f.len;
        f.list[len] = (int16_t)a;
        f.g1[len] = (uint16_t)g1;
        f.g2[len] = (uint16_t)g2;
        f.b2[len] = (uint8_t)b2;
        f.b3[len] = (uint8_t)b3;
        f.len = len + 1;
        addShift(base, r, a, g1, g2, b2, b3);
    }

    static bool gather(Worker& w, const Uset& u, const Frame* parent, int r, Frame& f, NodeBound& base) {
        clearLists(base, r);
        counts(u, base);
        f.len = 0;
        bool sorted = opt.lazy > 0 && parent->nEvenSorted + parent->nOddSorted > 0;
        if (!sorted) {
            for (int i = 0; i < parent->len; i++) {
                int a = parent->list[i];
                if (!w.dead[a]) processShift(u, a, r, f, base);
            }
            return true;
        }
        int pos[2] = {0, parent->nEvenSorted};
        int end[2] = {parent->nEvenSorted, parent->nEvenSorted + parent->nOddSorted};
        bool done[2] = {pos[0] == end[0], pos[1] == end[1]};
        int batch = opt.lazy;
        NodeBound tmp;
        while (true) {
            for (int p = 0; p < 2; p++) {
                if (done[p]) continue;
                int taken = 0;
                while (pos[p] < end[p] && taken < batch) {
                    int a = parent->sorted[pos[p]++];
                    if (w.dead[a]) continue;
                    processShift(u, a, r, f, base);
                    taken++;
                }
                if (pos[p] == end[p]) done[p] = true;
            }
            if (done[0] && done[1]) return true;
            tmp = base;
            for (int p = 0; p < 2; p++) {
                if (done[p]) continue;
                int v = parent->sortedGen[pos[p]];
                int rem = end[p] - pos[p];
                int copies = std::min(r, rem);
                for (int c = p; c < 6; c += 2) {
                    for (int j = 0; j < copies; j++) {
                        pushTop(tmp.ka[c], r, v);
                        pushTop(tmp.kb[c], r, v);
                    }
                    tmp.s2[c] += rem;
                    tmp.s3[c] += rem;
                }
                for (int j = 0; j < copies; j++) pushTop(p ? tmp.to : tmp.te, r, v);
            }
            finishLists(tmp, r);
            Thresholds th;
            w.st.lazyRounds++;
            if (!evaluateBound(tmp, th)) return false;
            for (int p = 0; p < 2; p++) {
                if (done[p]) continue;
                int theta = p ? th.odd : th.even;
                if (parent->sortedGen[pos[p]] < theta) done[p] = true;
            }
            if (done[0] && done[1]) return true;
            batch *= 2;
        }
    }

    static void buildCross(Worker& w, const Uset& u, int a, int slot, int targetParity) {
        const ShiftInfo& si = shiftInfo[a];
        const u64* ga = &covA[(size_t)a * CW];
        const u64* gb = &covB[(size_t)a * CW];
        u64* m = &w.pairBuf[(size_t)slot * 3 * CW];
        for (int k = 0; k < 3; k++) {
            int t = targetParity + 2 * k;
            for (int x = 0; x < CW; x++) {
                u64 v = 0;
                if (si.ia == t) v |= ga[x];
                if (si.ib == t) v |= gb[x];
                if (si.c3 == t && si.w3 == x) v |= si.m3;
                m[k * CW + x] = v & u.w[t][x];
            }
        }
    }

    static int maxPairCover(Worker& w, const Uset& u, const Frame& f, int p, int critical) {
        int start = p ? f.nEvenSorted : 0;
        int cnt = p ? f.nOddSorted : f.nEvenSorted;
        if (cnt < 2) return INF;
        int targetParity = 1 - p;
        for (int i = 0; i < cnt; i++) w.pairBuilt[i] = 0;
        int best = 0;
        int floor = std::max(critical, 1);
        for (int i = 0; i + 1 < cnt; i++) {
            int gi = f.sortedGen[start + i];
            if (gi + f.sortedGen[start + i + 1] < std::max(best + 1, floor)) break;
            if (!w.pairBuilt[i]) {
                buildCross(w, u, f.sorted[start + i], i, targetParity);
                w.pairBuilt[i] = 1;
            }
            const u64* mi = &w.pairBuf[(size_t)i * 3 * CW];
            for (int j = i + 1; j < cnt; j++) {
                int gj = f.sortedGen[start + j];
                if (gi + gj < std::max(best + 1, floor)) break;
                if (!w.pairBuilt[j]) {
                    buildCross(w, u, f.sorted[start + j], j, targetParity);
                    w.pairBuilt[j] = 1;
                }
                const u64* mj = &w.pairBuf[(size_t)j * 3 * CW];
                int c = 0;
                for (int x = 0; x < 3 * CW; x++) c += popc(mi[x] | mj[x]);
                if (c > best) best = c;
            }
        }
        if (best < floor) return std::max(best, floor - 1);
        return best;
    }

    static void tightenWithPairs(NodeBound& b, int pe, int po) {
        int r = b.r;
        int te[MAXR + 1], to[MAXR + 1];
        for (int m = 0; m <= r; m++) {
            int be = b.te[m], bo = b.to[m];
            for (int j = 1; 2 * j <= m; j++) {
                if (pe < INF) be = std::min(be, j * pe + b.te[m - 2 * j]);
                if (po < INF) bo = std::min(bo, j * po + b.to[m - 2 * j]);
            }
            te[m] = be;
            to[m] = bo;
        }
        for (int m = 0; m <= r; m++) {
            b.te[m] = te[m];
            b.to[m] = to[m];
        }
    }

    static void excludeByThresholds(Frame& f, const Thresholds& th, bool& changed) {
        int keep = 0;
        for (int i = 0; i < f.len; i++) {
            int a = f.list[i];
            int gen = f.g1[i] + f.g2[i] + f.b3[i];
            if ((a & 1) ? (gen < th.odd) : (gen < th.even)) continue;
            if (keep != i) {
                f.list[keep] = f.list[i];
                f.g1[keep] = f.g1[i];
                f.g2[keep] = f.g2[i];
                f.b2[keep] = f.b2[i];
                f.b3[keep] = f.b3[i];
            }
            keep++;
        }
        changed = keep != f.len;
        f.len = keep;
    }

    static bool pairExclusion(Worker& w, const Uset& u, Frame& f, const Thresholds& th, int r) {
        bool changed = false;
        for (int p = 0; p < 2; p++) {
            int start = p ? f.nEvenSorted : 0;
            int cnt = p ? f.nOddSorted : f.nEvenSorted;
            const int* need = p ? th.needOdd : th.needEven;
            const int* need2 = p ? th.pairOdd : th.pairEven;
            int targetParity = 1 - p;
            for (int i = 0; i < cnt; i++) w.pairBuilt[i] = 0;
            for (int i = 0; i < cnt; i++) {
                int a = f.sorted[start + i];
                int gen = f.sortedGen[start + i];
                bool keep = false;
                int tau = INF;
                for (int m = 1; m <= r; m++) {
                    if (need[m] == INF || gen < need[m]) continue;
                    if (m == 1) {
                        keep = true;
                        break;
                    }
                    tau = std::min(tau, need2[m]);
                }
                if (!keep && tau < INF) {
                    if (tau <= gen) {
                        keep = true;
                    } else {
                        if (!w.pairBuilt[i]) {
                            buildCross(w, u, a, i, targetParity);
                            w.pairBuilt[i] = 1;
                        }
                        const u64* mi = &w.pairBuf[(size_t)i * 3 * CW];
                        for (int j = 0; j < cnt && !keep; j++) {
                            if (j == i) continue;
                            if (gen + f.sortedGen[start + j] < tau) break;
                            if (!w.pairBuilt[j]) {
                                buildCross(w, u, f.sorted[start + j], j, targetParity);
                                w.pairBuilt[j] = 1;
                            }
                            const u64* mj = &w.pairBuf[(size_t)j * 3 * CW];
                            int c = 0;
                            for (int x = 0; x < 3 * CW; x++) c += popc(mi[x] | mj[x]);
                            if (c >= tau) keep = true;
                        }
                    }
                }
                if (!keep) {
                    w.excludeMark[a] = 1;
                    changed = true;
                }
            }
        }
        if (!changed) return false;
        int keep = 0;
        for (int i = 0; i < f.len; i++) {
            int a = f.list[i];
            if (w.excludeMark[a]) continue;
            if (keep != i) {
                f.list[keep] = f.list[i];
                f.g1[keep] = f.g1[i];
                f.g2[keep] = f.g2[i];
                f.b2[keep] = f.b2[i];
                f.b3[keep] = f.b3[i];
            }
            keep++;
        }
        f.len = keep;
        int ws = 0, ne = 0;
        int total = f.nEvenSorted + f.nOddSorted;
        for (int i = 0; i < total; i++) {
            int a = f.sorted[i];
            if (w.excludeMark[a]) {
                w.excludeMark[a] = 0;
                continue;
            }
            if (i < f.nEvenSorted) ne++;
            f.sorted[ws] = f.sorted[i];
            f.sortedGen[ws] = f.sortedGen[i];
            ws++;
        }
        f.nOddSorted = ws - ne;
        f.nEvenSorted = ne;
        return true;
    }

    static void sortForChildren(Worker& w, Frame& f) {
        int maxG = 0;
        for (int i = 0; i < f.len; i++) {
            int g = f.g1[i] + f.g2[i] + f.b3[i];
            if (g > maxG) maxG = g;
        }
        int* ce = w.bucketEven.data();
        int* co = w.bucketOdd.data();
        for (int g = 0; g <= maxG + 1; g++) {
            ce[g] = 0;
            co[g] = 0;
        }
        for (int i = 0; i < f.len; i++) {
            int g = f.g1[i] + f.g2[i] + f.b3[i];
            if (f.list[i] & 1)
                co[g]++;
            else
                ce[g]++;
        }
        int pe = 0, totalEven = 0;
        for (int g = maxG; g >= 0; g--) totalEven += ce[g];
        int po = totalEven;
        for (int g = maxG; g >= 0; g--) {
            int x = ce[g];
            ce[g] = pe;
            pe += x;
            int y = co[g];
            co[g] = po;
            po += y;
        }
        for (int i = 0; i < f.len; i++) {
            int a = f.list[i];
            int g = f.g1[i] + f.g2[i] + f.b3[i];
            int slot = (a & 1) ? co[g]++ : ce[g]++;
            f.sorted[slot] = (int16_t)a;
            f.sortedGen[slot] = (uint16_t)g;
        }
        f.nEvenSorted = totalEven;
        f.nOddSorted = f.len - totalEven;
    }

    static bool searchNode(Worker& w, int depth, const Uset& u, const Frame* parent) {
        w.nodes++;
        if (!w.inPiece) w.prefixNodes++;
        w.st.nodes[depth]++;
        int n0 = smallestUncovered(u);
        if (n0 == INF) {
            reportFound(w, depth);
            return true;
        }
        int r = opt.k - depth;
        if (r <= 0) return false;
        if (foundFlag.load(std::memory_order_relaxed)) return false;
        if (r == 1) {
            for (int i = 0; i < parent->len; i++) {
                int a = parent->list[i];
                if (a > n0 - 2 || !isPrime[n0 - a] || w.dead[a]) continue;
                if (coversAll(u, a)) {
                    w.chosen[depth] = a;
                    reportFound(w, depth + 1);
                    return true;
                }
            }
            return false;
        }
        NodeBound b;
        Frame& f = w.frames[depth];
        if (!gather(w, u, parent, r, f, b)) {
            w.st.lazyCuts[depth]++;
            return false;
        }
        finishLists(b, r);
        w.st.evals[depth]++;
        w.st.lenBefore[depth] += f.len;
        int rounds = std::max(1, opt.rounds);
        for (int round = 0; round < rounds; round++) {
            Thresholds th;
            if (!evaluateBound(b, th)) return false;
            if (!opt.useExclusion) break;
            int keep = 0;
            for (int i = 0; i < f.len; i++) {
                int a = f.list[i];
                int gen = f.g1[i] + f.g2[i] + f.b3[i];
                if ((a & 1) ? (gen < th.odd) : (gen < th.even)) continue;
                if (keep != i) {
                    f.list[keep] = f.list[i];
                    f.g1[keep] = f.g1[i];
                    f.g2[keep] = f.g2[i];
                    f.b2[keep] = f.b2[i];
                    f.b3[keep] = f.b3[i];
                }
                keep++;
            }
            if (keep == f.len) break;
            f.len = keep;
            clearLists(b, r);
            for (int i = 0; i < f.len; i++) addShift(b, r, f.list[i], f.g1[i], f.g2[i], f.b2[i], f.b3[i]);
            finishLists(b, r);
            if (round + 1 == rounds) {
                if (!evaluateBound(b, th)) return false;
            }
        }
        bool sortedReady = false;
        if (opt.pairMaxR > 0 && r <= opt.pairMaxR) {
            sortForChildren(w, f);
            sortedReady = true;
            int critE = 0, critO = 0;
            if (opt.pairCritical) criticalPairs(b, critE, critO);
            if (critE >= INF || critO >= INF) {
                w.st.pairCuts[depth]++;
                return false;
            }
            int pe = (opt.pairSkipZero && critE == 0) ? INF : maxPairCover(w, u, f, 0, critE);
            int po = (opt.pairSkipZero && critO == 0) ? INF : maxPairCover(w, u, f, 1, critO);
            for (int round = 0; round < 3; round++) {
                tightenWithPairs(b, pe, po);
                Thresholds th;
                if (!evaluateBound(b, th)) {
                    w.st.pairCuts[depth]++;
                    return false;
                }
                if (!opt.useExclusion || round == 2) break;
                bool changed = false;
                excludeByThresholds(f, th, changed);
                if (changed) sortForChildren(w, f);
                if (opt.pairExclusion && opt.useParity && r <= opt.pairExclMaxR && pairExclusion(w, u, f, th, r)) changed = true;
                if (!changed) break;
                clearLists(b, r);
                for (int i = 0; i < f.len; i++) addShift(b, r, f.list[i], f.g1[i], f.g2[i], f.b2[i], f.b3[i]);
                finishLists(b, r);
            }
        }
        w.st.lenAfter[depth] += f.len;
        int16_t cand[MAXSHIFTS];
        int16_t candPos[MAXSHIFTS];
        int key[MAXSHIFTS];
        int nc = 0;
        for (int i = 0; i < f.len; i++) {
            int a = f.list[i];
            if (a > n0 - 2 || !isPrime[n0 - a]) continue;
            cand[nc] = (int16_t)a;
            candPos[nc] = (int16_t)i;
            int gsum = f.g1[i] + f.g2[i] + f.b2[i] + f.b3[i];
            key[nc] = opt.order == 0 ? -gsum : (opt.order == 1 ? a : -a);
            nc++;
        }
        if (nc == 0) return false;
        int idx[MAXSHIFTS];
        for (int i = 0; i < nc; i++) idx[i] = i;
        std::stable_sort(idx, idx + nc, [&](int x, int y) { return key[x] < key[y]; });
        int16_t ordered[MAXSHIFTS];
        int16_t orderedPos[MAXSHIFTS];
        for (int i = 0; i < nc; i++) {
            ordered[i] = cand[idx[i]];
            orderedPos[i] = candPos[idx[i]];
        }
        if (opt.lazy > 0 && r - 1 >= 2) {
            if (!sortedReady) sortForChildren(w, f);
        } else {
            f.nEvenSorted = 0;
            f.nOddSorted = 0;
        }
        bool result = false;
        int tried = 0;
        int firstChild = 0;
        if (!followSet.empty()) {
            while (firstChild < nc && !followSet[ordered[firstChild]]) firstChild++;
            if (firstChild == nc) {
                fprintf(stderr, "follow: no shift of the set covers %d at depth %d\n", n0, depth);
                return false;
            }
            for (int i = 0; i < firstChild; i++) w.dead[ordered[i]] = 1;
            tried = firstChild;
            nc = firstChild + 1;
        }
        for (int i = firstChild; i < nc; i++) {
            int a = ordered[i];
            w.dead[a] = 1;
            tried++;
            if (opt.precheck && r - 1 >= 2) {
                int j = orderedPos[i];
                const ShiftInfo& si = shiftInfo[a];
                NodeBound cb = b;
                cb.r = r - 1;
                cb.cnt[si.ia] -= f.g1[j];
                cb.cnt[si.ib] -= f.g2[j];
                cb.cnt[si.c2] -= f.b2[j];
                cb.cnt[si.c3] -= f.b3[j];
                cb.uOdd = cb.cnt[1] + cb.cnt[3] + cb.cnt[5];
                cb.uEven = cb.cnt[0] + cb.cnt[2] + cb.cnt[4];
                Thresholds cth;
                if (!evaluateBound(cb, cth)) {
                    w.st.preCuts[depth + 1]++;
                    continue;
                }
            }
            Uset v = u;
            applyShift(v, a);
            w.chosen[depth] = a;
            if (dfs(w, depth + 1, v, &f)) {
                result = true;
                break;
            }
            if (foundFlag.load(std::memory_order_relaxed)) break;
        }
        for (int i = 0; i < tried; i++) w.dead[ordered[i]] = 0;
        return result;
    }

    static bool dfs(Worker& w, int depth, const Uset& u, const Frame* parent) {
        if (!w.inPiece && depth == opt.split) {
            long long id = w.pieceCounter++;
            if (!locateSet.empty() && !w.located) {
                bool inside = true;
                for (int d = 0; d < depth; d++) inside = inside && locateSet[w.chosen[d]];
                if (inside) {
                    w.located = true;
                    std::lock_guard<std::mutex> lock(outMutex);
                    printf("LOCATE piece %lld holds the search path of the given set\n", id);
                }
            }
            if (id != w.myClaim) return false;
            w.inPiece = true;
            unsigned long long before = w.nodes;
            auto t0 = std::chrono::steady_clock::now();
            w.solution.clear();
            bool res = searchNode(w, depth, u, parent);
            double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            w.inPiece = false;
            bool aborted = !res && foundFlag.load();
            if (!aborted) recordPiece(id, w.nodes - before, sec, res ? &w.solution : nullptr);
            w.myClaim = claimNext();
            return res;
        }
        return searchNode(w, depth, u, parent);
    }

    static Uset initialU() {
        Uset u;
        memset(&u, 0, sizeof(u));
        for (int x = 2; x <= opt.n; x++) u.w[x % 6][(x / 6) >> 6] |= u64(1) << ((x / 6) & 63);
        return u;
    }

    static void runWorker(Worker* wp, Frame* root) {
        Worker& w = *wp;
        w.myClaim = claimNext();
        Uset u = initialU();
        dfs(w, 0, u, root);
    }

    static int run() {
        build();
        auto t0 = std::chrono::steady_clock::now();
        Frame* root = new Frame();
        root->len = 0;
        for (int a = 0; a <= opt.n - 2; a++) root->list[root->len++] = (int16_t)a;
        root->nEvenSorted = 0;
        root->nOddSorted = 0;
        int T = std::max(1, opt.threads);
        std::vector<Worker> workers(T);
        for (int t = 0; t < T; t++) {
            workers[t].dead.assign(opt.n + 4, 0);
            workers[t].pairBuf.assign((size_t)MAXSHIFTS * 3 * CW, 0);
            workers[t].pairBuilt.assign(MAXSHIFTS, 0);
            workers[t].excludeMark.assign(opt.n + 4, 0);
            workers[t].bucketEven.assign(2 * (opt.n / 6 + 2) + 8, 0);
            workers[t].bucketOdd.assign(2 * (opt.n / 6 + 2) + 8, 0);
            workers[t].frames.resize(opt.k + 1);
            workers[t].st.init(opt.k);
        }
        std::vector<std::thread> pool;
        for (int t = 0; t < T; t++) pool.emplace_back(runWorker, &workers[t], root);
        for (auto& th : pool) th.join();
        double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        unsigned long long total = workers[0].prefixNodes;
        Stats sum;
        sum.init(opt.k);
        for (auto& w : workers) {
            total += w.nodes - w.prefixNodes;
            for (int d = 0; d <= opt.k; d++) {
                sum.nodes[d] += w.st.nodes[d];
                sum.evals[d] += w.st.evals[d];
                sum.lenBefore[d] += w.st.lenBefore[d];
                sum.lenAfter[d] += w.st.lenAfter[d];
                sum.lazyCuts[d] += w.st.lazyCuts[d];
                sum.preCuts[d] += w.st.preCuts[d];
                sum.pairCuts[d] += w.st.pairCuts[d];
            }
            sum.lazyRounds += w.st.lazyRounds;
        }
        long long pieces = opt.split == 0 ? 1 : workers[0].pieceCounter;
        long long doneCount = 0;
        for (long long id : donePieces)
            if (id < pieces) doneCount++;
        if (opt.sampleStride > 1) {
            long long sampled = 0;
            for (long long id = opt.sampleOffset; id < pieces; id += opt.sampleStride) sampled++;
            printf("SAMPLE stride=%lld offset=%lld pieces_in_sample=%lld done_in_sample=%lld\n", opt.sampleStride, opt.sampleOffset, sampled, doneCount);
        }
        printf("N=%d k=%d threads=%d split=%d pieces=%lld nodes=%llu time=%.3f\n", opt.n, opt.k, T, opt.split, pieces, total, sec);
        if (opt.stats) {
            printf("lazy bound evaluations %llu\n", sum.lazyRounds);
            printf("depth precuts nodes lazycuts evals paircuts avglen_before avglen_after\n");
            for (int d = 0; d <= opt.k; d++)
                printf("%d %llu %llu %llu %llu %llu %llu %llu\n", d, sum.preCuts[d], sum.nodes[d], sum.lazyCuts[d], sum.evals[d], sum.pairCuts[d],
                       sum.evals[d] ? sum.lenBefore[d] / sum.evals[d] : 0, sum.evals[d] ? sum.lenAfter[d] / sum.evals[d] : 0);
        }
        if (foundFlag.load()) {
            printf("RESULT FOUND N=%d k=%d shifts=", opt.n, opt.k);
            for (size_t i = 0; i < foundSet.size(); i++) printf("%s%d", i ? "," : "", foundSet[i]);
            printf("\n");
            return 0;
        }
        if (!opt.doneFile.empty() && opt.split > 0 && doneCount < pieces) {
            printf("RESULT INCOMPLETE N=%d k=%d pieces_done=%lld of %lld\n", opt.n, opt.k, doneCount, pieces);
            return 1;
        }
        printf("RESULT NONE N=%d k=%d nodes=%llu time=%.3f\n", opt.n, opt.k, total, sec);
        return 0;
    }
};

static void usage() {
    fprintf(stderr,
            "usage: cover32 N k [--threads T] [--split D] [--done FILE] [--sample STRIDE OFFSET] [--follow a1,a2,...]\n"
            "               [--stats] [--broken] [--no-parity] [--no-mod6] [--mod6-max-r R] [--no-exclusion] [--rounds R]\n"
            "               [--lazy Q] [--no-precheck] [--pair R] [--no-pair-exclusion] [--pair-excl-max-r R]\n"
            "               [--no-pair-critical] [--pair-skip-zero] [--order 0|1|2] [--locate a1,a2,...]\n");
    exit(2);
}

static std::string headerLine() {
    char buf[256];
    snprintf(buf, sizeof buf, "# cover32 v6 N=%d k=%d split=%d mod6=%d/%d parity=%d excl=%d rounds=%d order=%d lazy=%d precheck=%d pair=%d/%d/%d/%d/%d broken=%d",
             opt.n, opt.k, opt.split, (int)opt.useMod6, opt.mod6MaxR, (int)opt.useParity, (int)opt.useExclusion, opt.rounds,
             opt.order, opt.lazy, (int)opt.precheck, opt.pairMaxR, (int)opt.pairExclusion, opt.pairExclMaxR, (int)opt.pairCritical, (int)opt.pairSkipZero, (int)opt.broken);
    return buf;
}

static void loadDone() {
    if (opt.doneFile.empty()) return;
    std::string header = headerLine();
    FILE* f = fopen(opt.doneFile.c_str(), "r");
    if (f) {
        char line[4096];
        bool first = true;
        while (fgets(line, sizeof line, f)) {
            size_t L = strlen(line);
            if (L && line[L - 1] == '\n') line[--L] = 0;
            if (first) {
                if (header != line) {
                    fprintf(stderr, "done file header mismatch:\n  file: %s\n  this: %s\n", line, header.c_str());
                    exit(3);
                }
                first = false;
                continue;
            }
            long long id;
            if (sscanf(line, "piece %lld", &id) == 1) {
                const char* found = strstr(line, "FOUND ");
                if (found) {
                    std::vector<int> sol;
                    const char* q = found + 6;
                    while (*q) {
                        sol.push_back(atoi(q));
                        while (*q && *q != ',') q++;
                        if (*q == ',') q++;
                    }
                    foundSet = sol;
                    foundFlag.store(true);
                }
                donePieces.insert(id);
            }
        }
        fclose(f);
        doneOut = fopen(opt.doneFile.c_str(), "a");
    } else {
        doneOut = fopen(opt.doneFile.c_str(), "w");
        if (!doneOut) {
            perror("done file");
            exit(3);
        }
        fprintf(doneOut, "%s\n", header.c_str());
        fflush(doneOut);
    }
}

int main(int argc, char** argv) {
    if (argc < 3) usage();
    opt.n = atoi(argv[1]);
    opt.k = atoi(argv[2]);
    for (int i = 3; i < argc; i++) {
        std::string s = argv[i];
        auto next = [&]() -> const char* {
            if (i + 1 >= argc) usage();
            return argv[++i];
        };
        if (s == "--threads")
            opt.threads = atoi(next());
        else if (s == "--split")
            opt.split = atoi(next());
        else if (s == "--done")
            opt.doneFile = next();
        else if (s == "--mod6-max-r")
            opt.mod6MaxR = atoi(next());
        else if (s == "--rounds")
            opt.rounds = atoi(next());
        else if (s == "--lazy")
            opt.lazy = atoi(next());
        else if (s == "--order")
            opt.order = atoi(next());
        else if (s == "--no-parity")
            opt.useParity = false;
        else if (s == "--no-mod6")
            opt.useMod6 = false;
        else if (s == "--no-exclusion")
            opt.useExclusion = false;
        else if (s == "--broken")
            opt.broken = true;
        else if (s == "--stats")
            opt.stats = true;
        else if (s == "--no-precheck")
            opt.precheck = false;
        else if (s == "--pair")
            opt.pairMaxR = atoi(next());
        else if (s == "--no-pair-exclusion")
            opt.pairExclusion = false;
        else if (s == "--follow")
            followText = next();
        else if (s == "--locate")
            locateText = next();
        else if (s == "--sample")
            opt.sampleStride = atoll(next()), opt.sampleOffset = atoll(next());
        else if (s == "--pair-skip-zero")
            opt.pairSkipZero = true;
        else if (s == "--no-pair-critical")
            opt.pairCritical = false;
        else if (s == "--pair-excl-max-r")
            opt.pairExclMaxR = atoi(next());
        else
            usage();
    }
    if (opt.n < 2 || opt.k < 1 || opt.k > MAXR || opt.n > MAXSHIFTS - 8) {
        fprintf(stderr, "N or k out of range\n");
        return 2;
    }
    if (opt.split > opt.k) opt.split = opt.k;
    sieve(opt.n);
    if (!followText.empty()) {
        followSet.assign(opt.n + 4, 0);
        const char* q = followText.c_str();
        while (*q) {
            int a = atoi(q);
            if (a >= 0 && a <= opt.n) followSet[a] = 1;
            while (*q && *q != ',') q++;
            if (*q == ',') q++;
        }
        opt.split = 0;
        opt.doneFile.clear();
    }
    if (!locateText.empty()) {
        locateSet.assign(opt.n + 4, 0);
        const char* q = locateText.c_str();
        while (*q) {
            int a = atoi(q);
            if (a >= 0 && a <= opt.n) locateSet[a] = 1;
            while (*q && *q != ',') q++;
            if (*q == ',') q++;
        }
    }
    loadDone();
    int words = (opt.n / 6) / 64 + 1;
    if (words <= 1) return Engine<1>::run();
    if (words <= 2) return Engine<2>::run();
    if (words <= 3) return Engine<3>::run();
    if (words <= 4) return Engine<4>::run();
    if (words <= 5) return Engine<5>::run();
    return Engine<6>::run();
}
