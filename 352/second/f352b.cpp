#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using u64 = std::uint64_t;
using Point = std::pair<int, int>;

static int N;
static int side;
static int windowWords;
static std::vector<u64> forbiddenTable;
static std::vector<u64> farTable;

static bool forbiddenTriangle(long long dx, long long dy, long long ex, long long ey) {
    long long twiceArea = dx * ey - dy * ex;
    if (twiceArea < 0) twiceArea = -twiceArea;
    long long d1 = dx * dx + dy * dy;
    long long d2 = ex * ex + ey * ey;
    long long fx = ex - dx, fy = ey - dy;
    long long d3 = fx * fx + fy * fy;
    long long diameterSquared = std::max(d1, std::max(d2, d3));
    long long gap = twiceArea - 2LL * N;
    return gap * gap <= 4 * diameterSquared;
}

static size_t tableIndex(int dx, int dy, int ey) {
    return (((size_t)(dy + N - 1) * side + (dx + N - 1)) * side + (ey + N - 1)) * windowWords;
}

static void buildTables(int threads) {
    side = 2 * N - 1;
    windowWords = (side + 63) / 64 + 1;
    forbiddenTable.assign((size_t)side * side * side * windowWords, 0);
    farTable.assign((size_t)side * windowWords, 0);
    for (int ey = -(N - 1); ey <= N - 1; ++ey)
        for (int ex = -(N - 1); ex <= N - 1; ++ex)
            if ((long long)ex * ex + (long long)ey * ey >= (long long)N * N) {
                int bit = ex + N - 1;
                farTable[(size_t)(ey + N - 1) * windowWords + bit / 64] |= 1ULL << (bit % 64);
            }
    std::atomic<int> nextRow{-(N - 1)};
    std::vector<std::thread> workers;
    for (int t = 0; t < threads; ++t)
        workers.emplace_back([&]() {
            for (;;) {
                int dy = nextRow.fetch_add(1);
                if (dy > N - 1) break;
                for (int dx = -(N - 1); dx <= N - 1; ++dx)
                    for (int ey = -(N - 1); ey <= N - 1; ++ey) {
                        u64* window = &forbiddenTable[tableIndex(dx, dy, ey)];
                        for (int ex = -(N - 1); ex <= N - 1; ++ex)
                            if (forbiddenTriangle(dx, dy, ex, ey)) {
                                int bit = ex + N - 1;
                                window[bit / 64] |= 1ULL << (bit % 64);
                            }
                    }
            }
        });
    for (auto& worker : workers) worker.join();
}

static std::mutex bestMutex;
static std::atomic<int> bestSize{0};
static std::vector<Point> bestWitness;

struct Level {
    std::vector<int> cells;
    std::vector<u64> conflicts;
    std::vector<int> order;
    std::vector<int> colour;
    std::vector<int> position;
};

template <int K>
class Solver {
public:
    long long nodes = 0;
    long long nodeLimit = 0;

    void solveGroup(int width, int height, int a) {
        W = width;
        H = height;
        R = H + 1;
        M = R * K;
        stride = 64 * K;
        for (int k = 0; k < K; ++k) {
            int bits = std::min(64, std::max(0, W + 1 - 64 * k));
            rowMask[k] = bits == 64 ? ~0ULL : ((1ULL << bits) - 1);
        }
        baseCells.clear();
        for (int y = 0; y <= H; ++y)
            for (int x = 0; x <= W; ++x) {
                if (x == 0 && y <= a) continue;
                long long dx = x, dy = y - a;
                if (dx * dx + dy * dy >= (long long)N * N) continue;
                baseCells.push_back(y * stride + x);
            }
        baseConflicts.resize(baseCells.size() * M);
        for (size_t i = 0; i < baseCells.size(); ++i) {
            int w = baseCells[i];
            u64* m = &baseConflicts[i * M];
            writeFar(m, w % stride, w / stride);
            orForbidden(m, 0, a, w % stride, w / stride);
        }
        for (int c = 0; a + c <= H; ++c) {
            if ((long long)W * W + (long long)(c - a) * (c - a) >= (long long)N * N) continue;
            solveTask(a, c);
        }
    }

