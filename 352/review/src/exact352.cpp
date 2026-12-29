#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using u64 = std::uint64_t;
using i64 = std::int64_t;

struct Point {
    int x;
    int y;
};

static int gN;

static inline bool tripleAllowed(const Point& p, const Point& q, const Point& r) {
    const i64 ux = q.x - p.x, uy = q.y - p.y, vx = r.x - p.x, vy = r.y - p.y;
    const i64 wx = r.x - q.x, wy = r.y - q.y;
    const i64 twiceArea = std::llabs(ux * vy - uy * vx);
    const i64 maxSq = std::max(ux * ux + uy * uy, std::max(vx * vx + vy * vy, wx * wx + wy * wy));
    const i64 excess = twiceArea - 2 * static_cast<i64>(gN);
    return excess * excess > 4 * maxSq;
}

static inline i64 sqDist(const Point& p, const Point& q) {
    const i64 dx = p.x - q.x, dy = p.y - q.y;
    return dx * dx + dy * dy;
}

struct DiameterTask {
    int a;
    int b;
    i64 d2;
};

struct TaskResult {
    int a = 0;
    int b = 0;
    i64 d2 = 0;
    int candidates = 0;
    bool found = false;
    u64 nodes = 0;
    double seconds = 0;
    char method = '-';
    int lowCapacity = -1;
    std::vector<Point> set;
};

struct VertexSet {
    u64 w[4] = {0, 0, 0, 0};
    bool has(int v) const { return (w[v >> 6] >> (v & 63)) & 1ULL; }
    void add(int v) { w[v >> 6] |= 1ULL << (v & 63); }
};

class HittingSetSolver {
public:
    HittingSetSolver(const DiameterTask& task, int target, const std::vector<Point>& cand)
        : task_(task), target_(target), cand_(cand), n_(static_cast<int>(cand.size())) {}

    void setNodeLimit(u64 limit) { nodeLimit_ = limit; }
    bool aborted() const { return aborted_; }

    bool solve(std::vector<Point>& out) {
        budget_ = n_ + 2 - target_;
        if (budget_ < 0) return false;
        const Point origin{0, 0};
        const Point apex{task_.a, task_.b};
        for (int i = 0; i < n_; ++i)
            for (int j = i + 1; j < n_; ++j) {
                const bool pairBad = sqDist(cand_[i], cand_[j]) > task_.d2 || !tripleAllowed(origin, cand_[i], cand_[j]) ||
                                     !tripleAllowed(apex, cand_[i], cand_[j]);
                if (pairBad) edges_.push_back({{i, j, -1}, 2});
            }
        for (int i = 0; i < n_; ++i)
            for (int j = i + 1; j < n_; ++j)
                for (int k = j + 1; k < n_; ++k)
                    if (!tripleAllowed(cand_[i], cand_[j], cand_[k])) edges_.push_back({{i, j, k}, 3});
        VertexSet removed, kept;
        if (!search(removed, kept, 0)) return false;
        out = {origin, apex};
        for (int i = 0; i < n_; ++i)
            if (!solution_.has(i)) out.push_back(cand_[i]);
        return true;
    }

    u64 nodes() const { return nodes_; }
    size_t edgeCount() const { return edges_.size(); }

private:
    struct Edge {
        int v[3];
        int size;
    };
    DiameterTask task_;
    int target_;
    std::vector<Point> cand_;
    int n_;
    int budget_ = 0;
    std::vector<Edge> edges_;
    VertexSet solution_;
    u64 nodes_ = 0;
    u64 nodeLimit_ = 0;
    bool aborted_ = false;

