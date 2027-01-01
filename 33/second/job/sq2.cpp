#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

static const int W = 5;
static const int MAXP = 320;
static const int MAXC = 18;
static const uint64_t LSCALE = 12252240ULL;
static const int32_t LAMCAP = 1 << 26;

static int M = 0;
static int K = 0;
static int NWORDS = 0;
static uint64_t allMask[W];
static uint64_t coverMask[MAXP][W];
static int candCount[MAXP];
static int16_t cand[MAXP][MAXC];
static uint64_t recipL[MAXC + 1];
static int stepFp[256];

struct Params {
    int thetaPct = 200;
    int lagIters = 25;
    int step0 = 6554;
    int decay = 55000;
    int cacheBits = 26;
    int cacheMinR = 2;
    int storePruned = 1;
    int useLagrange = 1;
};
static Params prm;

struct alignas(64) Node {
    uint8_t cap[MAXP];
    uint64_t U[W];
    uint16_t hist[MAXC + 1];
    int nU;
};

struct Weights {
    int32_t lam[MAXP];
    int32_t w[MAXP];
    int64_t S;
    int64_t topBelow;
    bool valid;
};

struct CacheEntry {
    uint64_t key[W];
    uint8_t r;
    uint8_t used;
    uint8_t pad[6];
};

struct SharedCache {
    std::vector<CacheEntry> table;
    std::vector<std::atomic<uint8_t>> locks;
    size_t mask = 0;
    size_t lockMask = 0;

    void init(int bits) {
        if (bits <= 0) return;
        table.assign((size_t)1 << bits, CacheEntry{});
        mask = ((size_t)1 << bits) - 1;
        locks = std::vector<std::atomic<uint8_t>>((size_t)1 << 16);
        for (auto& l : locks) l.store(0);
        lockMask = locks.size() - 1;
    }

    static uint64_t hashKey(const uint64_t* U) {
        uint64_t h = 0x9e3779b97f4a7c15ULL;
        for (int i = 0; i < W; i++) {
            h ^= U[i] + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
            h *= 0xff51afd7ed558ccdULL;
        }
        return h ^ (h >> 33);
    }

    static bool sameKey(const CacheEntry& e, const uint64_t* U) {
        for (int i = 0; i < W; i++)
            if (e.key[i] != U[i]) return false;
        return true;
    }

    void lock(size_t b) {
        auto& l = locks[(b >> 2) & lockMask];
        while (l.exchange(1, std::memory_order_acquire)) {
        }
    }

    void unlock(size_t b) { locks[(b >> 2) & lockMask].store(0, std::memory_order_release); }

    bool fails(const uint64_t* U, int r) {
        if (table.empty() || r < prm.cacheMinR) return false;
        size_t b = (size_t)hashKey(U) & mask & ~(size_t)3;
        bool hit = false;
        lock(b);
        for (int s = 0; s < 4; s++) {
            const CacheEntry& e = table[b + s];
            if (e.used && sameKey(e, U)) {
                hit = e.r >= r;
                break;
            }
        }
        unlock(b);
        return hit;
    }

    void store(const uint64_t* U, int r) {
        if (table.empty() || r < prm.cacheMinR) return;
        size_t b = (size_t)hashKey(U) & mask & ~(size_t)3;
        lock(b);
        int victim = -1;
        for (int s = 0; s < 4; s++) {
            CacheEntry& e = table[b + s];
            if (!e.used) {
                if (victim < 0) victim = s;
                continue;
            }
            if (sameKey(e, U)) {
                if (e.r < r) e.r = (uint8_t)r;
                unlock(b);
                return;
            }
        }
        if (victim < 0) {
            victim = 0;
            for (int s = 1; s < 4; s++)
                if (table[b + s].r < table[b + victim].r) victim = s;
        }
        CacheEntry& e = table[b + victim];
        for (int i = 0; i < W; i++) e.key[i] = U[i];
        e.r = (uint8_t)r;
        e.used = 1;
        unlock(b);
    }
};

static SharedCache cache;

