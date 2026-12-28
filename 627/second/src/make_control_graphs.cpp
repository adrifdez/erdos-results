#include "graph_core.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

using Generator = std::mt19937_64;

static void completeToMaximal(Graph& graph, Generator& generator) {
    std::vector<std::pair<int, int>> nonEdges;
    for (int v = 1; v < graph.order; ++v) {
        for (int u = 0; u < v; ++u) {
            if (!graph.adjacent(u, v)) nonEdges.emplace_back(u, v);
        }
    }
    std::ranges::shuffle(nonEdges, generator);
    for (const auto& [u, v] : nonEdges) {
        if (!containsEdge(graph, graph.adjacency[u] & graph.adjacency[v])) graph.addEdge(u, v);
    }
}

static Graph withoutVertices(const Graph& graph, Mask removed) {
    std::vector<int> kept;
    for (int v = 0; v < graph.order; ++v) {
        if (!((removed >> v) & 1)) kept.push_back(v);
    }
    Graph result;
    result.order = static_cast<int>(kept.size());
    for (int j = 1; j < result.order; ++j) {
        for (int i = 0; i < j; ++i) {
            if (graph.adjacent(kept[i], kept[j])) result.addEdge(i, j);
        }
    }
    return result;
}

static void dropEdges(Graph& graph, int dropped, Generator& generator) {
    for (int attempt = 0; attempt < dropped; ++attempt) {
        const int u = static_cast<int>(generator() % graph.order);
        const int v = static_cast<int>(generator() % graph.order);
        if (u != v && graph.adjacent(u, v)) graph.removeEdge(u, v);
    }
}

static int shrink(int minimumChromatic, int smallestOrder, int rounds, std::uint64_t seed) {
    Generator generator(seed);
    std::string line;
    std::vector<Graph> population;
    while (std::getline(std::cin, line)) population.push_back(decodeGraph6(line));
    int bestOrder = maximumOrder;
    for (int round = 0; round < rounds; ++round) {
        Graph graph = population[generator() % population.size()];
        if (generator() % 2) dropEdges(graph, 1 + static_cast<int>(generator() % 4), generator);
        completeToMaximal(graph, generator);
        if (isColourable(graph, minimumChromatic - 1)) continue;
        bool shrunk = false;
        for (int v = 0; v < graph.order && !shrunk && graph.order > smallestOrder; ++v) {
            Graph smaller = withoutVertices(graph, Mask{1} << v);
            if (isColourable(smaller, minimumChromatic - 1)) continue;
            completeToMaximal(smaller, generator);
            graph = smaller;
            shrunk = true;
        }
        if (graph.order < bestOrder) {
            bestOrder = graph.order;
            std::erase_if(population, [&](const Graph& member) { return member.order > bestOrder + 1; });
        }
        if (graph.order <= bestOrder + 1) {
            if (population.size() < 500) population.push_back(graph);
            else population[generator() % population.size()] = graph;
        }
    }
    for (const Graph& graph : population) {
        if (graph.order == bestOrder) std::cout << encodeGraph6(graph) << '\n';
    }
    std::cerr << "smallest order " << bestOrder << '\n';
    return 0;
}

static int randomMaximal(int order, int minimumChromatic, int wanted, std::uint64_t seed) {
    Generator generator(seed);
    for (int found = 0; found < wanted;) {
        Graph graph;
        graph.order = order;
        completeToMaximal(graph, generator);
        if (isColourable(graph, minimumChromatic - 1)) continue;
        std::cout << encodeGraph6(graph) << '\n';
        ++found;
    }
    return 0;
}

static int strip(int size, int perGraph, int maximumBaseChromatic, std::uint64_t seed) {
    Generator generator(seed);
    std::string line;
    while (std::getline(std::cin, line)) {
        const Graph graph = decodeGraph6(line);
        int printed = 0;
        for (int attempt = 0; attempt < 100000 && printed < perGraph; ++attempt) {
            Mask available = graph.vertices();
            Mask chosen = 0;
            while (available && std::popcount(chosen) < size) {
                const int v = static_cast<int>(generator() % graph.order);
                if (!((available >> v) & 1)) continue;
                chosen |= Mask{1} << v;
                available &= ~graph.adjacency[v] & ~(Mask{1} << v);
            }
            if (std::popcount(chosen) != size) continue;
            const Graph base = withoutVertices(graph, chosen);
            if (!isColourable(base, maximumBaseChromatic)) continue;
            std::cout << encodeGraph6(base) << ' ' << line << ' ' << independenceNumber(graph, graph.vertices()) << '\n';
            ++printed;
        }
    }
    return 0;
}

int main(int argumentCount, char** arguments) {
    const std::vector<std::string> words(arguments + 1, arguments + argumentCount);
    const auto number = [&](std::size_t i) { return std::atoi(words.at(i).c_str()); };
    if (words.size() == 5 && words[0] == "shrink") return shrink(number(1), number(2), number(3), number(4));
    if (words.size() == 5 && words[0] == "random") return randomMaximal(number(1), number(2), number(3), number(4));
    if (words.size() == 5 && words[0] == "strip") return strip(number(1), number(2), number(3), number(4));
    std::cerr << "usage: shrink <chi> <order> <rounds> <seed> | random <order> <chi> <count> <seed> | strip <size> <per graph> <max base chi> <seed>\n";
    return 2;
}
