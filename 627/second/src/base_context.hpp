#pragma once

#include "graph_core.hpp"
#include "subset_bits.hpp"

#include <algorithm>
#include <vector>

constexpr int maximumBaseOrder = 10;
constexpr int addedCount = 4;
constexpr int independenceBound = 4;

struct Partition {
    std::array<std::uint16_t, 5> classes{};
};

struct UnsettledPair {
    int first;
    int second;
    Mask common;
};

class BaseContext {
public:
    explicit BaseContext(const Graph& graph) : base(graph), order(graph.order), all(graph.vertices()) {
        if (order > maximumBaseOrder) throw std::runtime_error("base graph too large");
        buildSubsetTables();
        buildIndependentSets();
        buildCandidates();
        buildSetFamilies();
        buildRequirements();
        buildFivePartitions();
    }

    Graph base;
    int order;
    Mask all;

    std::array<std::uint8_t, subsetBitCount> independence{};
    std::array<std::uint8_t, subsetBitCount> triangleFree{};
    std::array<std::uint8_t, subsetBitCount> edgesInside{};
    std::array<int, maximumBaseOrder> trianglesAt{};

    std::vector<Mask> independentPairs;
    std::vector<Mask> independentTriples;
    std::vector<Mask> independentQuadruples;
    std::array<std::uint64_t, subsetBitCount> pairsAvoiding{};

    std::vector<Mask> candidates;
    std::vector<SubsetBits> compatibleCandidates;
    std::vector<SubsetBits> independentTraces;
    std::vector<SubsetBits> leavingNoTriple;
    std::vector<std::vector<Mask>> triplesAvoidingCandidate;
    std::array<SubsetBits, maximumBaseOrder> candidatesHolding{};
    std::array<SubsetBits, maximumBaseOrder> subsetsHolding{};
    std::array<SubsetBits, subsetBitCount> candidatesLeavingNoPair;
    std::array<SubsetBits, subsetBitCount> subsetsLeavingNoPair;
    SubsetBits admissibleSubsets{};

    std::vector<SubsetBits> requirements;
    std::vector<Partition> fourPartitions;
    std::vector<Partition> fivePartitions;
    std::vector<SubsetBits> fittingFivePartitions;
    std::vector<UnsettledPair> unsettledPairs;

    bool isIndependent(Mask set) const { return independence[set] == std::popcount(set); }

private:
    void buildSubsetTables() {
        triangleFree[0] = 1;
        for (Mask set = 1; set <= all; ++set) {
            const Mask neighbours = base.adjacency[std::countr_zero(set)];
            const Mask others = set & (set - 1);
            independence[set] = std::max<std::uint8_t>(independence[others], independence[others & ~neighbours] + 1);
            triangleFree[set] = triangleFree[others] && isIndependent(others & neighbours);
            edgesInside[set] = edgesInside[others] + std::popcount(others & neighbours);
        }
        for (int v = 0; v < order; ++v) trianglesAt[v] = edgesInside[base.adjacency[v]];
    }

    void buildIndependentSets() {
        for (Mask set = 1; set <= all; ++set) {
            if (!isIndependent(set)) continue;
            const int size = std::popcount(set);
            if (size == 2) independentPairs.push_back(set);
            if (size == 3) independentTriples.push_back(set);
            if (size == 4) independentQuadruples.push_back(set);
            if (size > independenceBound) throw std::runtime_error("base graph exceeds the independence bound");
        }
        for (Mask set = 0; set <= all; ++set) {
            for (std::size_t p = 0; p < independentPairs.size(); ++p) {
                if (!(independentPairs[p] & set)) pairsAvoiding[set] |= std::uint64_t{1} << p;
            }
        }
    }

    bool isDominating(Mask set) const {
        for (Mask rest = all & ~set; rest; rest &= rest - 1) {
            if (!(base.adjacency[std::countr_zero(rest)] & set)) return false;
        }
        return true;
    }

    void buildCandidates() {
        for (Mask set = 1; set <= all; ++set) {
            if (triangleFree[set] && independence[all & ~set] <= independenceBound - 1 && isDominating(set)) candidates.push_back(set);
        }
        compatibleCandidates.assign(candidates.size(), SubsetBits{});
        for (std::size_t a = 0; a < candidates.size(); ++a) {
            for (std::size_t b = 0; b < candidates.size(); ++b) {
                const bool meeting = candidates[a] & candidates[b];
                if (meeting && independence[all & ~(candidates[a] | candidates[b])] <= independenceBound - 2) compatibleCandidates[a].insert(b);
            }
            for (int v = 0; v < order; ++v) {
                if ((candidates[a] >> v) & 1) candidatesHolding[v].insert(a);
            }
        }
    }

    void fillLeavingNoPair(std::array<SubsetBits, subsetBitCount>& table, const std::array<SubsetBits, maximumBaseOrder>& holding, const SubsetBits& universe) const {
        table[all] = universe;
        for (Mask set = all; set-- > 0;) {
            const Mask outside = all & ~set;
            const int v = std::countr_zero(outside);
            SubsetBits family = table[set | (Mask{1} << v)];
            for (Mask rest = outside & (outside - 1) & ~base.adjacency[v]; rest; rest &= rest - 1) {
                SubsetBits either = holding[v];
                either |= holding[std::countr_zero(rest)];
                family &= either;
            }
            table[set] = family;
        }
    }