struct Ctx {
    uint64_t nodes = 0;
    uint64_t lagCalls = 0;
    uint64_t lagIters = 0;
    int path[MAXP];
    int depth = 0;
    std::atomic<int>* stop = nullptr;
    std::vector<int> found;
};

static int isqrtInt(int x) {
    int s = 0;
    while ((s + 1) * (s + 1) <= x) s++;
    return s;
}

static bool isSquare(int x) {
    if (x < 0) return false;
    int s = isqrtInt(x);
    return s * s == x;
}

static void setup(int k, int m) {
    K = k;
    M = m;
    if (M < 0 || M >= MAXP || K < 1) {
        fprintf(stderr, "parameters out of range\n");
        exit(2);
    }
    NWORDS = M / 64 + 1;
    memset(allMask, 0, sizeof allMask);
    for (int n = 0; n <= M; n++) allMask[n >> 6] |= 1ULL << (n & 63);
    memset(coverMask, 0, sizeof coverMask);
    for (int d = 0; d <= M; d++)
        for (int j = 0; d + j * j <= M; j++) coverMask[d][(d + j * j) >> 6] |= 1ULL << ((d + j * j) & 63);
    for (int n = 0; n <= M; n++) {
        int c = 0;
        for (int j = isqrtInt(n); j >= 0; j--) cand[n][c++] = (int16_t)(n - j * j);
        candCount[n] = c;
    }
    recipL[0] = 0;
    for (int c = 1; c <= MAXC; c++) recipL[c] = LSCALE / c;
    stepFp[0] = prm.step0;
    for (int i = 1; i < 256; i++) stepFp[i] = (int)(((int64_t)stepFp[i - 1] * prm.decay) >> 16);
}

static inline int firstBit(const uint64_t* U) {
    for (int i = 0; i < W; i++)
        if (U[i]) return i * 64 + __builtin_ctzll(U[i]);
    return -1;
}

static inline bool isEmpty(const uint64_t* U) {
    for (int i = 0; i < W; i++)
        if (U[i]) return false;
    return true;
}

static void nodeFromUncovered(Node& nd, const uint64_t* U) {
    memset(&nd, 0, sizeof nd);
    nd.nU = 0;
    for (int i = 0; i < W; i++) {
        nd.U[i] = U[i] & allMask[i];
        nd.nU += __builtin_popcountll(nd.U[i]);
    }
    for (int d = 0; d <= M; d++) {
        int c = 0;
        for (int i = 0; i < W; i++) c += __builtin_popcountll(coverMask[d][i] & nd.U[i]);
        nd.cap[d] = (uint8_t)c;
        nd.hist[c]++;
    }
}

static inline void applyElement(Node& nd, int e) {
    for (int i = e >> 6; i < NWORDS; i++) {
        uint64_t P = coverMask[e][i] & nd.U[i];
        nd.U[i] ^= P;
        while (P) {
            int p = i * 64 + __builtin_ctzll(P);
            P &= P - 1;
            nd.nU--;
            const int16_t* cd = cand[p];
            int c = candCount[p];
            for (int j = 0; j < c; j++) {
                int d = cd[j];
                uint8_t v = nd.cap[d];
                nd.hist[v]--;
                nd.hist[v - 1]++;
                nd.cap[d] = (uint8_t)(v - 1);
            }
        }
    }
}

static inline bool capacityPrunes(const Node& nd, int r) {
    int need = nd.nU;
    for (int v = MAXC; v >= 1; v--) {
        int h = nd.hist[v];
        int t = h < r ? h : r;
        need -= t * v;
        r -= t;
        if (need <= 0) return false;
        if (r == 0) return true;
    }
    return need > 0;
}

