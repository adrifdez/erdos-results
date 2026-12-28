#pragma once

#include "base_context.hpp"

struct AddedSets {
    std::array<int, addedCount> indices{};
    std::array<Mask, addedCount> sets{};
};

struct FirstLayerCounts {
    std::uint64_t generated = 0;
    std::uint64_t accepted = 0;
};

template <typename Consumer>
class FirstLayer {
public:
    FirstLayer(const BaseContext& context, bool preferredOnly, Consumer& consumer)
        : context_(context), preferredOnly_(preferredOnly), consumer_(consumer) {}

    FirstLayerCounts run() {
        std::vector<int> uncovered(context_.requirements.size());
        for (std::size_t r = 0; r < uncovered.size(); ++r) uncovered[r] = static_cast<int>(r);
        choose(0, SubsetBits::firstBits(static_cast<int>(context_.candidates.size())), uncovered);
        return counts_;
    }

private:
    void choose(int depth, SubsetBits allowed, const std::vector<int>& uncovered) {
        if (depth == addedCount - 1) {
            chooseLast(allowed, uncovered);
            return;
        }
        SubsetBits branches = allowed;
        int fewest = subsetBitCount + 1;
        for (const int r : uncovered) {
            const SubsetBits covering = context_.requirements[r] & allowed;
            const int size = covering.count();
            if (size < fewest) {
                fewest = size;
                branches = covering;
                if (size == 0) return;
            }
        }
        std::vector<int>& remaining = remaining_[depth];
        branches.forEach([&](int candidate) {
            added_.indices[depth] = candidate;
            added_.sets[depth] = context_.candidates[candidate];
            SubsetBits nextAllowed = allowed & context_.compatibleCandidates[candidate];
            for (int earlier = 0; earlier < depth; ++earlier) {
                nextAllowed &= context_.candidatesLeavingNoPair[added_.sets[earlier] | added_.sets[depth]];
            }
            remaining.clear();
            for (const int r : uncovered) {
                if (!context_.requirements[r].contains(candidate)) remaining.push_back(r);
            }
            choose(depth + 1, nextAllowed, remaining);
            allowed.erase(candidate);
        });
    }

    void chooseLast(SubsetBits allowed, const std::vector<int>& uncovered) {
        const Mask joined = added_.sets[0] | added_.sets[1] | added_.sets[2];
        for (Mask rest = context_.all & ~joined; rest; rest &= rest - 1) allowed &= context_.candidatesHolding[std::countr_zero(rest)];
        for (const int r : uncovered) allowed &= context_.requirements[r];
        if (allowed.empty()) return;
        allowed.forEach([&](int candidate) {
            added_.indices[3] = candidate;
            added_.sets[3] = context_.candidates[candidate];
            ++counts_.generated;
            if (preferredOnly_ && !isPreferred()) return;
            ++counts_.accepted;
            consumer_(added_);
        });
    }

    bool isPreferred() {
        std::array<int, maximumBaseOrder> degrees;
        std::array<int, maximumBaseOrder> value;
        for (int v = 0; v < context_.order; ++v) {
            degrees[v] = std::popcount(context_.base.adjacency[v]);
            for (const Mask set : added_.sets) degrees[v] += (set >> v) & 1;
            value[v] = vertexValue(degrees[v]);
        }
        std::array<int, addedCount> addedValue;
        int own = 0;
        for (int i = 0; i < addedCount; ++i) own += addedValue[i] = vertexValue(std::popcount(added_.sets[i]));

        tieCount_ = 0;
        const auto beaten = [&](int rivalValue, int keptMask, Mask baseSet) {
            if (rivalValue > own) return true;
            if (rivalValue == own) ties_[tieCount_++] = {keptMask, baseSet};
            return false;
        };
        const auto sumOver = [&](Mask set) {
            int total = 0;
            for (; set; set &= set - 1) total += value[std::countr_zero(set)];
            return total;
        };
        for (int out = 0; out < addedCount; ++out) {
            Mask joined = 0;
            for (int i = 0; i < addedCount; ++i) joined |= i == out ? 0 : added_.sets[i];
            for (Mask rest = context_.all & ~joined; rest; rest &= rest - 1) {
                const int v = std::countr_zero(rest);
                if (beaten(own - addedValue[out] + value[v], 15 ^ (1 << out), Mask{1} << v)) return false;
            }
        }
        for (int i = 1; i < addedCount; ++i) {
            for (int j = 0; j < i; ++j) {
                for (std::uint64_t rest = context_.pairsAvoiding[added_.sets[i] | added_.sets[j]]; rest; rest &= rest - 1) {
                    const Mask pair = context_.independentPairs[std::countr_zero(rest)];
                    if (beaten(addedValue[i] + addedValue[j] + sumOver(pair), (1 << i) | (1 << j), pair)) return false;
                }
            }
        }
        for (int i = 0; i < addedCount; ++i) {
            for (const Mask triple : context_.triplesAvoidingCandidate[added_.indices[i]]) {
                if (beaten(addedValue[i] + sumOver(triple), 1 << i, triple)) return false;
            }
        }
        for (const Mask quadruple : context_.independentQuadruples) {
            if (beaten(sumOver(quadruple), 0, quadruple)) return false;
        }
        return tieCount_ == 0 || winsTies();
    }

    bool winsTies() const {
        std::array<int, addedCount> addedTriangles;
        int own = 0;
        for (int i = 0; i < addedCount; ++i) own += addedTriangles[i] = context_.edgesInside[added_.sets[i]];
        for (int t = 0; t < tieCount_; ++t) {
            int rival = 0;
            for (int i = 0; i < addedCount; ++i) rival += (ties_[t].kept >> i) & 1 ? addedTriangles[i] : 0;
            for (Mask rest = ties_[t].baseSet; rest; rest &= rest - 1) {
                const int v = std::countr_zero(rest);
                rival += context_.trianglesAt[v];
                for (const Mask set : added_.sets) {
                    if ((set >> v) & 1) rival += std::popcount(set & context_.base.adjacency[v]);
                }
            }
            if (rival > own) return false;
        }
        return true;
    }

    static int vertexValue(int degree) { return (degree << 12) + degree * degree; }

    struct Tie {
        int kept;
        Mask baseSet;
    };

    const BaseContext& context_;
    bool preferredOnly_;
    Consumer& consumer_;
    AddedSets added_;
    FirstLayerCounts counts_;
    std::array<std::vector<int>, addedCount> remaining_;
    std::array<Tie, 1024> ties_;
    int tieCount_ = 0;
};
