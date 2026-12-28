#include "graph_core.hpp"

#include <iostream>

static Graph circulant(int order, Mask steps) {
    Graph graph;
    graph.order = order;
    for (int v = 0; v < order; ++v) {
        for (Mask rest = steps; rest; rest &= rest - 1) graph.addEdge(v, (v + std::countr_zero(rest) + 1) % order);
    }
    return graph;
}

int main() {
    for (int order = 22; order <= 30; ++order) {
        int found = 0;
        for (Mask steps = 1; steps < (Mask{1} << (order / 2)); ++steps) {
            const Graph graph = circulant(order, steps);
            if (std::popcount(graph.adjacency[0]) < 6 || containsTriangle(graph, graph.adjacency[0])) continue;
            if (isColourable(graph, 6)) continue;
            if (found++ < 3) std::cout << encodeGraph6(graph) << '\n';
        }
        std::cerr << order << " vertices: " << found << " K4-free circulants with chi >= 7\n";
    }
}