    bool search(VertexSet removed, VertexSet kept, int removedCount) {
        ++nodes_;
        if (nodeLimit_ && nodes_ > nodeLimit_) {
            aborted_ = true;
            return false;
        }
        if (aborted_) return false;
        bool changed = true;
        while (changed) {
            changed = false;
            for (const Edge& e : edges_) {
                bool hit = false;
                int freeCount = 0;
                int freeVertex = -1;
                for (int s = 0; s < e.size; ++s) {
                    const int v = e.v[s];
                    if (removed.has(v)) { hit = true; break; }
                    if (!kept.has(v)) { ++freeCount; freeVertex = v; }
                }
                if (hit) continue;
                if (freeCount == 0) return false;
                if (freeCount == 1) {
                    removed.add(freeVertex);
                    if (++removedCount > budget_) return false;
                    changed = true;
                }
            }
        }
        VertexSet used;
        int packing = 0;
        int branchEdge = -1;
        int branchSize = 4;
        for (int pass = 2; pass <= 3; ++pass) {
            for (size_t idx = 0; idx < edges_.size(); ++idx) {
                const Edge& e = edges_[idx];
                bool hit = false;
                int freeVerts[3];
                int freeCount = 0;
                for (int s = 0; s < e.size; ++s) {
                    const int v = e.v[s];
                    if (removed.has(v)) { hit = true; break; }
                    if (!kept.has(v)) freeVerts[freeCount++] = v;
                }
                if (hit || freeCount != pass) continue;
                if (freeCount < branchSize) { branchSize = freeCount; branchEdge = static_cast<int>(idx); }
                bool disjoint = true;
                for (int s = 0; s < freeCount; ++s)
                    if (used.has(freeVerts[s])) { disjoint = false; break; }
                if (disjoint) {
                    ++packing;
                    for (int s = 0; s < freeCount; ++s) used.add(freeVerts[s]);
                    if (removedCount + packing > budget_) return false;
                }
            }
        }
        if (branchEdge < 0) {
            solution_ = removed;
            return true;
        }
        const Edge& e = edges_[branchEdge];
        int freeVerts[3];
        int freeCount = 0;
        for (int s = 0; s < e.size; ++s)
            if (!kept.has(e.v[s])) freeVerts[freeCount++] = e.v[s];
        VertexSet keptSoFar = kept;
        for (int s = 0; s < freeCount; ++s) {
            VertexSet nextRemoved = removed;
            nextRemoved.add(freeVerts[s]);
            if (removedCount + 1 <= budget_ && search(nextRemoved, keptSoFar, removedCount + 1)) return true;
            keptSoFar.add(freeVerts[s]);
        }
        return false;
    }
};

class DiameterSolver {
public:
    DiameterSolver(const DiameterTask& task, int target, int method, int threshold, bool useLowCapacity)
        : task_(task), target_(target), method_(method), threshold_(threshold), useLowCapacity_(useLowCapacity) {}

    TaskResult run() {
        TaskResult result;
        result.a = task_.a;
        result.b = task_.b;
        result.d2 = task_.d2;
        const auto start = std::chrono::steady_clock::now();
        buildCandidates();
        result.candidates = n_;
        need_ = target_ - 2;
        if (need_ <= 0) {
            result.found = true;
            result.set = {origin_, apex_};
        } else if (n_ >= need_ && useHittingSet()) {
            result.method = 'H';
            HittingSetSolver hs(task_, target_, cand_);
            std::vector<Point> out;
            if (hs.solve(out)) {
                result.found = true;
                result.set = out;
            }
            nodes_ = hs.nodes();
        } else if (n_ >= need_) {
            result.method = 'M';
            buildConflicts();
            buildOrbits();
            if (useLowCapacity_) computeLowCapacity();
            levelP_.assign(static_cast<size_t>(need_ + 2) * words_, 0);
            levelDyn_.resize(need_ + 2);
            u64* rootP = levelP_.data();
            for (int i = 0; i < n_; ++i) rootP[i >> 6] |= 1ULL << (i & 63);
            u64* rootDyn = dynLevel(0);
            std::memset(rootDyn, 0, sizeof(u64) * static_cast<size_t>(n_) * words_);
            chosen_.clear();
            if (expand(0, rootP, rootDyn)) {
                result.found = true;
                result.set = {origin_, apex_};
                for (int v : chosen_) result.set.push_back(cand_[v]);
            }
        }
        result.nodes = nodes_;
        result.lowCapacity = lowCapacityLog_;
        result.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        return result;
    }

private:
    DiameterTask task_;
    int target_;
    int method_;
    int threshold_;
    bool useLowCapacity_;
    int need_ = 0;

    bool useHittingSet() const {
        if (n_ > 256) return false;
        if (method_ == 1) return false;
        if (method_ == 2) return true;
        return n_ - need_ <= threshold_;
    }