static inline bool ascentPrunes(const Node& nd, int r, int u, int32_t* y, uint64_t& sumOut) {
    alignas(32) uint8_t mc[MAXP + 32];
    memset(mc, 0, sizeof mc);
    for (int j = 0; j * j <= M; j++) {
        int sq = j * j;
        int start = u > sq ? u : sq;
        for (int n = start; n <= M; n++) {
            uint8_t v = nd.cap[n - sq];
            mc[n] = mc[n] > v ? mc[n] : v;
        }
    }
    uint32_t slack[MAXP];
    for (int d = 0; d <= M; d++) slack[d] = (uint32_t)LSCALE;
    int pts[MAXP];
    int np = 0;
    uint64_t sum = 0;
    uint64_t limit = (uint64_t)r * LSCALE;
    for (int i = u >> 6; i < NWORDS; i++) {
        uint64_t x = nd.U[i];
        while (x) {
            int n = i * 64 + __builtin_ctzll(x);
            x &= x - 1;
            pts[np++] = n;
            uint32_t v = (uint32_t)recipL[mc[n]];
            y[n] = (int32_t)v;
            sum += v;
            const int16_t* cd = cand[n];
            int c = candCount[n];
            for (int j = 0; j < c; j++) slack[cd[j]] -= v;
        }
    }
    if (sum > limit) return true;
    for (int i = np - 1; i >= 0; i--) {
        int n = pts[i];
        const int16_t* cd = cand[n];
        int c = candCount[n];
        uint32_t delta = slack[cd[0]];
        for (int j = 1; j < c; j++) delta = std::min(delta, slack[cd[j]]);
        if (!delta) continue;
        sum += delta;
        y[n] += (int32_t)delta;
        if (sum > limit) return true;
        for (int j = 0; j < c; j++) slack[cd[j]] -= delta;
    }
    sumOut = sum;
    return false;
}

static inline int64_t topSelect(const int32_t* w, int n, int r, int32_t guess, int* top, int32_t& tau) {
    int64_t keys[MAXP];
    int cnt;
    for (;;) {
        cnt = 0;
        for (int d = 0; d < n; d++) {
            keys[cnt] = ((int64_t)w[d] << 16) | d;
            cnt += w[d] >= guess;
        }
        if (cnt >= r) break;
        guess = guess - guess / 4 - 1;
    }
    if (cnt > r) std::nth_element(keys, keys + (r - 1), keys + cnt, std::greater<int64_t>());
    int64_t T = 0;
    int32_t mn = INT32_MAX;
    for (int i = 0; i < r; i++) {
        int32_t v = (int32_t)(keys[i] >> 16);
        top[i] = (int)(keys[i] & 0xFFFF);
        T += v;
        mn = std::min(mn, v);
    }
    tau = mn;
    return T;
}

static bool lagrangePrunes(Ctx& cx, const Node& nd, int r, const int32_t* start, Weights& best) {
    alignas(32) int32_t lam[MAXP + 64];
    alignas(32) int32_t w[MAXP + 64];
    int top[MAXP];
    int8_t cov[MAXP + 64];
    int pts[MAXP];
    int np = 0;
    memset(lam, 0, sizeof lam);
    for (int i = 0; i < NWORDS; i++) {
        uint64_t x = nd.U[i];
        while (x) {
            int n = i * 64 + __builtin_ctzll(x);
            x &= x - 1;
            pts[np++] = n;
            int32_t v = start[n];
            lam[n] = v < 0 ? 0 : (v > LAMCAP ? LAMCAP : v);
        }
    }
    cx.lagCalls++;
    best.valid = false;
    int64_t bestS = 0, bestT = 1;
    int32_t guess = -1;
    for (int it = 0;; it++) {
        cx.lagIters++;
        memset(w, 0, sizeof(int32_t) * (M + 1));
        for (int j = 0; j * j <= M; j++) {
            int sq = j * j;
            int lim = M - sq;
            const int32_t* src = lam + sq;
            for (int d = 0; d <= lim; d++) w[d] += src[d];
        }
        int64_t S = 0;
        for (int i = 0; i < np; i++) S += lam[pts[i]];
        if (guess < 0) {
            int32_t mx = 0;
            for (int d = 0; d <= M; d++) mx = std::max(mx, w[d]);
            guess = mx / 2;
        }
        int32_t tau;
        int64_t T = topSelect(w, M + 1, r, guess, top, tau);
        if (S > T) return true;
        if (!best.valid || (__int128)S * bestT > (__int128)bestS * T) {
            bestS = S;
            bestT = T > 0 ? T : 1;
            memcpy(best.lam, lam, sizeof(int32_t) * (M + 1));
            memcpy(best.w, w, sizeof(int32_t) * (M + 1));
            best.S = S;
            best.topBelow = T - tau;
            best.valid = true;
        }
        if (it >= prm.lagIters) break;
        memset(cov, 0, M + 1);
        for (int i = 0; i < r; i++) {
            int d = top[i];
            for (int j = 0; d + j * j <= M; j++) cov[d + j * j]++;
        }
        int64_t g2 = 0;
        for (int i = 0; i < np; i++) {
            int g = 1 - cov[pts[i]];
            g2 += (int64_t)g * g;
        }
        if (g2 == 0) g2 = 1;
        int64_t alpha = (T - S + (int64_t)(((__int128)T * stepFp[it]) >> 16)) / g2;
        if (alpha < 1) alpha = 1;
        if (alpha > LAMCAP) alpha = LAMCAP;
        for (int i = 0; i < np; i++) {
            int n = pts[i];
            int64_t v = (int64_t)lam[n] + alpha * (1 - cov[n]);
            if (v < 0) v = 0;
            if (v > LAMCAP) v = LAMCAP;
            lam[n] = (int32_t)v;
        }
        guess = tau - tau / 16;
    }
    return false;
}

