#include <atomic>
#include <fstream>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

#include "graph.hpp"

bool commonNeighbours(const Graph& graph) {
  for (int a = 0; a < graph.order; ++a)
    for (int b = 0; b < a; ++b)
      if (!graph.linked(a, b) && !(graph.adjacency[a] & graph.adjacency[b])) return false;
  return true;
}

int main(int argc, char** argv) {
  if (argc != 5) {
    std::cerr << "usage: shrink <graphs.g6> <independence> <chromatic> <threads>\n";
    return 2;
  }
  const int independence = std::stoi(argv[2]);
  const int chromatic = std::stoi(argv[3]);
  std::ifstream input(argv[1]);
  std::vector<std::string> lines;
  for (std::string line; std::getline(input, line);) lines.push_back(line);
  std::atomic<std::size_t> cursor{0};
  std::mutex guard;
  std::vector<std::thread> pool;
  for (int worker = 0; worker < std::stoi(argv[4]); ++worker)
    pool.emplace_back([&] {
      std::string output;
      for (std::size_t index = cursor++; index < lines.size(); index = cursor++) {
        Graph graph = decode(lines[index]);
        for (int a = 0; a < graph.order; ++a)
          for (int b = 0; b < a; ++b) {
            if (!graph.linked(a, b)) continue;
            graph.toggle(a, b);
            if (commonNeighbours(graph) && !hasIndependent(graph, graph.everything(), independence + 1) &&
                !colourable(graph, graph.everything(), chromatic - 1))
              output += encode(graph) + '\n';
            graph.toggle(a, b);
          }
      }
      const std::lock_guard lock(guard);
      std::cout << output;
    });
  for (std::thread& worker : pool) worker.join();
}