    long long selfTest(int width, int height, unsigned seed) {
        W = width;
        H = height;
        R = H + 1;
        M = R * K;
        stride = 64 * K;
        for (int k = 0; k < K; ++k) {
            int bits = std::min(64, std::max(0, W + 1 - 64 * k));
            rowMask[k] = bits == 64 ? ~0ULL : ((1ULL << bits) - 1);
        }
        long long mismatches = 0;
        std::vector<u64> m(M);
        for (int trial = 0; trial < 200; ++trial) {
            seed = seed * 1103515245u + 12345u;
            int vx = (seed >> 8) % (W + 1);
            seed = seed * 1103515245u + 12345u;
            int vy = (seed >> 8) % (H + 1);
            seed = seed * 1103515245u + 12345u;
            int wx = (seed >> 8) % (W + 1);
            seed = seed * 1103515245u + 12345u;
            int wy = (seed >> 8) % (H + 1);
            writeFar(m.data(), wx, wy);
            for (int y = 0; y <= H; ++y)
                for (int x = 0; x <= W; ++x) {
                    int cell = y * stride + x;
                    bool bit = m[cell >> 6] >> (cell & 63) & 1;
                    long long dx = x - wx, dy = y - wy;
                    if (bit != (dx * dx + dy * dy >= (long long)N * N)) ++mismatches;
                }
            std::fill(m.begin(), m.end(), 0);
            orForbidden(m.data(), vx, vy, wx, wy);
            for (int y = 0; y <= H; ++y)
                for (int x = 0; x <= W; ++x) {
                    int cell = y * stride + x;
                    bool bit = m[cell >> 6] >> (cell & 63) & 1;
                    if (bit != forbiddenTriangle(wx - vx, wy - vy, x - vx, y - vy)) ++mismatches;
                }
            for (int j = 0; j < M; ++j)
                for (int b = 0; b < 64; ++b)
                    if ((m[j] >> b & 1) && (j % K) * 64 + b > W) ++mismatches;
        }
        return mismatches;
    }

private:
    int W = 0, H = 0, R = 1, M = 1, stride = 64;
    u64 rowMask[K];
    std::vector<int> baseCells;
    std::vector<u64> baseConflicts;
    std::vector<Point> chosen;
    std::deque<Level> levels;
    long long nodesAtStart = 0;
    bool aborted = false;

    void ensureLevel(int depth) {
        while ((int)levels.size() <= depth) levels.emplace_back();
        Level& level = levels[depth];
        if ((int)level.position.size() < R * stride) level.position.assign((size_t)R * stride, -1);
    }

    bool hasBit(const std::vector<u64>& set, int cell) const { return set[cell >> 6] >> (cell & 63) & 1; }

    void writeFar(u64* m, int wx, int wy) const {
        int shift = N - 1 - wx;
        for (int y = 0; y <= H; ++y) extractInto(&m[y * K], &farTable[(size_t)(y - wy + N - 1) * windowWords], shift, false);
    }

    void orForbidden(u64* m, int vx, int vy, int wx, int wy) const {
        size_t base = tableIndex(wx - vx, wy - vy, -(N - 1));
        int shift = N - 1 - vx;
        for (int y = 0; y <= H; ++y) {
            int ey = y - vy;
            extractInto(&m[y * K], &forbiddenTable[base + (size_t)(ey + N - 1) * windowWords], shift, true);
        }
    }

    void extractInto(u64* out, const u64* window, int shift, bool accumulate) const {
        int q = shift >> 6, r = shift & 63;
        for (int k = 0; k < K; ++k) {
            u64 lo = window[q + k] >> r;
            u64 hi = r ? window[q + k + 1] << (64 - r) : 0;
            u64 value = (lo | hi) & rowMask[k];
            out[k] = accumulate ? (out[k] | value) : value;
        }
    }

    bool rowEmpty(const std::vector<u64>& set, int y) const {
        for (int k = 0; k < K; ++k)
            if (set[y * K + k]) return false;
        return true;
    }

