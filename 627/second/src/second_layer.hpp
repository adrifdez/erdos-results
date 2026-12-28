#pragma once

#include "first_layer.hpp"

constexpr int maximumMiddleOrder = maximumBaseOrder + addedCount;
constexpr int obstacleCapacity = 1024;

template <int wordTotal>
struct NeighbourhoodSet {
    std::array<std::uint64_t, wordTotal> words{};

    NeighbourhoodSet& operator&=(const NeighbourhoodSet& other) {
        for (int i = 0; i < wordTotal; ++i) words[i] &= other.words[i];
        return *this;
    }
    NeighbourhoodSet& operator|=(const NeighbourhoodSet& other) {
        for (int i = 0; i < wordTotal; ++i) words[i] |= other.words[i];
        return *this;
    }
    friend NeighbourhoodSet operator&(NeighbourhoodSet left, const NeighbourhoodSet& right) { return left &= right; }
    friend NeighbourhoodSet operator|(NeighbourhoodSet left, const NeighbourhoodSet& right) { return left |= right; }

    bool empty() const {
        std::uint64_t all = 0;
        for (const std::uint64_t word : words) all |= word;
        return all == 0;
    }
    int count() const {
        int total = 0;
        for (const std::uint64_t word : words) total += std::popcount(word);
        return total;
    }
    bool contains(int index) const { return (words[index >> 6] >> (index & 63)) & 1; }
    void insert(int index) { words[index >> 6] |= std::uint64_t{1} << (index & 63); }
    void erase(int index) { words[index >> 6] &= ~(std::uint64_t{1} << (index & 63)); }
    int first() const {
        for (int i = 0; i < wordTotal; ++i) {
            if (words[i]) return i * 64 + std::countr_zero(words[i]);
        }
        return -1;
    }
};

struct SecondLayerCounts {
    std::uint64_t examined = 0;
    std::uint64_t withoutNeighbourhoods = 0;
    std::uint64_t blockedAtOnce = 0;
    std::uint64_t searched = 0;
    std::uint64_t completions = 0;
    std::uint64_t emitted = 0;
};

struct SecondLayerLimits {
    int fourPartitions = 16;
    int fivePartitions = 16;
};

template <typename Emitter>
class SecondLayer {
public:
    SecondLayer(const BaseContext& context, const SecondLayerLimits& limits, Emitter& emitter)
        : context_(context), limits_(limits), emitter_(emitter), order_(context.order), middleOrder_(context.order + addedCount) {}

    void operator()(const AddedSets& added) {
        ++counts.examined;
        added_ = &added;
        collectNeighbourhoods();
        if (neighbourhoodCount_ == 0) {
            ++counts.withoutNeighbourhoods;
            return;
        }
        assembleMiddle();
        if (neighbourhoodCount_ <= 64) return complete<1>();
        if (neighbourhoodCount_ <= 128) return complete<2>();
        if (neighbourhoodCount_ <= 256) return complete<4>();
        if (neighbourhoodCount_ <= 1024) return complete<16>();
        throw std::runtime_error("too many maximal triangle-free sets");
    }