    Point origin_{0, 0};
    Point apex_{0, 0};
    std::vector<Point> cand_;
    int n_ = 0;
    int words_ = 0;
    std::vector<u64> conf_;
    std::vector<u64> levelP_;
    std::vector<std::unique_ptr<u64[]>> levelDyn_;
    std::vector<int> chosen_;
    std::vector<std::vector<int>> orbit_;
    std::vector<u64> scratchRemaining_;
    std::vector<u64> scratchLayer_;
    std::vector<u64> lowMask_;
    std::vector<char> isLow_;
    int alphaLow_ = -1;
    int lowChosen_ = 0;
    int lowCapacityLog_ = -1;

public:
    int lowCapacity() const { return lowCapacityLog_; }

private:

    void computeLowCapacity() {
        lowMask_.assign(words_, 0);
        isLow_.assign(n_, 0);
        std::vector<Point> lowPoints;
        for (int i = 0; i < n_; ++i) {
            const i64 twiceArea = std::llabs(static_cast<i64>(task_.a) * cand_[i].y - static_cast<i64>(task_.b) * cand_[i].x);
            if (twiceArea < 2 * static_cast<i64>(gN)) {
                isLow_[i] = 1;
                lowMask_[i >> 6] |= 1ULL << (i & 63);
                lowPoints.push_back(cand_[i]);
            }
        }
        alphaLow_ = -1;
        const int lowCount = static_cast<int>(lowPoints.size());
        if (lowCount == 0) {
            alphaLow_ = 0;
            return;
        }
        if (lowCount > 256 || lowCount == n_) return;
        int target = 3;
        while (target <= lowCount + 2) {
            HittingSetSolver hs(task_, target, lowPoints);
            hs.setNodeLimit(200000);
            std::vector<Point> out;
            const bool found = hs.solve(out);
            if (hs.aborted()) return;
            if (!found) break;
            target = static_cast<int>(out.size()) + 1;
        }
        alphaLow_ = target - 3;
        lowCapacityLog_ = alphaLow_;
    }
    u64 nodes_ = 0;

    void buildOrbits() {
        orbit_.assign(n_, {});
        std::vector<std::pair<long long, int>> keyed;
        auto key = [](const Point& p) { return (static_cast<long long>(p.x) << 32) ^ static_cast<unsigned int>(p.y); };
        for (int i = 0; i < n_; ++i) keyed.push_back({key(cand_[i]), i});
        std::sort(keyed.begin(), keyed.end());
        auto lookup = [&](const Point& p) {
            auto it = std::lower_bound(keyed.begin(), keyed.end(), std::make_pair(key(p), -1));
            if (it == keyed.end() || it->first != key(p)) {
                std::fprintf(stderr, "orbit image missing\n");
                std::abort();
            }
            return it->second;
        };
        const int a = task_.a, b = task_.b;
        for (int i = 0; i < n_; ++i) {
            const Point p = cand_[i];
            std::vector<Point> images = {{a - p.x, b - p.y}};
            if (b == 0) {
                images.push_back({p.x, -p.y});
                images.push_back({a - p.x, p.y});
            } else if (a == b) {
                images.push_back({p.y, p.x});
                images.push_back({a - p.y, b - p.x});
            }
            for (const auto& q : images) {
                const int j = lookup(q);
                if (j != i) orbit_[i].push_back(j);
            }
        }
    }

    u64* dynLevel(int depth) {
        if (!levelDyn_[depth]) levelDyn_[depth].reset(new u64[static_cast<size_t>(n_) * words_]);
        return levelDyn_[depth].get();
    }

    void buildCandidates() {
        apex_ = {task_.a, task_.b};
        const i64 d2 = task_.d2;
        int radius = 0;
        while (static_cast<i64>(radius) * radius <= d2) ++radius;
        std::vector<std::pair<int, Point>> scored;
        for (int x = -radius; x <= radius; ++x) {
            for (int y = -radius; y <= radius; ++y) {
                const Point p{x, y};
                if (sqDist(p, origin_) > d2 || sqDist(p, apex_) > d2) continue;
                if ((x == 0 && y == 0) || (x == apex_.x && y == apex_.y)) continue;
                if (!tripleAllowed(origin_, apex_, p)) continue;
                scored.push_back({0, p});
            }
        }
        cand_.clear();
        for (auto& s : scored) cand_.push_back(s.second);
        n_ = static_cast<int>(cand_.size());
        words_ = (n_ + 63) / 64;
        if (n_ == 0) return;
        std::vector<int> conflictDegree(n_, 0);
        for (int i = 0; i < n_; ++i)
            for (int j = 0; j < n_; ++j)
                if (i != j && pairConflict(cand_[i], cand_[j])) ++conflictDegree[i];
        std::vector<int> idx(n_);
        for (int i = 0; i < n_; ++i) idx[i] = i;
        std::stable_sort(idx.begin(), idx.end(), [&](int l, int r) { return conflictDegree[l] > conflictDegree[r]; });
        std::vector<Point> sorted;
        for (int i : idx) sorted.push_back(cand_[i]);
        cand_ = sorted;
    }