    bool rowDisjoint(const std::vector<u64>& set, const u64* conflicts, int y) const {
        for (int k = 0; k < K; ++k)
            if (set[y * K + k] & ~conflicts[y * K + k]) return false;
        return true;
    }

    bool touchesRow(int y) const {
        for (auto& f : chosen)
            if (f.second == y) return true;
        return false;
    }

    void record() {
        int size = (int)chosen.size();
        if (size <= bestSize.load()) return;
        if (!touchesRow(0) || !touchesRow(H)) return;
        std::lock_guard<std::mutex> lock(bestMutex);
        if (size > bestSize.load()) {
            bestSize.store(size);
            bestWitness = chosen;
        }
    }

    void solveTask(int a, int c) {
        nodesAtStart = nodes;
        aborted = false;
        chosen.assign({{0, a}, {W, c}});
        record();
        ensureLevel(0);
        Level& root = levels[0];
        root.cells.clear();
        std::vector<size_t> source;
        for (size_t i = 0; i < baseCells.size(); ++i) {
            int w = baseCells[i];
            int x = w % stride, y = w / stride;
            if (x == W && y >= c) continue;
            long long dx = x - W, dy = y - c;
            if (dx * dx + dy * dy >= (long long)N * N) continue;
            if (forbiddenTriangle(W, c - a, x, y - a)) continue;
            root.cells.push_back(w);
            source.push_back(i);
        }
        int n = (int)root.cells.size();
        if (2 + n <= bestSize.load()) return;
        std::vector<u64> pool(M, 0);
        for (int w : root.cells) pool[w >> 6] |= 1ULL << (w & 63);
        if (a != 0 && c != 0 && rowEmpty(pool, 0)) return;
        if (a != H && c != H && rowEmpty(pool, H)) return;
        if (root.conflicts.size() < (size_t)n * M) root.conflicts.resize((size_t)n * M);
        for (int i = 0; i < n; ++i) {
            int w = root.cells[i];
            u64* m = &root.conflicts[(size_t)i * M];
            std::memcpy(m, &baseConflicts[source[i] * M], sizeof(u64) * M);
            orForbidden(m, W, c, w % stride, w / stride);
            for (int j = 0; j < M; ++j) m[j] &= pool[j];
        }
        expand(0, pool);
    }

    bool filterBySupport(Level& L, std::vector<u64>& pool) {
        bool row0 = touchesRow(0), rowH = touchesRow(H);
        if (row0 && rowH) return true;
        int n = (int)L.cells.size();
        bool changed = true, removed = false;
        while (changed) {
            changed = false;
            for (int i = 0; i < n; ++i) {
                int w = L.cells[i];
                if (!hasBit(pool, w)) continue;
                int wy = w / stride;
                const u64* m = &L.conflicts[(size_t)i * M];
                bool supported = true;
                if (!row0 && wy != 0 && rowDisjoint(pool, m, 0)) supported = false;
                if (supported && !rowH && wy != H && rowDisjoint(pool, m, H)) supported = false;
                if (!supported) {
                    pool[w >> 6] &= ~(1ULL << (w & 63));
                    changed = removed = true;
                }
            }
        }
        if (!row0 && rowEmpty(pool, 0)) return false;
        if (!rowH && rowEmpty(pool, H)) return false;
        if (removed) {
            int kept = 0;
            for (int i = 0; i < n; ++i) {
                int w = L.cells[i];
                if (!hasBit(pool, w)) continue;
                if (kept != i) {
                    L.cells[kept] = w;
                    std::memmove(&L.conflicts[(size_t)kept * M], &L.conflicts[(size_t)i * M], sizeof(u64) * M);
                }
                ++kept;
            }
            L.cells.resize(kept);
        }
        return true;
    }