    SecondLayerCounts counts;

private:
    void collectNeighbourhoods() {
        neighbourhoodCount_ = 0;
        std::array<SubsetBits, 16> triangleFree;
        triangleFree[0] = context_.admissibleSubsets;
        for (int chosen = 1; chosen < 16; ++chosen) {
            triangleFree[chosen] = triangleFree[chosen & (chosen - 1)] & context_.independentTraces[added_->indices[std::countr_zero(static_cast<unsigned>(chosen))]];
        }
        for (int chosen = 1; chosen < 16; ++chosen) {
            SubsetBits family = triangleFree[chosen];
            Mask joined = 0;
            const int missing = 15 ^ chosen;
            for (int rest = missing; rest; rest &= rest - 1) {
                const int i = std::countr_zero(static_cast<unsigned>(rest));
                family &= context_.leavingNoTriple[added_->indices[i]];
                for (int others = rest & (rest - 1); others; others &= others - 1) {
                    family &= context_.subsetsLeavingNoPair[added_->sets[i] | added_->sets[std::countr_zero(static_cast<unsigned>(others))]];
                }
                joined |= added_->sets[i];
            }
            if (std::popcount(static_cast<unsigned>(missing)) == 3) {
                for (Mask rest = context_.all & ~joined; rest; rest &= rest - 1) family &= context_.subsetsHolding[std::countr_zero(rest)];
            }
            for (int rest = missing; rest; rest &= rest - 1) family.subtract(triangleFree[chosen | (rest & -rest)]);
            if (family.empty()) continue;
            for (int v = 0; v < order_; ++v) family.subtract(setsWhoseExtensionBelongs(triangleFree[chosen], v));
            family.forEach([&](int subset) {
                if (neighbourhoodCount_ == 1024) throw std::runtime_error("too many maximal triangle-free sets");
                neighbourhoods_[neighbourhoodCount_++] = static_cast<Mask>(subset) | static_cast<Mask>(chosen) << order_;
            });
        }
    }

    void assembleMiddle() {
        middle_ = context_.base;
        for (const Mask set : added_->sets) middle_.addVertex(set);
    }

    template <int wordTotal>
    struct Workspace {
        using Set = NeighbourhoodSet<wordTotal>;
        std::array<Set, maximumMiddleOrder> holding;
        std::array<Set, obstacleCapacity> obstacles;
        std::array<std::array<Set, obstacleCapacity>, addedCount> pending;
        std::array<int, addedCount> chosen;
        int obstacleCount;
    };

    template <int wordTotal>
    Workspace<wordTotal>& workspace() {
        if constexpr (wordTotal == 1) return smallWorkspace_;
        else if constexpr (wordTotal == 2) return mediumWorkspace_;
        else if constexpr (wordTotal == 4) return largeWorkspace_;
        else return hugeWorkspace_;
    }

    template <int wordTotal>
    static NeighbourhoodSet<wordTotal> meeting(const Workspace<wordTotal>& work, Mask set) {
        NeighbourhoodSet<wordTotal> result;
        for (; set; set &= set - 1) result |= work.holding[std::countr_zero(set)];
        return result;
    }

    template <int wordTotal>
    bool addObstacle(Workspace<wordTotal>& work, const NeighbourhoodSet<wordTotal>& defeating) {
        if (work.obstacleCount < obstacleCapacity) work.obstacles[work.obstacleCount++] = defeating;
        return !defeating.empty();
    }

    template <int wordTotal>
    bool addPairObstacles(Workspace<wordTotal>& work) {
        const auto& sets = added_->sets;
        const auto demand = [&](int first, int second, Mask common) {
            return addObstacle(work, work.holding[first] & work.holding[second] & meeting(work, common));
        };
        for (const UnsettledPair& pair : context_.unsettledPairs) {
            const Mask both = Mask{1} << pair.first | Mask{1} << pair.second;
            Mask common = pair.common;
            bool settled = false;
            for (int i = 0; i < addedCount; ++i) {
                if ((sets[i] & both) != both) continue;
                settled |= (sets[i] & pair.common) != 0;
                common |= Mask{1} << (order_ + i);
            }
            if (!settled && !demand(pair.first, pair.second, common)) return false;
        }
        for (int i = 0; i < addedCount; ++i) {
            for (Mask rest = context_.all & ~sets[i]; rest; rest &= rest - 1) {
                const int v = std::countr_zero(rest);
                const Mask common = sets[i] & context_.base.adjacency[v];
                if (context_.isIndependent(common) && !demand(order_ + i, v, common)) return false;
            }
            for (int j = 0; j < i; ++j) {
                const Mask common = sets[i] & sets[j];
                if (context_.isIndependent(common) && !demand(order_ + i, order_ + j, common)) return false;
            }
        }
        return true;
    }

