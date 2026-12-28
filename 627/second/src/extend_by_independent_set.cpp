#include "graph_core.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <vector>

enum class Mode { any, commonNeighbours, maximal };

struct Request {
    int addedSize = 4;
    int minimumChromatic = 0;
    int maximumIndependence = maximumOrder;
    Mode mode = Mode::maximal;
};

class SubsetTables {
public:
    explicit SubsetTables(const Graph& graph)
        : independence_(std::size_t{1} << graph.order), triangleFree_(std::size_t{1} << graph.order) {
        independence_[0] = 0;
        triangleFree_[0] = 1;
        for (Mask subset = 1; subset < independence_.size(); ++subset) {
            const Mask neighbours = graph.adjacency[std::countr_zero(subset)];
            const Mask others = subset & (subset - 1);
            independence_[subset] = std::max<std::uint8_t>(independence_[others], independence_[others & ~neighbours] + 1);
            triangleFree_[subset] = triangleFree_[others] && isIndependent(others & neighbours);
        }
    }

    int independence(Mask subset) const { return independence_[subset]; }
    bool isIndependent(Mask subset) const { return independence_[subset] == std::popcount(subset); }
    bool isTriangleFree(Mask subset) const { return triangleFree_[subset]; }

private:
    std::vector<std::uint8_t> independence_;
    std::vector<std::uint8_t> triangleFree_;
};

class Extender {
public:
    Extender(const Graph& base, const Request& request) : base_(base), request_(request), tables_(base) {}

    std::uint64_t run() {
        choose(base_, 0, candidates());
        return emitted_;
    }

private:
    bool isDominating(Mask set) const {
        for (Mask rest = base_.vertices() & ~set; rest; rest &= rest - 1) {
            if (!(base_.adjacency[std::countr_zero(rest)] & set)) return false;
        }
        return true;
    }

    bool isMaximalTriangleFree(Mask set) const {
        for (Mask rest = base_.vertices() & ~set; rest; rest &= rest - 1) {
            if (tables_.isTriangleFree(set | (rest & -rest))) return false;
        }
        return true;
    }

    std::vector<Mask> candidates() const {
        std::vector<Mask> found;
        const Mask all = base_.vertices();
        for (Mask set = 0; set <= all; ++set) {
            if (!tables_.isTriangleFree(set)) continue;
            if (tables_.independence(all & ~set) > request_.maximumIndependence - 1) continue;
            if (request_.mode == Mode::commonNeighbours && !isDominating(set)) continue;
            if (request_.mode == Mode::maximal && !isMaximalTriangleFree(set)) continue;
            found.push_back(set);
        }
        return found;
    }

    bool compatible(Mask first, Mask second) const {
        if (tables_.independence(base_.vertices() & ~(first | second)) > request_.maximumIndependence - 2) return false;
        if (request_.mode == Mode::commonNeighbours) return first & second;
        if (request_.mode == Mode::maximal) return !tables_.isIndependent(first & second);
        return true;
    }

    static bool meetsEveryClass(Mask set, const Colouring& colouring) {
        for (int c = 0; c < colouring.classCount; ++c) {
            if (!(set & colouring.classes[c])) return false;
        }
        return true;
    }

    bool isDefeated(const Colouring& colouring, const Graph& extended) const {
        for (int v = base_.order; v < extended.order; ++v) {
            if (meetsEveryClass(extended.adjacency[v] & base_.vertices(), colouring)) return true;
        }
        return false;
    }

    const Colouring* undefeatedColouring(const Graph& extended, const std::vector<Mask>& allowed) {
        const Colouring* best = nullptr;
        std::ptrdiff_t fewest = 0;
        for (const Colouring& colouring : colourings_) {
            if (isDefeated(colouring, extended)) continue;
            const auto defeating = std::ranges::count_if(allowed, [&](Mask set) { return meetsEveryClass(set, colouring); });
            if (!best || defeating < fewest) {
                best = &colouring;
                fewest = defeating;
            }
            if (fewest == 0) return best;
        }
        if (best) return best;
        Colouring colouring;
        if (!findColouring(extended, request_.minimumChromatic - 1, colouring)) return nullptr;
        for (Mask& colourClass : colouring.classes) colourClass &= base_.vertices();
        colourings_.push_back(colouring);
        return &colourings_.back();
    }

    void choose(const Graph& extended, int chosenCount, std::vector<Mask> allowed) {
        const Colouring* pending = undefeatedColouring(extended, allowed);
        if (chosenCount == request_.addedSize) {
            if (!pending) emit(extended);
            return;
        }
        const bool mustDefeat = pending != nullptr;
        const Colouring target = mustDefeat ? *pending : Colouring{};
        std::vector<Mask> branches;
        std::ranges::copy_if(allowed, std::back_inserter(branches), [&](Mask set) { return !mustDefeat || meetsEveryClass(set, target); });
        for (const Mask branch : branches) {
            std::vector<Mask> remaining;
            std::ranges::copy_if(allowed, std::back_inserter(remaining), [&](Mask set) { return compatible(branch, set); });
            Graph next = extended;
            next.addVertex(branch);
            choose(next, chosenCount + 1, std::move(remaining));
            std::erase(allowed, branch);
        }
    }

    void emit(const Graph& extended) {
        if (!isK4Free(extended)) throw std::logic_error("extension contains K4");
        if (independenceNumber(extended, extended.vertices()) > request_.maximumIndependence) return;
        if (request_.mode == Mode::commonNeighbours && !nonEdgesHaveCommonNeighbour(extended)) return;
        if (request_.mode == Mode::maximal && !nonEdgesHaveAdjacentCommonNeighbours(extended)) return;
        ++emitted_;
        std::cout << encodeGraph6(extended) << '\n';
    }

    Graph base_;
    Request request_;
    SubsetTables tables_;
    std::vector<Colouring> colourings_;
    std::uint64_t emitted_ = 0;
};

int main(int argumentCount, char** arguments) {
    Request request;
    for (int i = 1; i < argumentCount; ++i) {
        const std::string_view option = arguments[i];
        if (option == "--any") request.mode = Mode::any;
        else if (option == "--plus") request.mode = Mode::commonNeighbours;
        else if (option == "--maximal") request.mode = Mode::maximal;
        else if (option == "--size" && i + 1 < argumentCount) request.addedSize = std::atoi(arguments[++i]);
        else if (option == "--min-chi" && i + 1 < argumentCount) request.minimumChromatic = std::atoi(arguments[++i]);
        else if (option == "--max-alpha" && i + 1 < argumentCount) request.maximumIndependence = std::atoi(arguments[++i]);
        else {
            std::cerr << "unknown option " << option << '\n';
            return 2;
        }
    }
    if (request.minimumChromatic < 3 || request.minimumChromatic > 9) {
        std::cerr << "--min-chi between 3 and 9 is required\n";
        return 2;
    }
    std::ios::sync_with_stdio(false);
    std::string line;
    std::uint64_t readCount = 0;
    std::uint64_t emittedCount = 0;
    while (std::getline(std::cin, line)) {
        ++readCount;
        emittedCount += Extender(decodeGraph6(line), request).run();
    }
    std::cout.flush();
    if (!std::cout) return 3;
    std::cerr << "read " << readCount << " emitted " << emittedCount << '\n';
    return 0;
}
