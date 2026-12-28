#include "graph_core.hpp"

#include <cstdlib>
#include <iostream>

int main(int argumentCount, char** arguments) {
    if (argumentCount != 3) {
        std::cerr << "usage: remove_one_edge <minimum chromatic number> <maximum independence number>\n";
        return 2;
    }
    const int minimumChromatic = std::atoi(arguments[1]);
    const int maximumIndependence = std::atoi(arguments[2]);
    std::ios::sync_with_stdio(false);
    std::string line;
    while (std::getline(std::cin, line)) {
        Graph graph = decodeGraph6(line);
        for (int v = 1; v < graph.order; ++v) {
            for (int u = 0; u < v; ++u) {
                if (!graph.adjacent(u, v)) continue;
                graph.removeEdge(u, v);
                if (nonEdgesHaveCommonNeighbour(graph) && independenceNumber(graph, graph.vertices()) <= maximumIndependence &&
                    !isColourable(graph, minimumChromatic - 1)) {
                    std::cout << encodeGraph6(graph) << '\n';
                }
                graph.addEdge(u, v);
            }
        }
    }
    std::cout.flush();
    return std::cout ? 0 : 3;
}
