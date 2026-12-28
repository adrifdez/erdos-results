#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using Mask = std::uint32_t;

struct Graph {
  int order;
  std::vector<Mask> adjacency;
};

Graph decode(const std::string& text) {
  Graph graph{text[0] - 63, std::vector<Mask>(text[0] - 63, 0)};
  int bit = 0;
  for (int column = 1; column < graph.order; ++column)
    for (int row = 0; row < column; ++row, ++bit)
      if (((text[1 + bit / 6] - 63) >> (5 - bit % 6)) & 1) {
        graph.adjacency[row] |= Mask{1} << column;
        graph.adjacency[column] |= Mask{1} << row;
      }
  return graph;
}

bool hasIndependent(const Graph& graph, Mask candidates, int size) {
  if (size == 0) return true;
  if (__builtin_popcount(candidates) < size) return false;
  while (candidates) {
    const int vertex = __builtin_ctz(candidates);
    candidates &= candidates - 1;
    if (hasIndependent(graph, candidates & ~graph.adjacency[vertex], size - 1)) return true;
  }
  return false;
}

bool colourable(const Graph& graph, Mask open, int colours) {
  if (!open) return true;
  if (colours == 0) return false;
  const int first = __builtin_ctz(open);
  std::vector<std::pair<Mask, Mask>> stack{{Mask{1} << first, open & ~graph.adjacency[first] & ~(Mask{1} << first)}};
  while (!stack.empty()) {
    const auto [chosen, candidates] = stack.back();
    stack.pop_back();
    if (!candidates) {
      if (colourable(graph, open & ~chosen, colours - 1)) return true;
      continue;
    }
    const int vertex = __builtin_ctz(candidates);
    const Mask bit = Mask{1} << vertex;
    stack.push_back({chosen | bit, candidates & ~graph.adjacency[vertex] & ~bit});
    if (graph.adjacency[vertex] & candidates) stack.push_back({chosen, candidates & ~bit});
  }
  return false;
}

int main(int argc, char** argv) {
  const int forbiddenIndependent = std::stoi(argv[argc - 2]);
  const int tooFewColours = std::stoi(argv[argc - 1]);
  long read = 0;
  long kept = 0;
  for (std::string line; std::getline(std::cin, line);) {
    ++read;
    const Graph graph = decode(line);
    const Mask everything = (Mask{1} << graph.order) - 1;
    if (hasIndependent(graph, everything, forbiddenIndependent)) continue;
    if (colourable(graph, everything, tooFewColours)) continue;
    ++kept;
    std::cout << line << "\n";
  }
  std::cerr << "read " << read << " kept " << kept << "\n";
}
