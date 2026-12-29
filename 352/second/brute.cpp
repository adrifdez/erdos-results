#include <cstdio>
#include <cstdlib>
#include <vector>
#include <utility>

using Point = std::pair<long long, long long>;

static long long N;
static std::vector<Point> window;
static std::vector<Point> chosen;
static std::vector<Point> bestSet;
static long long nodes = 0;

static bool tripleSatisfiesDefinition(const Point& p, const Point& q, const Point& r) {
    long long twiceArea = (q.first - p.first) * (r.second - p.second) - (r.first - p.first) * (q.second - p.second);
    if (twiceArea < 0) twiceArea = -twiceArea;
    auto squaredDistance = [](const Point& u, const Point& v) {
        long long dx = u.first - v.first, dy = u.second - v.second;
        return dx * dx + dy * dy;
    };
    long long diameterSquared = squaredDistance(p, q);
    if (squaredDistance(p, r) > diameterSquared) diameterSquared = squaredDistance(p, r);
    if (squaredDistance(q, r) > diameterSquared) diameterSquared = squaredDistance(q, r);
    long long gap = twiceArea - 2 * N;
    return gap * gap > 4 * diameterSquared;
}

static bool canAdd(const Point& r) {
    std::vector<Point> extended = chosen;
    extended.push_back(r);
    for (const Point& p : extended)
        for (const Point& q : extended) {
            if (!tripleSatisfiesDefinition(r, p, q)) return false;
            if (!tripleSatisfiesDefinition(p, r, q)) return false;
            if (!tripleSatisfiesDefinition(p, q, r)) return false;
        }
    return true;
}

static void search(const std::vector<size_t>& candidates) {
    ++nodes;
    if (chosen.size() > bestSet.size()) bestSet = chosen;
    if (chosen.size() + candidates.size() <= bestSet.size()) return;
    for (size_t t = 0; t < candidates.size(); ++t) {
        if (chosen.size() + (candidates.size() - t) <= bestSet.size()) return;
        const Point& r = window[candidates[t]];
        chosen.push_back(r);
        std::vector<size_t> next;
        for (size_t u = t + 1; u < candidates.size(); ++u)
            if (canAdd(window[candidates[u]])) next.push_back(candidates[u]);
        search(next);
        chosen.pop_back();
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: brute N\n");
        return 1;
    }
    N = std::atoll(argv[1]);
    for (long long y = 0; y < N; ++y)
        for (long long x = 0; x < N; ++x) window.push_back({x, y});
    std::vector<size_t> all;
    for (size_t i = 0; i < window.size(); ++i) {
        chosen.clear();
        if (canAdd(window[i])) all.push_back(i);
    }
    chosen.clear();
    search(all);
    std::printf("%lld %zu", N, bestSet.size());
    for (const Point& p : bestSet) std::printf(" %lld,%lld", p.first, p.second);
    std::printf("\n");
    std::fprintf(stderr, "nodes %lld\n", nodes);
    return 0;
}