enum { FAIL = 0, FOUND = 1, ABORT = 2 };

static int search(Ctx& cx, const Node& nd, int r, const Weights* inherited) {
    cx.nodes++;
    if ((cx.nodes & 0xFFFF) == 0 && cx.stop->load(std::memory_order_relaxed)) return ABORT;
    if (capacityPrunes(nd, r)) return FAIL;
    if (cache.fails(nd.U, r)) return FAIL;
    int u = firstBit(nd.U);
    Weights wt;
    wt.valid = false;
    int32_t y[MAXP];
    uint64_t sum = 0;
    if (ascentPrunes(nd, r, u, y, sum)) return FAIL;
    if (prm.useLagrange && r >= 2 && r <= M + 1 && (uint64_t)r * LSCALE - sum < (uint64_t)prm.thetaPct * LSCALE / 100) {
        const int32_t* start = (inherited && inherited->valid) ? inherited->lam : y;
        if (lagrangePrunes(cx, nd, r, start, wt)) {
            if (prm.storePruned) cache.store(nd.U, r);
            return FAIL;
        }
    }
    const int16_t* cd = cand[u];
    int c = candCount[u];
    for (int j = 0; j < c; j++) {
        int d = cd[j];
        cx.path[cx.depth] = d;
        if (wt.valid && wt.S - (int64_t)wt.w[d] > wt.topBelow) {
            cx.nodes++;
            continue;
        }
        bool covered = true;
        for (int i = 0; i < NWORDS; i++)
            if (nd.U[i] & ~coverMask[d][i]) {
                covered = false;
                break;
            }
        if (covered) {
            cx.nodes++;
            cx.found.assign(cx.path, cx.path + cx.depth + 1);
            return FOUND;
        }
        if (r == 1) {
            cx.nodes++;
            continue;
        }
        Node child;
        memcpy(&child, &nd, sizeof(Node));
        applyElement(child, d);
        cx.depth++;
        int res = search(cx, child, r - 1, &wt);
        cx.depth--;
        if (res != FAIL) return res;
    }
    cache.store(nd.U, r);
    return FAIL;
}

static bool verifyCover(int k, int n, const std::vector<int>& D) {
    if ((int)D.size() > k) return false;
    std::vector<int> s = D;
    std::sort(s.begin(), s.end());
    if (std::adjacent_find(s.begin(), s.end()) != s.end()) return false;
    for (int d : D)
        if (d < 0 || d > n) return false;
    for (int x = 0; x <= n; x++) {
        bool ok = false;
        for (int d : D)
            if (isSquare(x - d)) {
                ok = true;
                break;
            }
        if (!ok) return false;
    }
    return true;
}