    template <int wordTotal>
    bool addFourPartitionObstacles(Workspace<wordTotal>& work) {
        const int total = std::min<int>(limits_.fourPartitions, context_.fourPartitions.size());
        for (int p = 0; p < total; ++p) {
            std::array<Mask, 5> classes;
            for (int c = 0; c < 5; ++c) classes[c] = context_.fourPartitions[p].classes[c];
            for (int i = 0; i < addedCount; ++i) classes[firstAvoidedClass(classes, added_->sets[i], 4)] |= Mask{1} << (order_ + i);
            if (!addObstacle(work, defeatingAll(work, classes))) return false;
        }
        return true;
    }

    template <int wordTotal>
    bool addFivePartitionObstacles(Workspace<wordTotal>& work) {
        SubsetBits fitting = context_.fittingFivePartitions[added_->indices[0]];
        for (int i = 1; i < addedCount; ++i) fitting &= context_.fittingFivePartitions[added_->indices[i]];
        int used = 0;
        for (int word = 0; word < 16; ++word) {
            for (std::uint64_t rest = fitting.words[word]; rest; rest &= rest - 1) {
                if (used++ == limits_.fivePartitions) return true;
                std::array<Mask, 5> classes;
                for (int c = 0; c < 5; ++c) classes[c] = context_.fivePartitions[word * 64 + std::countr_zero(rest)].classes[c];
                for (int i = 0; i < addedCount; ++i) classes[firstAvoidedClass(classes, added_->sets[i], 4)] |= Mask{1} << (order_ + i);
                if (!addObstacle(work, defeatingAll(work, classes))) return false;
            }
        }
        return true;
    }

    static int firstAvoidedClass(const std::array<Mask, 5>& classes, Mask set, int fallback) {
        for (int c = 0; c < fallback; ++c) {
            if (!(classes[c] & set)) return c;
        }
        return fallback;
    }

    template <int wordTotal>
    static NeighbourhoodSet<wordTotal> defeatingAll(const Workspace<wordTotal>& work, const std::array<Mask, 5>& classes) {
        NeighbourhoodSet<wordTotal> result = meeting(work, classes[0]);
        for (int c = 1; c < 5; ++c) result &= meeting(work, classes[c]);
        return result;
    }

    template <int wordTotal>
    void complete() {
        Workspace<wordTotal>& work = workspace<wordTotal>();
        work.obstacleCount = 0;
        for (int v = 0; v < middleOrder_; ++v) work.holding[v] = {};
        NeighbourhoodSet<wordTotal> everything;
        for (int p = 0; p < neighbourhoodCount_; ++p) {
            everything.insert(p);
            for (Mask rest = neighbourhoods_[p]; rest; rest &= rest - 1) work.holding[std::countr_zero(rest)].insert(p);
        }
        if (!addPairObstacles(work) || !addFourPartitionObstacles(work) || !addFivePartitionObstacles(work)) {
            ++counts.blockedAtOnce;
            return;
        }
        ++counts.searched;
        std::copy_n(work.obstacles.begin(), work.obstacleCount, work.pending[0].begin());
        choose(work, 0, everything, work.obstacleCount);
    }

    template <int wordTotal>
    NeighbourhoodSet<wordTotal> compatibleWith(const Workspace<wordTotal>& work, int depth, int candidate) const {
        const Mask set = neighbourhoods_[candidate];
        NeighbourhoodSet<wordTotal> result;
        for (Mask rest = set; rest; rest &= rest - 1) {
            const int v = std::countr_zero(rest);
            result |= work.holding[v] & meeting(work, set & middle_.adjacency[v] & ~((Mask{2} << v) - 1));
        }
        const Mask outside = middle_.vertices() & ~set;
        for (Mask first = outside; first; first &= first - 1) {
            const int u = std::countr_zero(first);
            for (Mask second = first & (first - 1) & ~middle_.adjacency[u]; second; second &= second - 1) {
                const int v = std::countr_zero(second);
                const auto either = work.holding[u] | work.holding[v];
                for (int earlier = 0; earlier < depth; ++earlier) {
                    const Mask other = neighbourhoods_[work.chosen[earlier]];
                    if (!((other >> u) & 1) && !((other >> v) & 1)) result &= either;
                }
                for (Mask third = second & (second - 1) & ~middle_.adjacency[u] & ~middle_.adjacency[v]; third; third &= third - 1) {
                    result &= either | work.holding[std::countr_zero(third)];
                }
            }
        }
        return result;
    }