    void buildSetFamilies() {
        const SubsetBits everySubset = SubsetBits::firstBits(static_cast<int>(all) + 1);
        for (Mask set = 0; set <= all; ++set) {
            if (triangleFree[set] && independence[all & ~set] <= independenceBound - 1) admissibleSubsets.insert(set);
            for (int v = 0; v < order; ++v) {
                if ((set >> v) & 1) subsetsHolding[v].insert(set);
            }
        }
        fillLeavingNoPair(candidatesLeavingNoPair, candidatesHolding, SubsetBits::firstBits(static_cast<int>(candidates.size())));
        fillLeavingNoPair(subsetsLeavingNoPair, subsetsHolding, everySubset);
        triplesAvoidingCandidate.resize(candidates.size());
        for (std::size_t a = 0; a < candidates.size(); ++a) {
            SubsetBits traces = everySubset;
            for (int v = 0; v < order; ++v) {
                if (!((candidates[a] >> v) & 1)) continue;
                for (Mask rest = base.adjacency[v] & candidates[a] & ~((Mask{2} << v) - 1); rest; rest &= rest - 1) {
                    traces.subtract(subsetsHolding[v] & subsetsHolding[std::countr_zero(rest)]);
                }
            }
            independentTraces.push_back(traces);
            SubsetBits noTriple = everySubset;
            for (const Mask triple : independentTriples) {
                if (triple & candidates[a]) continue;
                triplesAvoidingCandidate[a].push_back(triple);
                SubsetBits meeting{};
                for (Mask rest = triple; rest; rest &= rest - 1) meeting |= subsetsHolding[std::countr_zero(rest)];
                noTriple &= meeting;
            }
            leavingNoTriple.push_back(noTriple);
        }
    }

    template <int classTotal>
    void enumeratePartitions(int vertex, int used, Partition& current, std::vector<Partition>& found) const {
        if (vertex == order) {
            if (used == classTotal) found.push_back(current);
            return;
        }
        if (classTotal - used > order - vertex) return;
        for (int c = 0; c < std::min(used + 1, classTotal); ++c) {
            if (base.adjacency[vertex] & current.classes[c]) continue;
            current.classes[c] |= static_cast<std::uint16_t>(1 << vertex);
            enumeratePartitions<classTotal>(vertex + 1, std::max(used, c + 1), current, found);
            current.classes[c] &= static_cast<std::uint16_t>(~(1 << vertex));
        }
    }

    SubsetBits candidatesMeetingAll(const Partition& partition, int classTotal) const {
        SubsetBits result = SubsetBits::firstBits(static_cast<int>(candidates.size()));
        for (int c = 0; c < classTotal; ++c) {
            SubsetBits meeting{};
            for (Mask rest = partition.classes[c]; rest; rest &= rest - 1) meeting |= candidatesHolding[std::countr_zero(rest)];
            result &= meeting;
        }
        return result;
    }

    std::vector<int> sortByStrength(std::vector<Partition>& partitions, int classTotal) const {
        std::vector<std::pair<int, Partition>> ranked;
        for (Partition& partition : partitions) {
            std::sort(partition.classes.begin(), partition.classes.begin() + classTotal,
                      [](std::uint16_t left, std::uint16_t right) { return std::popcount(left) > std::popcount(right); });
            ranked.emplace_back(candidatesMeetingAll(partition, classTotal).count(), partition);
        }
        std::ranges::stable_sort(ranked, {}, &std::pair<int, Partition>::first);
        std::vector<int> strengths;
        for (std::size_t i = 0; i < ranked.size(); ++i) {
            partitions[i] = ranked[i].second;
            strengths.push_back(ranked[i].first);
        }
        return strengths;
    }

    void buildRequirements() {
        Partition current;
        enumeratePartitions<4>(0, 0, current, fourPartitions);
        sortByStrength(fourPartitions, 4);
        std::vector<SubsetBits> families;
        for (const Partition& partition : fourPartitions) families.push_back(candidatesMeetingAll(partition, 4));
        for (const Mask pair : independentPairs) {
            const int first = std::countr_zero(pair);
            const int second = std::countr_zero(pair & (pair - 1));
            const Mask common = base.adjacency[first] & base.adjacency[second];
            if (!common) families.push_back(candidatesHolding[first] & candidatesHolding[second]);
            if (isIndependent(common)) unsettledPairs.push_back({first, second, common});
        }
        std::vector<std::pair<int, std::size_t>> ranking;
        for (std::size_t f = 0; f < families.size(); ++f) ranking.emplace_back(families[f].count(), f);
        std::ranges::sort(ranking);
        for (const auto& [size, f] : ranking) {
            const bool implied = std::ranges::any_of(requirements, [&](const SubsetBits& kept) { return kept.isSubsetOf(families[f]); });
            if (!implied) requirements.push_back(families[f]);
        }
    }

    void buildFivePartitions() {
        Partition current;
        enumeratePartitions<5>(0, 0, current, fivePartitions);
        sortByStrength(fivePartitions, 5);
        if (fivePartitions.size() > subsetBitCount) fivePartitions.resize(subsetBitCount);
        fittingFivePartitions.assign(candidates.size(), SubsetBits{});
        for (std::size_t p = 0; p < fivePartitions.size(); ++p) {
            const SubsetBits meeting = candidatesMeetingAll(fivePartitions[p], 5);
            for (std::size_t a = 0; a < candidates.size(); ++a) {
                if (!meeting.contains(a)) fittingFivePartitions[a].insert(p);
            }
        }
    }
};