static std::string joinInts(const std::vector<int>& v) {
    std::string s;
    for (size_t i = 0; i < v.size(); i++) {
        if (i) s += ',';
        s += std::to_string(v[i]);
    }
    return s;
}

static std::vector<int> parseInts(const std::string& s) {
    std::vector<int> v;
    size_t pos = 0;
    while (pos < s.size()) {
        size_t q = s.find(',', pos);
        if (q == std::string::npos) q = s.size();
        if (q > pos) v.push_back(atoi(s.substr(pos, q - pos).c_str()));
        pos = q + 1;
    }
    return v;
}

static std::string stateHex(const uint64_t* U) {
    int digits = (M + 4) / 4;
    std::string s(digits, '0');
    for (int i = 0; i < digits; i++) {
        int bit = 4 * (digits - 1 - i);
        int nib = 0;
        for (int b = 0; b < 4; b++) {
            int n = bit + b;
            if (n <= M && ((U[n >> 6] >> (n & 63)) & 1)) nib |= 1 << b;
        }
        s[i] = "0123456789abcdef"[nib];
    }
    return s;
}

struct Piece {
    uint64_t U[W];
    int depth;
    std::vector<int> path;
};

struct KeyHash {
    size_t operator()(const std::vector<uint64_t>& v) const {
        uint64_t h = 1469598103934665603ULL;
        for (uint64_t x : v) h = (h ^ x) * 1099511628211ULL ^ (x >> 29);
        return (size_t)h;
    }
};

static void buildPieces(int split, std::vector<Piece>& pieces, uint64_t& internal) {
    int limit = split < K ? split : K;
    std::vector<Piece> level(1);
    for (int i = 0; i < W; i++) level[0].U[i] = allMask[i];
    level[0].depth = 0;
    internal = 0;
    for (int depth = 0; depth < limit; depth++) {
        std::vector<Piece> next;
        std::unordered_map<std::vector<uint64_t>, size_t, KeyHash> seen;
        for (const Piece& s : level) {
            if (isEmpty(s.U)) {
                pieces.push_back(s);
                continue;
            }
            internal++;
            int u = firstBit(s.U);
            for (int j = 0; j < candCount[u]; j++) {
                int d = cand[u][j];
                Piece c;
                for (int i = 0; i < W; i++) c.U[i] = s.U[i] & ~coverMask[d][i];
                c.depth = depth + 1;
                std::vector<uint64_t> key(c.U, c.U + W);
                if (seen.count(key)) continue;
                seen.emplace(key, next.size());
                c.path = s.path;
                c.path.push_back(d);
                next.push_back(c);
            }
        }
        level.swap(next);
    }
    for (const Piece& s : level) pieces.push_back(s);
}

struct PieceResult {
    int status = -1;
    uint64_t nodes = 0;
    std::vector<int> cover;
};

static std::string pieceFile(const std::string& dir, const Piece& p) {
    return dir + "/p_" + std::to_string(p.depth) + "_" + stateHex(p.U) + ".res";
}

static bool readPieceFile(const std::string& fn, const Piece& p, PieceResult& pr) {
    FILE* f = fopen(fn.c_str(), "r");
    if (!f) return false;
    std::string text;
    char buf[4096];
    size_t got;
    while ((got = fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, got);
    fclose(f);
    int k = -1, m = -1, depth = -1;
    std::string state, result, set;
    uint64_t nodes = 0;
    bool end = false, haveNodes = false;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t eol = text.find('\n', pos);
        if (eol == std::string::npos) eol = text.size();
        std::string line = text.substr(pos, eol - pos);
        pos = eol + 1;
        size_t sp = line.find(' ');
        std::string key = line.substr(0, sp);
        std::string val = sp == std::string::npos ? std::string() : line.substr(sp + 1);
        if (key == "k") k = atoi(val.c_str());
        else if (key == "M") m = atoi(val.c_str());
        else if (key == "depth") depth = atoi(val.c_str());
        else if (key == "state") state = val;
        else if (key == "result") result = val;
        else if (key == "nodes") {
            nodes = strtoull(val.c_str(), nullptr, 10);
            haveNodes = !val.empty();
        } else if (key == "set") set = val;
        else if (key == "end") end = true;
    }
    if (!end || k != K || m != M || depth != p.depth || state != stateHex(p.U) || !haveNodes) return false;
    if (result == "INFEASIBLE") {
        pr.status = FAIL;
    } else if (result == "COVERS") {
        std::vector<int> D = parseInts(set);
        if (!verifyCover(K, M, D)) return false;
        pr.status = FOUND;
        pr.cover = D;
    } else {
        return false;
    }
    pr.nodes = nodes;
    return true;
}

