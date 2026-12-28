#pragma once

#include <array>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

using Mask = std::uint32_t;

constexpr int maximumOrder = 30;

struct Graph {
    int order = 0;
    std::array<Mask, maximumOrder> adjacency{};

    Mask vertices() const { return (Mask{1} << order) - 1; }
    bool adjacent(int u, int v) const { return (adjacency[u] >> v) & 1; }

    void addEdge(int u, int v) {
        adjacency[u] |= Mask{1} << v;
        adjacency[v] |= Mask{1} << u;
    }

    void removeEdge(int u, int v) {
        adjacency[u] &= ~(Mask{1} << v);
        adjacency[v] &= ~(Mask{1} << u);
    }

    void addVertex(Mask neighbourhood) {
        const int added = order++;
        adjacency[added] = 0;
        for (Mask rest = neighbourhood; rest; rest &= rest - 1) addEdge(added, std::countr_zero(rest));
    }
};

inline Graph decodeGraph6(std::string_view text) {
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) text.remove_suffix(1);
    if (text.empty()) throw std::runtime_error("empty graph6 line");
    Graph graph;
    graph.order = text[0] - 63;
    if (graph.order < 1 || graph.order > maximumOrder) throw std::runtime_error("unsupported graph order");
    const std::size_t bitCount = static_cast<std::size_t>(graph.order) * (graph.order - 1) / 2;
    if (text.size() != 1 + (bitCount + 5) / 6) throw std::runtime_error("graph6 line has wrong length: " + std::string(text));
    std::size_t position = 0;
    for (int column = 1; column < graph.order; ++column) {
        for (int row = 0; row < column; ++row, ++position) {
            const int value = text[1 + position / 6] - 63;
            if (value < 0 || value > 63) throw std::runtime_error("invalid graph6 character");
            if ((value >> (5 - position % 6)) & 1) graph.addEdge(row, column);
        }
    }
    return graph;
}

inline std::string encodeGraph6(const Graph& graph) {
    const std::size_t bitCount = static_cast<std::size_t>(graph.order) * (graph.order - 1) / 2;
    std::string text(1 + (bitCount + 5) / 6, 63);
    text[0] = static_cast<char>(63 + graph.order);
    std::size_t position = 0;
    for (int column = 1; column < graph.order; ++column) {
        for (int row = 0; row < column; ++row, ++position) {
            if (graph.adjacent(row, column)) text[1 + position / 6] += static_cast<char>(1 << (5 - position % 6));
        }
    }
    return text;
}

inline bool containsEdge(const Graph& graph, Mask within) {
    for (Mask rest = within; rest; rest &= rest - 1) {
        if (graph.adjacency[std::countr_zero(rest)] & within) return true;
    }
    return false;
}

inline bool containsTriangle(const Graph& graph, Mask within) {
    for (Mask rest = within; rest; rest &= rest - 1) {
        const int lowest = std::countr_zero(rest);
        if (containsEdge(graph, graph.adjacency[lowest] & (rest & (rest - 1)))) return true;
    }
    return false;
}

inline bool isK4Free(const Graph& graph) {
    for (int v = 0; v < graph.order; ++v) {
        if (containsTriangle(graph, graph.adjacency[v] & ~((Mask{2} << v) - 1))) return false;
    }
    return true;
}

inline int independenceNumber(const Graph& graph, Mask within) {
    if (!within) return 0;
    int pivot = -1;
    int pivotDegree = -1;
    for (Mask rest = within; rest; rest &= rest - 1) {
        const int v = std::countr_zero(rest);
        const int degree = std::popcount(graph.adjacency[v] & within);
        if (degree <= 1) return 1 + independenceNumber(graph, within & ~graph.adjacency[v] & ~(Mask{1} << v));
        if (degree > pivotDegree) {
            pivot = v;
            pivotDegree = degree;
        }
    }
    const Mask pivotBit = Mask{1} << pivot;
    const int withPivot = 1 + independenceNumber(graph, within & ~graph.adjacency[pivot] & ~pivotBit);
    const int withoutPivot = independenceNumber(graph, within & ~pivotBit);
    return withPivot > withoutPivot ? withPivot : withoutPivot;
}

struct Colouring {
    int classCount = 0;
    std::array<Mask, 8> classes{};
};

inline bool completeColouring(const Graph& graph, Mask uncoloured, Colouring& colouring, int usedClasses) {
    if (!uncoloured) return true;
    int chosen = -1;
    int fewestOptions = 100;
    int highestDegree = -1;
    for (Mask rest = uncoloured; rest; rest &= rest - 1) {
        const int v = std::countr_zero(rest);
        int options = usedClasses < colouring.classCount ? 1 : 0;
        for (int c = 0; c < usedClasses; ++c) options += !(graph.adjacency[v] & colouring.classes[c]);
        const int degree = std::popcount(graph.adjacency[v] & uncoloured);
        if (options < fewestOptions || (options == fewestOptions && degree > highestDegree)) {
            chosen = v;
            fewestOptions = options;
            highestDegree = degree;
        }
    }
    if (fewestOptions == 0) return false;
    const Mask bit = Mask{1} << chosen;
    const int reachable = usedClasses < colouring.classCount ? usedClasses + 1 : usedClasses;
    for (int c = 0; c < reachable; ++c) {
        if (graph.adjacency[chosen] & colouring.classes[c]) continue;
        colouring.classes[c] |= bit;
        if (completeColouring(graph, uncoloured & ~bit, colouring, c == usedClasses ? usedClasses + 1 : usedClasses)) return true;
        colouring.classes[c] &= ~bit;
    }
    return false;
}

inline bool findColouring(const Graph& graph, int classCount, Colouring& colouring) {
    colouring = Colouring{};
    colouring.classCount = classCount;
    return completeColouring(graph, graph.vertices(), colouring, 0);
}

inline bool isColourable(const Graph& graph, int classCount) {
    Colouring colouring;
    return findColouring(graph, classCount, colouring);
}

inline bool nonEdgesHaveCommonNeighbour(const Graph& graph) {
    for (int v = 1; v < graph.order; ++v) {
        for (int u = 0; u < v; ++u) {
            if (!graph.adjacent(u, v) && !(graph.adjacency[u] & graph.adjacency[v])) return false;
        }
    }
    return true;
}

inline bool nonEdgesHaveAdjacentCommonNeighbours(const Graph& graph) {
    for (int v = 1; v < graph.order; ++v) {
        for (int u = 0; u < v; ++u) {
            if (!graph.adjacent(u, v) && !containsEdge(graph, graph.adjacency[u] & graph.adjacency[v])) return false;
        }
    }
    return true;
}