    int colourCandidates(Level& L, const std::vector<u64>& pool) {
        int n = (int)L.cells.size();
        for (int i = 0; i < n; ++i) L.position[L.cells[i]] = i;
        L.order.clear();
        L.colour.clear();
        std::vector<u64> uncoloured(pool), queue(M);
        int colour = 0, remaining = n;
        while (remaining > 0) {
            ++colour;
            queue = uncoloured;
            int word = 0;
            for (;;) {
                while (word < M && queue[word] == 0) ++word;
                if (word == M) break;
                int cell = word * 64 + __builtin_ctzll(queue[word]);
                L.order.push_back(cell);
                L.colour.push_back(colour);
                uncoloured[word] &= ~(1ULL << (cell & 63));
                queue[word] &= ~(1ULL << (cell & 63));
                --remaining;
                const u64* m = &L.conflicts[(size_t)L.position[cell] * M];
                for (int j = word; j < M; ++j) queue[j] &= m[j];
            }
        }
        return colour;
    }

    void branchOn(int depth, int cell, const std::vector<u64>& alive, bool row0, bool rowH) {
        Level& L = levels[depth];
        int vx = cell % stride, vy = cell / stride;
        const u64* mv = &L.conflicts[(size_t)L.position[cell] * M];
        std::vector<u64> next(M);
        for (int j = 0; j < M; ++j) next[j] = alive[j] & ~mv[j];
        next[cell >> 6] &= ~(1ULL << (cell & 63));
        bool t0 = row0 || vy == 0, tH = rowH || vy == H;
        if ((!t0 && rowEmpty(next, 0)) || (!tH && rowEmpty(next, H))) return;
        chosen.push_back({vx, vy});
        record();
        Level& child = levels[depth + 1];
        child.cells.clear();
        for (int j = 0; j < M; ++j) {
            u64 bits = next[j];
            while (bits) {
                child.cells.push_back(j * 64 + __builtin_ctzll(bits));
                bits &= bits - 1;
            }
        }
        int nc = (int)child.cells.size();
        if (nc > 0 && (int)chosen.size() + nc > bestSize.load()) {
            if (child.conflicts.size() < (size_t)nc * M) child.conflicts.resize((size_t)nc * M);
            for (int k = 0; k < nc; ++k) {
                int w = child.cells[k];
                u64* m = &child.conflicts[(size_t)k * M];
                std::memcpy(m, &L.conflicts[(size_t)L.position[w] * M], sizeof(u64) * M);
                orForbidden(m, vx, vy, w % stride, w / stride);
                for (int j = 0; j < M; ++j) m[j] &= next[j];
            }
            expand(depth + 1, next);
        }
        chosen.pop_back();
    }

    void expand(int depth, const std::vector<u64>& given) {
        ++nodes;
        if (nodeLimit && nodes - nodesAtStart > nodeLimit) aborted = true;
        if (aborted) return;
        ensureLevel(depth + 1);
        Level& L = levels[depth];
        std::vector<u64> alive(given);
        if (!filterBySupport(L, alive)) return;
        int n = (int)L.cells.size();
        int colours = colourCandidates(L, alive);
        if ((int)chosen.size() + colours <= bestSize.load()) return;
        bool row0 = touchesRow(0), rowH = touchesRow(H);
        for (int i = n - 1; i >= 0; --i) {
            if ((int)chosen.size() + L.colour[i] <= bestSize.load()) return;
            if (!row0 && rowEmpty(alive, 0)) return;
            if (!rowH && rowEmpty(alive, H)) return;
            int cell = L.order[i];
            alive[cell >> 6] &= ~(1ULL << (cell & 63));
            branchOn(depth, cell, alive, row0, rowH);
            if (aborted) return;
        }
    }
};

struct Group {
    int W, H, a;
};

static std::mutex profileMutex;
static std::vector<double> profileSeconds;
static std::vector<long long> profileNodes;

static std::string checkpointPath;
static std::vector<char> groupDone;
static std::mutex checkpointMutex;
static std::chrono::steady_clock::time_point lastCheckpoint;
static double checkpointInterval = 300.0;

static void writeCheckpoint() {
    if (checkpointPath.empty()) return;
    std::string text;
    {
        std::lock_guard<std::mutex> lock(bestMutex);
        text = std::to_string(N) + " " + std::to_string(bestSize.load()) + " " + std::to_string(bestWitness.size());
        for (auto& p : bestWitness) text += " " + std::to_string(p.first) + "," + std::to_string(p.second);
        text += "\n";
    }
    for (char done : groupDone) text += done ? '1' : '0';
    text += "\n";
    std::string temporary = checkpointPath + ".tmp";
    FILE* file = std::fopen(temporary.c_str(), "w");
    if (!file) return;
    bool ok = std::fwrite(text.data(), 1, text.size(), file) == text.size();
    ok = (std::fflush(file) == 0) && ok;
    ok = (std::fclose(file) == 0) && ok;
    if (ok) std::rename(temporary.c_str(), checkpointPath.c_str());
}