static void writePieceFile(const std::string& dir, const Piece& p, const PieceResult& pr, int tid) {
    std::string fn = pieceFile(dir, p);
    std::string tmp = fn + ".tmp" + std::to_string(tid);
    FILE* f = fopen(tmp.c_str(), "w");
    if (!f) {
        perror("fopen");
        exit(3);
    }
    fprintf(f, "k %d\nM %d\ndepth %d\nstate %s\npath %s\nresult %s\nnodes %llu\n", K, M, p.depth, stateHex(p.U).c_str(),
            p.path.empty() ? "-" : joinInts(p.path).c_str(), pr.status == FOUND ? "COVERS" : "INFEASIBLE",
            (unsigned long long)pr.nodes);
    if (pr.status == FOUND) fprintf(f, "set %s\n", joinInts(pr.cover).c_str());
    fprintf(f, "end\n");
    if (fclose(f) != 0) {
        perror("fclose");
        exit(3);
    }
    if (rename(tmp.c_str(), fn.c_str()) != 0) {
        perror("rename");
        exit(3);
    }
}

static int runPiece(Ctx& cx, const Piece& p, PieceResult& pr) {
    Node root;
    nodeFromUncovered(root, p.U);
    cx.nodes = 0;
    cx.depth = 0;
    cx.found.clear();
    int r = K - p.depth;
    int res;
    if (root.nU == 0) {
        cx.nodes = 1;
        res = FOUND;
    } else if (r <= 0) {
        cx.nodes = 1;
        res = FAIL;
    } else {
        res = search(cx, root, r, nullptr);
    }
    if (res == ABORT) return ABORT;
    pr.status = res;
    pr.nodes = cx.nodes;
    if (res == FOUND) {
        std::vector<int> D = p.path;
        D.insert(D.end(), cx.found.begin(), cx.found.end());
        std::sort(D.begin(), D.end());
        if (!verifyCover(K, M, D)) {
            fprintf(stderr, "internal error: reported cover fails verification\n");
            exit(5);
        }
        pr.cover = D;
    }
    return res;
}

static void usage() {
    fprintf(stderr,
            "usage:\n  sq2 run k N threads splitdepth outdir|- [key=value ...]\n  sq2 verify k N d1,d2,...\n"
            "keys: theta iters step decay cachebits cacheminr storepruned lagrange\n");
    exit(1);
}

static void parseOption(const char* arg) {
    const char* eq = strchr(arg, '=');
    if (!eq) usage();
    std::string key(arg, eq - arg);
    int v = atoi(eq + 1);
    if (key == "theta") prm.thetaPct = v;
    else if (key == "iters") prm.lagIters = v;
    else if (key == "step") prm.step0 = v;
    else if (key == "decay") prm.decay = v;
    else if (key == "cachebits") prm.cacheBits = v;
    else if (key == "cacheminr") prm.cacheMinR = v;
    else if (key == "storepruned") prm.storePruned = v;
    else if (key == "lagrange") prm.useLagrange = v;
    else usage();
}

