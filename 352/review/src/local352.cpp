#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using i64 = std::int64_t;

struct Point {
    int x;
    int y;
};

static i64 gN;

static bool tripleAllowed(const Point& p, const Point& q, const Point& r) {
    const i64 ux = q.x - p.x, uy = q.y - p.y, vx = r.x - p.x, vy = r.y - p.y;
    const i64 wx = r.x - q.x, wy = r.y - q.y;
    const i64 area2 = std::llabs(ux * vy - uy * vx);
    const i64 dm = std::max(ux * ux + uy * uy, std::max(vx * vx + vy * vy, wx * wx + wy * wy));
    const i64 e = area2 - 2 * gN;
    return e * e > 4 * dm;
}

static bool fullyValid(const std::vector<Point>& s) {
    for (size_t i = 0; i < s.size(); ++i)
        for (size_t j = i + 1; j < s.size(); ++j)
            if (s[i].x == s[j].x && s[i].y == s[j].y) return false;
    for (const auto& p : s)
        for (const auto& q : s)
            for (const auto& r : s)
                if (!tripleAllowed(p, q, r)) return false;
    return true;
}

class LocalSearch {
public:
    LocalSearch(std::vector<Point> domain, unsigned seed) : domain_(std::move(domain)), rng_(seed), inSet_(domain_.size(), 0) {}

    int swapPartner(int p) {
        const Point& pp = domain_[p];
        std::vector<int> members = currentMembers();
        std::vector<int> common;
        bool anyViolation = false;
        auto absorb = [&](int a, int b) {
            if (!anyViolation) {
                anyViolation = true;
                common = {a};
                if (b != a) common.push_back(b);
                return true;
            }
            std::vector<int> kept;
            for (int c : common)
                if (c == a || c == b) kept.push_back(c);
            common = kept;
            return !common.empty();
        };
        for (size_t i = 0; i < members.size(); ++i) {
            const int s = members[i];
            if (!tripleAllowed(pp, pp, domain_[s]) && !absorb(s, s)) return -1;
            for (size_t j = i; j < members.size(); ++j) {
                const int t = members[j];
                if (!tripleAllowed(pp, domain_[s], domain_[t]) && !absorb(s, t)) return -1;
            }
        }
        if (!anyViolation) return -2;
        return common.front();
    }

    bool canAdd(int p) {
        const Point& pp = domain_[p];
        std::vector<int> members = currentMembers();
        for (size_t i = 0; i < members.size(); ++i) {
            const Point& s = domain_[members[i]];
            if (!tripleAllowed(pp, pp, s)) return false;
            for (size_t j = i; j < members.size(); ++j)
                if (!tripleAllowed(pp, s, domain_[members[j]])) return false;
        }
        return true;
    }

    void setFrom(const std::vector<Point>& pts) {
        std::fill(inSet_.begin(), inSet_.end(), 0);
        for (const auto& p : pts)
            for (size_t i = 0; i < domain_.size(); ++i)
                if (domain_[i].x == p.x && domain_[i].y == p.y) inSet_[i] = 1;
    }

    std::vector<Point> current() const {
        std::vector<Point> out;
        for (size_t i = 0; i < domain_.size(); ++i)
            if (inSet_[i]) out.push_back(domain_[i]);
        return out;
    }

    std::vector<int> currentMembers() const {
        std::vector<int> out;
        for (size_t i = 0; i < domain_.size(); ++i)
            if (inSet_[i]) out.push_back(static_cast<int>(i));
        return out;
    }

    void greedyFill() {
        std::vector<int> order(domain_.size());
        for (size_t i = 0; i < order.size(); ++i) order[i] = static_cast<int>(i);
        std::shuffle(order.begin(), order.end(), rng_);
        for (int p : order)
            if (!inSet_[p] && canAdd(p)) inSet_[p] = 1;
    }

    void plateauMoves(int count) {
        std::vector<int> order(domain_.size());
        for (size_t i = 0; i < order.size(); ++i) order[i] = static_cast<int>(i);
        for (int round = 0; round < count; ++round) {
            std::shuffle(order.begin(), order.end(), rng_);
            bool moved = false;
            for (int p : order) {
                if (inSet_[p]) continue;
                const int partner = swapPartner(p);
                if (partner == -2) { inSet_[p] = 1; moved = true; break; }
                if (partner >= 0) {
                    inSet_[partner] = 0;
                    inSet_[p] = 1;
                    moved = true;
                    break;
                }
            }
            if (!moved) return;
            greedyFill();
        }
    }