static bool readCheckpoint(size_t groupCount) {
    FILE* file = std::fopen(checkpointPath.c_str(), "r");
    if (!file) return false;
    int savedN = 0, savedBest = 0;
    size_t count = 0;
    bool ok = std::fscanf(file, "%d %d %zu", &savedN, &savedBest, &count) == 3 && savedN == N;
    std::vector<Point> witness;
    for (size_t i = 0; ok && i < count; ++i) {
        Point p;
        ok = std::fscanf(file, " %d,%d", &p.first, &p.second) == 2;
        witness.push_back(p);
    }
    std::vector<char> done;
    int ch;
    while (ok && (ch = std::fgetc(file)) != EOF) {
        if (ch == '0' || ch == '1') done.push_back(ch == '1');
    }
    std::fclose(file);
    if (!ok || done.size() != groupCount) return false;
    if (savedBest > bestSize.load()) {
        bestSize.store(savedBest);
        bestWitness = witness;
    }
    groupDone = done;
    return true;
}

static long long runGroups(const std::vector<Group>& groups, size_t count, int threads, long long nodeLimit,
                           bool forceWide) {
    std::atomic<size_t> nextGroup{0};
    std::atomic<long long> nodes{0};
    std::vector<std::thread> workers;
    for (int t = 0; t < threads; ++t)
        workers.emplace_back([&]() {
            Solver<1> narrow;
            Solver<2> wide;
            narrow.nodeLimit = nodeLimit;
            wide.nodeLimit = nodeLimit;
            for (;;) {
                size_t i = nextGroup.fetch_add(1);
                if (i >= count) break;
                if (nodeLimit == 0 && groupDone[i]) continue;
                const Group& g = groups[i];
                auto t0 = std::chrono::steady_clock::now();
                long long before = narrow.nodes + wide.nodes;
                if (forceWide || g.W > 63) wide.solveGroup(g.W, g.H, g.a);
                else narrow.solveGroup(g.W, g.H, g.a);
                double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                {
                    std::lock_guard<std::mutex> lock(profileMutex);
                    profileSeconds[g.W] += dt;
                    profileNodes[g.W] += narrow.nodes + wide.nodes - before;
                }
                if (nodeLimit == 0) {
                    std::lock_guard<std::mutex> lock(checkpointMutex);
                    groupDone[i] = 1;
                    auto now = std::chrono::steady_clock::now();
                    if (std::chrono::duration<double>(now - lastCheckpoint).count() > checkpointInterval) {
                        writeCheckpoint();
                        lastCheckpoint = now;
                    }
                }
            }
            nodes += narrow.nodes + wide.nodes;
        });
    for (auto& worker : workers) worker.join();
    return nodes.load();
}