int main(int argc, char** argv) {
    if (argc < 2) usage();
    std::string mode = argv[1];
    if (mode == "verify") {
        if (argc != 5) usage();
        int k = atoi(argv[2]);
        int n = atoi(argv[3]);
        std::vector<int> D = parseInts(argv[4]);
        bool ok = n >= 0 && verifyCover(k, n, D);
        printf("%s k=%d N=%d size=%zu\n", ok ? "VALID" : "INVALID", k, n, D.size());
        return ok ? 0 : 1;
    }
    if (mode != "run" || argc < 7) usage();
    int k = atoi(argv[2]);
    int m = atoi(argv[3]);
    int threads = atoi(argv[4]);
    int split = atoi(argv[5]);
    std::string outdir = argv[6];
    for (int i = 7; i < argc; i++) parseOption(argv[i]);
    if (threads < 1) threads = 1;
    setup(k, m);
    bool useFiles = outdir != "-";
    std::vector<Piece> pieces;
    uint64_t internal = 0;
    buildPieces(split, pieces, internal);
    if (useFiles) mkdir(outdir.c_str(), 0755);
    std::vector<PieceResult> results(pieces.size());
    std::vector<char> done(pieces.size(), 0);
    size_t already = 0;
    if (useFiles)
        for (size_t i = 0; i < pieces.size(); i++)
            if (readPieceFile(pieceFile(outdir, pieces[i]), pieces[i], results[i])) {
                done[i] = 1;
                already++;
            }
    fprintf(stderr, "k=%d N=%d split=%d pieces=%zu internal=%llu already=%zu threads=%d\n", K, M, split, pieces.size(),
            (unsigned long long)internal, already, threads);
    std::atomic<int> stop(0);
    for (size_t i = 0; i < pieces.size(); i++)
        if (done[i] && results[i].status == FOUND) stop = 1;
    if (!stop) cache.init(prm.cacheBits);
    std::atomic<size_t> next(0);
    std::atomic<size_t> finished(already);
    std::atomic<uint64_t> nodesDone(0);
    std::atomic<uint64_t> lagCalls(0), lagIters(0);
    std::mutex mu;
    auto t0 = std::chrono::steady_clock::now();
    auto lastReport = t0;
    auto worker = [&](int tid) {
        Ctx cx;
        cx.stop = &stop;
        while (!stop.load()) {
            size_t i = next.fetch_add(1);
            if (i >= pieces.size()) break;
            if (done[i]) continue;
            PieceResult pr;
            int res = runPiece(cx, pieces[i], pr);
            if (res == ABORT) break;
            if (useFiles) writePieceFile(outdir, pieces[i], pr, tid);
            std::lock_guard<std::mutex> lk(mu);
            results[i] = pr;
            done[i] = 1;
            nodesDone += pr.nodes;
            size_t f = ++finished;
            if (res == FOUND) stop = 1;
            auto now = std::chrono::steady_clock::now();
            if (std::chrono::duration<double>(now - lastReport).count() > 60 || f == pieces.size()) {
                lastReport = now;
                double el = std::chrono::duration<double>(now - t0).count();
                fprintf(stderr, "progress %zu/%zu nodes=%llu elapsed=%.1f\n", f, pieces.size(),
                        (unsigned long long)nodesDone.load(), el);
            }
        }
        lagCalls += cx.lagCalls;
        lagIters += cx.lagIters;
    };
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; t++) pool.emplace_back(worker, t);
    for (auto& th : pool) th.join();
    double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    uint64_t total = internal;
    size_t missing = 0;
    int foundIdx = -1;
    for (size_t i = 0; i < pieces.size(); i++) {
        if (!done[i]) {
            missing++;
            continue;
        }
        total += results[i].nodes;
        if (results[i].status == FOUND && foundIdx < 0) foundIdx = (int)i;
    }
    fprintf(stderr, "elapsed=%.3f newnodes=%llu rate=%.0f lagcalls=%llu lagiters=%llu\n", el,
            (unsigned long long)nodesDone.load(), el > 0 ? nodesDone.load() / el : 0.0,
            (unsigned long long)lagCalls.load(), (unsigned long long)lagIters.load());
    if (foundIdx >= 0)
        printf("RESULT k=%d N=%d COVERS %s\n", K, M, joinInts(results[foundIdx].cover).c_str());
    else if (missing == 0)
        printf("RESULT k=%d N=%d INFEASIBLE nodes=%llu\n", K, M, (unsigned long long)total);
    else
        printf("RESULT k=%d N=%d INCOMPLETE missing=%zu\n", K, M, missing);
    return 0;
}
