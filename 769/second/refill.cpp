#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

struct Cube {
    std::array<int, 6> corner{};
    int side = 0;
};

struct Dissection {
    int dimension = 0;
    int side = 0;
    std::vector<Cube> cubes;
};

static Dissection load(const std::string& path) {
    std::ifstream in(path);
    Dissection d;
    long size = 0;
    in >> d.dimension >> d.side >> size;
    d.cubes.resize(size);
    for (auto& c : d.cubes) {
        for (int i = 0; i < d.dimension; i++) in >> c.corner[i];
        in >> c.side;
    }
    if (!in) {
        std::fprintf(stderr, "cannot read %s\n", path.c_str());
        std::exit(2);
    }
    return d;
}

class Grid {
public:
    Grid(int n, int s) : n(n), s(s) {
        stride.assign(n, 1);
        for (int i = n - 2; i >= 0; i--) stride[i] = stride[i + 1] * s;
        cells.assign(static_cast<size_t>(stride[0]) * s, 0);
    }

    bool isFree(const std::array<int, 6>& corner, int t) const {
        for (int i = 0; i < n; i++)
            if (corner[i] < 0 || corner[i] + t > s) return false;
        return walk(corner, t, [&](size_t k) { return cells[k] == 0; });
    }

    void mark(const std::array<int, 6>& corner, int t) {
        walk(corner, t, [&](size_t k) {
            cells[k] = 1;
            return true;
        });
    }

    bool taken(size_t k) const { return cells[k] != 0; }
    size_t size() const { return cells.size(); }
    int dimension() const { return n; }
    int extent() const { return s; }
    const std::vector<long>& strides() const { return stride; }

private:
    int n, s;
    std::vector<long> stride;
    std::vector<uint8_t> cells;

    template <typename Visit>
    bool walk(const std::array<int, 6>& corner, int t, Visit visit) const {
        std::array<int, 6> offset{};
        size_t base = 0;
        for (int i = 0; i < n; i++) base += static_cast<size_t>(corner[i]) * stride[i];
        while (true) {
            size_t k = base;
            for (int i = 0; i < n; i++) k += static_cast<size_t>(offset[i]) * stride[i];
            if (!visit(k)) return false;
            int i = n - 1;
            while (i >= 0 && offset[i] == t - 1) offset[i--] = 0;
            if (i < 0) return true;
            offset[i]++;
        }
    }
};

static std::vector<Cube> completeWithSmallCubes(const Grid& start, const std::vector<Cube>& fixed, std::mt19937_64& rng) {
    Grid grid = start;
    const int n = grid.dimension(), s = grid.extent();
    std::vector<Cube> out = fixed;
    std::array<int, 6> order{};
    std::iota(order.begin(), order.begin() + n, 0);
    std::shuffle(order.begin(), order.begin() + n, rng);
    std::array<int, 6> flip{};
    for (int i = 0; i < n; i++) flip[i] = static_cast<int>(rng() % 2);
    const auto& stride = grid.strides();
    std::array<int, 6> scan{};
    for (size_t step = 0; step < grid.size(); step++) {
        std::array<int, 6> cell{};
        size_t index = 0;
        for (int q = 0; q < n; q++) {
            const int axis = order[q];
            const int v = flip[axis] ? s - 1 - scan[q] : scan[q];
            cell[axis] = v;
            index += static_cast<size_t>(v) * stride[axis];
        }
        int q = n - 1;
        while (q >= 0 && scan[q] == s - 1) scan[q--] = 0;
        if (q >= 0) scan[q]++;
        if (grid.taken(index)) continue;
        std::array<int, 6> corner = cell;
        for (int i = 0; i < n; i++)
            if (flip[i]) corner[i] = cell[i] - 1;
        Cube c;
        if (grid.isFree(corner, 2)) {
            c.corner = corner;
            c.side = 2;
        } else {
            c.corner = cell;
            c.side = 1;
        }
        grid.mark(c.corner, c.side);
        out.push_back(c);
    }
    return out;
}

static void placeAligned(Grid& grid, std::vector<Cube>& fixed, int t) {
    const int n = grid.dimension(), s = grid.extent();
    const int per = s / t;
    std::array<int, 6> slot{};
    while (true) {
        std::array<int, 6> corner{};
        for (int i = 0; i < n; i++) corner[i] = slot[i] * t;
        if (grid.isFree(corner, t)) {
            grid.mark(corner, t);
            Cube c;
            c.corner = corner;
            c.side = t;
            fixed.push_back(c);
        }
        int i = n - 1;
        while (i >= 0 && slot[i] == per - 1) slot[i--] = 0;
        if (i < 0) return;
        slot[i]++;
    }
}