static bool verifyAvoiding(const std::vector<Point>& set) {
    for (const Point& p : set)
        for (const Point& q : set)
            for (const Point& r : set)
                if (forbiddenTriangle(q.first - p.first, q.second - p.second, r.first - p.first, r.second - p.second))
                    return false;
    return true;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr,
                     "usage: f352b N [--threads T] [--seed-groups G] [--seed-nodes L] [--above B] [--checkpoint FILE] "
                     "[--profile]\n");
        return 1;
    }
    N = std::atoi(argv[1]);
    int threads = 1;
    size_t seedGroups = 300;
    long long seedNodes = 2000;
    int above = 0;
    bool profile = false;
    bool forceWide = false;
    bool selfTestOnly = false;
    for (int k = 2; k < argc; ++k) {
        std::string option = argv[k];
        if (option == "--threads" && k + 1 < argc) threads = std::atoi(argv[++k]);
        else if (option == "--seed-groups" && k + 1 < argc) seedGroups = std::strtoull(argv[++k], nullptr, 10);
        else if (option == "--seed-nodes" && k + 1 < argc) seedNodes = std::atoll(argv[++k]);
        else if (option == "--above" && k + 1 < argc) above = std::atoi(argv[++k]);
        else if (option == "--profile") profile = true;
        else if (option == "--wide") forceWide = true;
        else if (option == "--selftest") selfTestOnly = true;
        else if (option == "--checkpoint" && k + 1 < argc) checkpointPath = argv[++k];
        else if (option == "--checkpoint-seconds" && k + 1 < argc) checkpointInterval = std::atof(argv[++k]);
        else {
            std::fprintf(stderr, "unknown option %s\n", option.c_str());
            return 1;
        }
    }
    if (N < 1 || N > 128 || threads < 1) {
        std::fprintf(stderr, "need 1 <= N <= 128 and threads >= 1\n");
        return 1;
    }
    auto start = std::chrono::steady_clock::now();
    buildTables(threads);
    if (selfTestOnly) {
        long long mismatches = 0;
        for (int W = 1; W <= N - 1; W += std::max(1, N / 7))
            for (int H = 0; H <= W; H += std::max(1, W / 3)) {
                if (W <= 63) mismatches += Solver<1>().selfTest(W, H, 7u * W + 13u * H + 1u);
                mismatches += Solver<2>().selfTest(W, H, 11u * W + 5u * H + 3u);
            }
        std::printf("selftest N=%d mismatches=%lld\n", N, mismatches);
        return mismatches ? 2 : 0;
    }
    double tableSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    profileSeconds.assign(N + 1, 0.0);
    profileNodes.assign(N + 1, 0);
    if (above > 0) {
        bestSize.store(above);
        bestWitness.clear();
    } else {
        bestSize.store(1);
        bestWitness = {{0, 0}};
    }
    std::vector<Group> groups;
    for (int W = 1; W <= N - 1; ++W)
        for (int H = 0; H <= W; ++H)
            for (int a = 0; a <= H; ++a) groups.push_back({W, H, a});
    double centre = 1.6 * std::sqrt((double)N);
    std::stable_sort(groups.begin(), groups.end(), [&](const Group& x, const Group& y) {
        return std::fabs(x.W - centre) + std::fabs(x.H - centre) < std::fabs(y.W - centre) + std::fabs(y.H - centre);
    });
    groupDone.assign(groups.size(), 0);
    bool resumed = !checkpointPath.empty() && above == 0 && readCheckpoint(groups.size());
    lastCheckpoint = std::chrono::steady_clock::now();
    long long nodes = 0;
    size_t seedCount = (above > 0 || resumed) ? 0 : std::min(seedGroups, groups.size());
    nodes += runGroups(groups, seedCount, threads, seedNodes, forceWide);
    int seeded = bestSize.load();
    std::fill(profileSeconds.begin(), profileSeconds.end(), 0.0);
    std::fill(profileNodes.begin(), profileNodes.end(), 0);
    nodes += runGroups(groups, groups.size(), threads, 0, forceWide);
    writeCheckpoint();
    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    if (profile)
        for (int W = 1; W <= N - 1; ++W)
            std::fprintf(stderr, "W=%d seconds=%.3f nodes=%lld\n", W, profileSeconds[W], profileNodes[W]);
    if (bestWitness.empty()) {
        std::printf("%d none_above %d\n", N, above);
    } else {
        if ((int)bestWitness.size() != bestSize.load() || !verifyAvoiding(bestWitness)) {
            std::fprintf(stderr, "witness check failed\n");
            return 2;
        }
        std::printf("%d %d", N, bestSize.load());
        for (auto& p : bestWitness) std::printf(" %d,%d", p.first, p.second);
        std::printf("\n");
    }
    std::fprintf(stderr, "N=%d f=%d seeded=%d resumed=%d groups=%zu nodes=%lld threads=%d table_seconds=%.2f seconds=%.2f\n",
                 N, bestSize.load(), seeded, resumed ? 1 : 0, groups.size(), nodes, threads, tableSeconds, seconds);
    return 0;
}