    bool pairConflict(const Point& p, const Point& q) const {
        if (sqDist(p, q) > task_.d2) return true;
        if (!tripleAllowed(origin_, p, q)) return true;
        if (!tripleAllowed(apex_, p, q)) return true;
        return false;
    }

    void buildConflicts() {
        conf_.assign(static_cast<size_t>(n_) * words_, 0);
        for (int i = 0; i < n_; ++i)
            for (int j = i + 1; j < n_; ++j)
                if (pairConflict(cand_[i], cand_[j])) {
                    conf_[static_cast<size_t>(i) * words_ + (j >> 6)] |= 1ULL << (j & 63);
                    conf_[static_cast<size_t>(j) * words_ + (i >> 6)] |= 1ULL << (i & 63);
                }
    }

    void peelLowDegree(u64* P, const u64* dyn, int required) {
        if (required <= 0) return;
        bool changed = true;
        while (changed) {
            changed = false;
            for (int x = 0; x < words_; ++x) {
                u64 word = P[x];
                while (word) {
                    const int u = x * 64 + __builtin_ctzll(word);
                    word &= word - 1;
                    const u64* cu = &conf_[static_cast<size_t>(u) * words_];
                    const u64* du = dyn + static_cast<size_t>(u) * words_;
                    int degree = -1;
                    for (int y = 0; y < words_ && degree < required; ++y) degree += __builtin_popcountll(P[y] & ~cu[y] & ~du[y]);
                    if (degree < required) {
                        P[u >> 6] &= ~(1ULL << (u & 63));
                        changed = true;
                    }
                }
            }
        }
    }

    bool colorCountAtLeast(const u64* P, const u64* dyn, int required) {
        if (required <= 0) return true;
        scratchRemaining_.assign(P, P + words_);
        scratchLayer_.resize(words_);
        int k = 0;
        while (true) {
            bool any = false;
            for (int w = 0; w < words_; ++w)
                if (scratchRemaining_[w]) { any = true; break; }
            if (!any) return false;
            if (++k >= required) return true;
            std::copy(scratchRemaining_.begin(), scratchRemaining_.end(), scratchLayer_.begin());
            for (int w = 0; w < words_;) {
                if (!scratchLayer_[w]) { ++w; continue; }
                const int v = w * 64 + __builtin_ctzll(scratchLayer_[w]);
                scratchRemaining_[v >> 6] &= ~(1ULL << (v & 63));
                const u64* cv = &conf_[static_cast<size_t>(v) * words_];
                const u64* dv = dyn + static_cast<size_t>(v) * words_;
                for (int x = 0; x < words_; ++x) scratchLayer_[x] &= (cv[x] | dv[x]);
                scratchLayer_[v >> 6] &= ~(1ULL << (v & 63));
            }
        }
    }

    int cliquePartition(const u64* subset, const u64* dyn, std::vector<int>& order, std::vector<int>& color) {
        std::vector<u64> remaining(subset, subset + words_);
        std::vector<u64> layer(words_);
        int k = 0;
        while (true) {
            bool any = false;
            for (int w = 0; w < words_; ++w)
                if (remaining[w]) { any = true; break; }
            if (!any) break;
            ++k;
            std::copy(remaining.begin(), remaining.end(), layer.begin());
            for (int w = 0; w < words_;) {
                if (!layer[w]) { ++w; continue; }
                const int v = w * 64 + __builtin_ctzll(layer[w]);
                order.push_back(v);
                color.push_back(k);
                remaining[v >> 6] &= ~(1ULL << (v & 63));
                const u64* cv = &conf_[static_cast<size_t>(v) * words_];
                const u64* dv = dyn + static_cast<size_t>(v) * words_;
                for (int x = 0; x < words_; ++x) layer[x] &= (cv[x] | dv[x]);
                layer[v >> 6] &= ~(1ULL << (v & 63));
            }
        }
        return k;
    }