    template <int wordTotal>
    void choose(Workspace<wordTotal>& work, int depth, NeighbourhoodSet<wordTotal> allowed, int pendingCount) {
        auto& pending = work.pending[depth];
        if (depth == addedCount - 1) {
            chooseLast(work, allowed, pendingCount);
            return;
        }
        int seen = work.obstacleCount;
        NeighbourhoodSet<wordTotal> branches = allowed;
        int fewest = 1 << 20;
        for (int k = 0; k < pendingCount; ++k) {
            const NeighbourhoodSet<wordTotal> defeating = pending[k] & allowed;
            const int size = defeating.count();
            if (size < fewest) {
                fewest = size;
                branches = defeating;
                if (size == 0) return;
            }
        }
        while (!branches.empty()) {
            const int candidate = branches.first();
            branches.erase(candidate);
            for (; seen < work.obstacleCount; ++seen) {
                bool defeated = false;
                for (int earlier = 0; earlier < depth; ++earlier) defeated |= work.obstacles[seen].contains(work.chosen[earlier]);
                if (!defeated && pendingCount < obstacleCapacity) pending[pendingCount++] = work.obstacles[seen];
            }
            work.chosen[depth] = candidate;
            const NeighbourhoodSet<wordTotal> nextAllowed = allowed & compatibleWith(work, depth, candidate);
            auto& next = work.pending[depth + 1];
            int nextCount = 0;
            for (int k = 0; k < pendingCount; ++k) {
                if (!pending[k].contains(candidate)) next[nextCount++] = pending[k];
            }
            if (!nextAllowed.empty()) choose(work, depth + 1, nextAllowed, nextCount);
            allowed.erase(candidate);
        }
    }

    template <int wordTotal>
    void chooseLast(Workspace<wordTotal>& work, NeighbourhoodSet<wordTotal> allowed, int pendingCount) {
        for (int k = 0; k < pendingCount; ++k) allowed &= work.pending[addedCount - 1][k];
        if (allowed.empty()) return;
        Graph partial = middle_;
        Mask joined = 0;
        for (int depth = 0; depth < addedCount - 1; ++depth) {
            joined |= neighbourhoods_[work.chosen[depth]];
            partial.addVertex(neighbourhoods_[work.chosen[depth]]);
        }
        for (Mask rest = middle_.vertices() & ~joined; rest; rest &= rest - 1) allowed &= work.holding[std::countr_zero(rest)];
        while (!allowed.empty()) {
            const int candidate = allowed.first();
            allowed.erase(candidate);
            ++counts.completions;
            Graph finished = partial;
            finished.addVertex(neighbourhoods_[candidate]);
            Colouring colouring;
            if (findColouring(finished, 5, colouring)) {
                std::array<Mask, 5> classes;
                for (int c = 0; c < 5; ++c) classes[c] = colouring.classes[c] & middle_.vertices();
                const NeighbourhoodSet<wordTotal> defeating = defeatingAll(work, classes);
                addObstacle(work, defeating);
                allowed &= defeating;
                continue;
            }
            if (!isK4Free(finished)) throw std::logic_error("completion contains K4");
            if (independenceNumber(finished, finished.vertices()) > independenceBound) continue;
            if (!nonEdgesHaveAdjacentCommonNeighbours(finished)) continue;
            ++counts.emitted;
            emitter_(finished);
        }
    }

    const BaseContext& context_;
    SecondLayerLimits limits_;
    Emitter& emitter_;
    int order_;
    int middleOrder_;
    const AddedSets* added_ = nullptr;
    Graph middle_;
    int neighbourhoodCount_ = 0;
    std::array<Mask, 1024> neighbourhoods_;
    Workspace<1> smallWorkspace_;
    Workspace<2> mediumWorkspace_;
    Workspace<4> largeWorkspace_;
    Workspace<16> hugeWorkspace_;
};
