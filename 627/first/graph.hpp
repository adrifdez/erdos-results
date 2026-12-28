#pragma once
#include <array>
#include <cstdint>
#include <string>

using Mask = std::uint32_t;
using Classes = std::array<Mask, 8>;

struct Graph {
  int order = 0;
  std::array<Mask, 32> adjacency{};
  Mask everything() const { return (Mask{1} << order) - 1; }
  bool linked(int a, int b) const { return (adjacency[a] >> b) & 1; }
  void toggle(int a, int b) {
    adjacency[a] ^= Mask{1} << b;
    adjacency[b] ^= Mask{1} << a;
  }
};

inline Graph decode(const std::string& text) {
  Graph graph;
  graph.order = text[0] - 63;
  int bit = 0;
  for (int column = 1; column < graph.order; ++column)
    for (int row = 0; row < column; ++row, ++bit)
      if (((text[1 + bit / 6] - 63) >> (5 - bit % 6)) & 1) graph.toggle(row, column);
  return graph;
}

inline std::string encode(const Graph& graph) {
  std::string text(1, static_cast<char>(63 + graph.order));
  int value = 0;
  int filled = 0;
  for (int column = 1; column < graph.order; ++column)
    for (int row = 0; row < column; ++row) {
      value = 2 * value + (graph.linked(column, row) ? 1 : 0);
      if (++filled < 6) continue;
      text.push_back(static_cast<char>(63 + value));
      value = filled = 0;
    }
  if (filled) text.push_back(static_cast<char>(63 + (value << (6 - filled))));
  return text;
}

inline bool hasIndependent(const Graph& graph, Mask candidates, int size) {
  if (size == 0) return true;
  while (__builtin_popcount(candidates) >= size) {
    const int vertex = __builtin_ctz(candidates);
    candidates &= candidates - 1;
    if (hasIndependent(graph, candidates & ~graph.adjacency[vertex], size - 1)) return true;
  }
  return false;
}

inline bool colourable(const Graph& graph, Mask open, int colours, Classes* classes = nullptr) {
  if (!open) return true;
  if (colours == 0) return false;
  int first = __builtin_ctz(open);
  for (Mask rest = open; rest; rest &= rest - 1) {
    const int vertex = __builtin_ctz(rest);
    if (__builtin_popcount(graph.adjacency[vertex] & open) > __builtin_popcount(graph.adjacency[first] & open)) first = vertex;
  }
  std::array<std::pair<Mask, Mask>, 64> stack;
  int height = 0;
  stack[height++] = {Mask{1} << first, open & ~graph.adjacency[first] & ~(Mask{1} << first)};
  while (height) {
    const auto [part, candidates] = stack[--height];
    if (!candidates) {
      if (classes) (*classes)[colours - 1] = part;
      if (colourable(graph, open & ~part, colours - 1, classes)) return true;
      continue;
    }
    const int vertex = __builtin_ctz(candidates);
    const Mask bit = Mask{1} << vertex;
    if (graph.adjacency[vertex] & candidates) stack[height++] = {part, candidates & ~bit};
    stack[height++] = {part | bit, candidates & ~graph.adjacency[vertex] & ~bit};
  }
  return false;
}