int main(int argc, char** argv) {
    if (argc != 9) {
        std::fprintf(stderr, "usage: refill in.txt removeSide maxRemove subsetBudget tries seed outDir tag\n");
        return 2;
    }
    const Dissection d = load(argv[1]);
    const int removeSide = std::atoi(argv[2]);
    const int maxRemove = std::atoi(argv[3]);
    const long subsetBudget = std::atol(argv[4]);
    const int tries = std::atoi(argv[5]);
    std::mt19937_64 rng(std::strtoull(argv[6], nullptr, 10));
    const std::string outDir = argv[7];
    const std::string tag = argv[8];
    const int n = d.dimension;
    const long modulus = (1L << n) - 1;

    std::vector<int> candidates;
    int largest = 0;
    for (size_t i = 0; i < d.cubes.size(); i++) {
        if (d.cubes[i].side == removeSide) candidates.push_back(static_cast<int>(i));
        largest = std::max(largest, d.cubes[i].side);
    }
    std::set<std::vector<int>> subsets;
    std::vector<std::vector<int>> all;
    long exhaustive = 0;
    for (int k = 0; k <= maxRemove; k++) {
        long c = 1;
        for (int j = 0; j < k; j++) c = c * (static_cast<long>(candidates.size()) - j) / (j + 1);
        exhaustive += std::max(0L, c);
    }
    if (exhaustive <= subsetBudget) {
        for (int k = 0; k <= maxRemove && k <= static_cast<int>(candidates.size()); k++) {
            std::vector<int> mask(candidates.size(), 0);
            std::fill(mask.end() - k, mask.end(), 1);
            do {
                std::vector<int> pick;
                for (size_t i = 0; i < mask.size(); i++)
                    if (mask[i]) pick.push_back(candidates[i]);
                all.push_back(pick);
            } while (std::next_permutation(mask.begin(), mask.end()));
        }
    } else {
        subsets.insert({});
        while (static_cast<long>(subsets.size()) < subsetBudget) {
            const int k = 1 + static_cast<int>(rng() % maxRemove);
            std::vector<int> pick;
            while (static_cast<int>(pick.size()) < std::min<int>(k, candidates.size())) {
                const int c = candidates[rng() % candidates.size()];
                if (std::find(pick.begin(), pick.end(), c) == pick.end()) pick.push_back(c);
            }
            std::sort(pick.begin(), pick.end());
            subsets.insert(pick);
        }
        all.assign(subsets.begin(), subsets.end());
    }

    std::map<long, std::vector<Cube>> best;
    for (const auto& pick : all) {
        Grid grid(n, d.side);
        std::vector<Cube> fixed;
        for (size_t i = 0; i < d.cubes.size(); i++) {
            if (d.cubes[i].side < 3 || std::binary_search(pick.begin(), pick.end(), static_cast<int>(i))) continue;
            grid.mark(d.cubes[i].corner, d.cubes[i].side);
            fixed.push_back(d.cubes[i]);
        }
        for (int t = largest; t > std::max(2, removeSide); t--) placeAligned(grid, fixed, t);
        for (int attempt = 0; attempt < tries; attempt++) {
            std::vector<Cube> cubes = completeWithSmallCubes(grid, fixed, rng);
            const long size = static_cast<long>(cubes.size());
            const long residue = size % modulus;
            auto found = best.find(residue);
            if (found == best.end() || static_cast<long>(found->second.size()) > size) best[residue] = cubes;
        }
    }

    std::FILE* summary = std::fopen((outDir + "/" + tag + ".summary").c_str(), "w");
    for (const auto& [residue, cubes] : best) {
        const std::string name = outDir + "/" + tag + "_r" + std::to_string(residue) + ".txt";
        std::FILE* f = std::fopen(name.c_str(), "w");
        std::fprintf(f, "%d %d %zu\n", n, d.side, cubes.size());
        for (const auto& c : cubes) {
            for (int i = 0; i < n; i++) std::fprintf(f, "%d ", c.corner[i]);
            std::fprintf(f, "%d\n", c.side);
        }
        std::fclose(f);
        std::fprintf(summary, "%ld %zu %d %s\n", residue, cubes.size(), d.side, name.c_str());
    }
    std::fclose(summary);
    return 0;
}
