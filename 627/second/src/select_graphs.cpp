#include "graph_core.hpp"

#include <cstdlib>
#include <iostream>

struct Criteria {
    int minimumChromatic = 0;
    int minimumIndependence = 0;
    int maximumIndependence = maximumOrder;
    bool commonNeighbours = false;
    bool maximal = false;
};

static bool accepts(const Criteria& criteria, const Graph& graph) {
    if (!isK4Free(graph)) return false;
    if (criteria.commonNeighbours && !nonEdgesHaveCommonNeighbour(graph)) return false;
    if (criteria.maximal && !nonEdgesHaveAdjacentCommonNeighbours(graph)) return false;
    const int independence = independenceNumber(graph, graph.vertices());
    if (independence > criteria.maximumIndependence || independence < criteria.minimumIndependence) return false;
    return criteria.minimumChromatic <= 1 || !isColourable(graph, criteria.minimumChromatic - 1);
}

int main(int argumentCount, char** arguments) {
    Criteria criteria;
    for (int i = 1; i < argumentCount; ++i) {
        const std::string_view option = arguments[i];
        if (option == "--plus") criteria.commonNeighbours = true;
        else if (option == "--maximal") criteria.maximal = true;
        else if (option == "--min-chi" && i + 1 < argumentCount) criteria.minimumChromatic = std::atoi(arguments[++i]);
        else if (option == "--min-alpha" && i + 1 < argumentCount) criteria.minimumIndependence = std::atoi(arguments[++i]);
        else if (option == "--max-alpha" && i + 1 < argumentCount) criteria.maximumIndependence = std::atoi(arguments[++i]);
        else {
            std::cerr << "unknown option " << option << '\n';
            return 2;
        }
    }
    std::ios::sync_with_stdio(false);
    std::string line;
    std::uint64_t readCount = 0;
    std::uint64_t acceptedCount = 0;
    while (std::getline(std::cin, line)) {
        ++readCount;
        if (accepts(criteria, decodeGraph6(line))) {
            ++acceptedCount;
            std::cout << line << '\n';
        }
    }
    std::cout.flush();
    if (!std::cout) return 3;
    std::cerr << "read " << readCount << " accepted " << acceptedCount << '\n';
    return 0;
}