    bool expand(int depth, u64* P, u64* dyn) {
        ++nodes_;
        const int rsize = depth;
        peelLowDegree(P, dyn, need_ - rsize - 1);
        std::vector<int> order;
        std::vector<int> color;
        const int combined = cliquePartition(P, dyn, order, color);
        std::vector<int> bound(order.size());
        for (size_t i = 0; i < order.size(); ++i) bound[i] = rsize + color[i];
        if (alphaLow_ >= 0) {
            const int cap = alphaLow_ - lowChosen_;
            std::vector<u64> lowPart(words_), highPart(words_);
            for (int x = 0; x < words_; ++x) {
                lowPart[x] = P[x] & lowMask_[x];
                highPart[x] = P[x] & ~lowMask_[x];
            }
            std::vector<int> splitOrder, splitColor;
            const int lowClasses = cliquePartition(lowPart.data(), dyn, splitOrder, splitColor);
            const size_t lowSize = splitOrder.size();
            const int highClasses = cliquePartition(highPart.data(), dyn, splitOrder, splitColor);
            const int lowTerm = std::min(lowClasses, std::max(cap, 0));
            if (lowTerm + highClasses < combined) {
                order = splitOrder;
                bound.assign(order.size(), 0);
                for (size_t i = 0; i < order.size(); ++i)
                    bound[i] = i < lowSize ? rsize + std::min(splitColor[i], std::max(cap, 0)) : rsize + lowTerm + splitColor[i];
            }
        }
        u64* nextP = levelP_.data() + static_cast<size_t>(depth + 1) * words_;
        std::vector<int> members;
        for (int i = static_cast<int>(order.size()) - 1; i >= 0; --i) {
            if (bound[i] < need_) return false;
            const int v = order[i];
            if (!((P[v >> 6] >> (v & 63)) & 1ULL)) continue;
            const u64* cv = &conf_[static_cast<size_t>(v) * words_];
            const u64* dv = dyn + static_cast<size_t>(v) * words_;
            int count = 0;
            for (int x = 0; x < words_; ++x) {
                nextP[x] = P[x] & ~cv[x] & ~dv[x];
                count += __builtin_popcountll(nextP[x]);
            }
            if (nextP[v >> 6] >> (v & 63) & 1ULL) {
                nextP[v >> 6] &= ~(1ULL << (v & 63));
                --count;
            }
            if (rsize + 1 >= need_) {
                chosen_.push_back(v);
                return true;
            }
            if (rsize + 1 + count >= need_ && colorCountAtLeast(nextP, dyn, need_ - rsize - 1)) {
                members.clear();
                for (int x = 0; x < words_; ++x) {
                    u64 word = nextP[x];
                    while (word) {
                        members.push_back(x * 64 + __builtin_ctzll(word));
                        word &= word - 1;
                    }
                }
                u64* nextDyn = dynLevel(depth + 1);
                for (int u : members)
                    std::memcpy(nextDyn + static_cast<size_t>(u) * words_, dyn + static_cast<size_t>(u) * words_, sizeof(u64) * words_);
                const Point pv = cand_[v];
                for (size_t s = 0; s < members.size(); ++s) {
                    const int u = members[s];
                    const Point pu = cand_[u];
                    u64* du = nextDyn + static_cast<size_t>(u) * words_;
                    const u64* cu = &conf_[static_cast<size_t>(u) * words_];
                    const int startWord = u >> 6;
                    for (int x = startWord; x < words_; ++x) {
                        u64 word = nextP[x] & ~cu[x] & ~du[x];
                        if (x == startWord) word &= (u & 63) == 63 ? 0ULL : (~0ULL << ((u & 63) + 1));
                        while (word) {
                            const int w = x * 64 + __builtin_ctzll(word);
                            word &= word - 1;
                            if (!tripleAllowed(pv, pu, cand_[w])) {
                                du[w >> 6] |= 1ULL << (w & 63);
                                nextDyn[static_cast<size_t>(w) * words_ + (u >> 6)] |= 1ULL << (u & 63);
                            }
                        }
                    }
                }
                chosen_.push_back(v);
                const int lowStep = isLow_.empty() ? 0 : isLow_[v];
                lowChosen_ += lowStep;
                if (expand(depth + 1, nextP, nextDyn)) return true;
                lowChosen_ -= lowStep;
                chosen_.pop_back();
                nextP = levelP_.data() + static_cast<size_t>(depth + 1) * words_;
            }
            P[v >> 6] &= ~(1ULL << (v & 63));
            if (depth == 0)
                for (int image : orbit_[v]) P[image >> 6] &= ~(1ULL << (image & 63));
        }
        return false;
    }
};