    void perturb(int removals) {
        std::vector<int> members = currentMembers();
        if (members.empty()) return;
        const Point center = domain_[members[std::uniform_int_distribution<size_t>(0, members.size() - 1)(rng_)]];
        std::sort(members.begin(), members.end(), [&](int l, int r) {
            const i64 dl = (domain_[l].x - center.x) * (i64)(domain_[l].x - center.x) + (domain_[l].y - center.y) * (i64)(domain_[l].y - center.y);
            const i64 dr = (domain_[r].x - center.x) * (i64)(domain_[r].x - center.x) + (domain_[r].y - center.y) * (i64)(domain_[r].y - center.y);
            return dl < dr;
        });
        for (int i = 0; i < removals && i < static_cast<int>(members.size()); ++i) inSet_[members[i]] = 0;
    }

    std::mt19937& rng() { return rng_; }

private:
    std::vector<Point> domain_;
    std::mt19937 rng_;
    std::vector<char> inSet_;
};

int main(int argc, char** argv) {
    if (argc < 6) {
        std::fprintf(stderr, "usage: local352 witnesses.txt N iterations seed seconds\n");
        return 2;
    }
    gN = std::atoll(argv[2]);
    const int iterations = std::atoi(argv[3]);
    const unsigned seed = static_cast<unsigned>(std::atoi(argv[4]));
    const double secondsLimit = std::atof(argv[5]);
    const auto start = std::chrono::steady_clock::now();
    std::ifstream in(argv[1]);
    std::string line;
    std::vector<Point> witness;
    int claimed = 0;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        int n, f;
        ss >> n >> f;
        if (n != gN) continue;
        claimed = f;
        for (int i = 0; i < f; ++i) {
            Point p;
            ss >> p.x >> p.y;
            witness.push_back(p);
        }
    }
    int minX = 1 << 30, maxX = -(1 << 30), minY = 1 << 30, maxY = -(1 << 30);
    for (const auto& p : witness) {
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
    }
    const int margin = 3;
    std::vector<Point> domain;
    for (int x = minX - margin; x <= maxX + margin; ++x)
        for (int y = minY - margin; y <= maxY + margin; ++y) domain.push_back({x, y});
    LocalSearch ls(domain, seed);
    std::uniform_int_distribution<int> removalDist(2, 10);
    std::uniform_int_distribution<int> restartDist(0, 9);
    std::vector<Point> best = witness;
    std::vector<Point> incumbent = witness;
    const double cx = (minX + maxX) / 2.0, cy = (minY + maxY) / 2.0;
    int done = 0;
    for (int it = 0; it < iterations; ++it) {
        if (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() > secondsLimit) break;
        ++done;
        if (restartDist(ls.rng()) == 0) {
            std::uniform_real_distribution<double> jitter(-0.5, 0.5);
            std::uniform_real_distribution<double> stretch(0.8, 1.25);
            const double ox = cx + jitter(ls.rng()), oy = cy + jitter(ls.rng());
            const double sx = stretch(ls.rng());
            const double radius = std::sqrt(claimed / M_PI) * 0.85;
            std::vector<Point> seedSet;
            for (const auto& p : domain) {
                const double dx = (p.x - ox) * sx, dy = (p.y - oy) / sx;
                if (dx * dx + dy * dy <= radius * radius) seedSet.push_back(p);
            }
            std::vector<Point> repaired;
            for (const auto& p : seedSet) {
                repaired.push_back(p);
                if (!fullyValid(repaired)) repaired.pop_back();
            }
            ls.setFrom(repaired);
        } else {
            ls.setFrom(incumbent);
            ls.perturb(removalDist(ls.rng()));
        }
        ls.greedyFill();
        ls.plateauMoves(30);
        std::vector<Point> now = ls.current();
        if (now.size() >= incumbent.size()) incumbent = now;
        if (now.size() > best.size()) {
            best = now;
            const bool valid = fullyValid(best);
            std::printf("IMPROVED N=%lld size=%zu valid=%d :", static_cast<long long>(gN), best.size(), valid ? 1 : 0);
            for (const auto& p : best) std::printf(" %d %d", p.x, p.y);
            std::printf("\n");
            std::fflush(stdout);
        }
    }
    std::printf("FINAL N=%lld claimed=%d best=%zu valid=%d iterations=%d\n", static_cast<long long>(gN), claimed, best.size(), fullyValid(best) ? 1 : 0, done);
    return 0;
}