static bool verifySet(const std::vector<Point>& s) {
    for (size_t i = 0; i < s.size(); ++i)
        for (size_t j = 0; j < s.size(); ++j)
            if (i != j && s[i].x == s[j].x && s[i].y == s[j].y) return false;
    for (const auto& p : s)
        for (const auto& q : s)
            for (const auto& r : s)
                if (!tripleAllowed(p, q, r)) return false;
    return true;
}

int main(int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: exact352 N target threads [stopAtFirst=1] [method=0 auto|1 mcs|2 hitting] [threshold=40] [minD2] [maxD2] [ascending=0] [lowCapacity=0]\n");
        return 2;
    }
    gN = std::atoi(argv[1]);
    const int target = std::atoi(argv[2]);
    const int threads = std::atoi(argv[3]);
    const bool stopAtFirst = argc < 5 || std::atoi(argv[4]) != 0;
    const int method = argc > 5 ? std::atoi(argv[5]) : 0;
    const int threshold = argc > 6 ? std::atoi(argv[6]) : 40;
    const i64 minD2 = argc > 7 ? std::atoll(argv[7]) : 0;
    const i64 maxD2 = argc > 8 ? std::atoll(argv[8]) : static_cast<i64>(1) << 62;
    const bool ascending = argc > 9 && std::atoi(argv[9]) != 0;
    const bool useLowCapacity = argc > 10 && std::atoi(argv[10]) != 0;
    std::vector<DiameterTask> tasks;
    for (int a = 1; a < gN; ++a)
        for (int b = 0; b <= a; ++b) {
            const i64 d2 = static_cast<i64>(a) * a + static_cast<i64>(b) * b;
            if (d2 < static_cast<i64>(gN) * gN && d2 >= minD2 && d2 <= maxD2) tasks.push_back({a, b, d2});
        }
    std::sort(tasks.begin(), tasks.end(), [ascending](const DiameterTask& l, const DiameterTask& r) {
        if (l.d2 != r.d2) return ascending ? l.d2 < r.d2 : l.d2 > r.d2;
        return l.a < r.a;
    });
    const auto start = std::chrono::steady_clock::now();
    std::atomic<size_t> next{0};
    std::atomic<bool> foundAny{target <= 1};
    std::mutex outputLock;
    std::vector<Point> foundSet;
    if (target == 1) foundSet = {{0, 0}};
    u64 totalNodes = 0;
    auto worker = [&]() {
        while (true) {
            if (stopAtFirst && foundAny.load()) return;
            const size_t index = next.fetch_add(1);
            if (index >= tasks.size()) return;
            DiameterSolver solver(tasks[index], target, method, threshold, useLowCapacity);
            TaskResult r = solver.run();
            std::lock_guard<std::mutex> guard(outputLock);
            totalNodes += r.nodes;
            std::printf("B=(%d,%d) D2=%lld cand=%d method=%c lowcap=%d nodes=%llu time=%.3f %s\n", r.a, r.b, static_cast<long long>(r.d2), r.candidates, r.method, r.lowCapacity,
                        static_cast<unsigned long long>(r.nodes), r.seconds, r.found ? "FOUND" : "none");
            if (r.found) {
                const bool valid = verifySet(r.set) && static_cast<int>(r.set.size()) >= target;
                std::printf("SET size=%zu valid=%d :", r.set.size(), valid ? 1 : 0);
                for (const auto& p : r.set) std::printf(" %d %d", p.x, p.y);
                std::printf("\n");
                if (valid && foundSet.empty()) foundSet = r.set;
                foundAny.store(true);
            }
            std::fflush(stdout);
        }
    };
    std::vector<std::thread> pool;
    for (int i = 0; i < threads; ++i) pool.emplace_back(worker);
    for (auto& th : pool) th.join();
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::printf("RESULT N=%d target=%d %s nodes=%llu wall=%.2f\n", gN, target, foundAny.load() ? "EXISTS" : "NONE",
                static_cast<unsigned long long>(totalNodes), seconds);
    return 0;
}
