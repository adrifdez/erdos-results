#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#define main givenMain
#include "descending_body.inc"
#undef main

int main(int argc, char** argv) {
  const int s = std::stoi(argv[1]);
  const int vertices = std::stoi(argv[2]);
  const int budget = std::stoi(argv[3]);
  const int workers = std::stoi(argv[4]);
  std::ifstream log(argv[5]);
  const std::size_t parts = std::stoul(argv[6]);
  const std::size_t part = std::stoul(argv[7]);
  std::vector<int> need(kMaxVertices + 2, 0);
  std::string line;
  while (std::getline(log, line)) {
    int logged = 0;
    int size = 0;
    int k = 0;
    if (std::sscanf(line.c_str(), "SAT s=%d N=%d k=%d", &logged, &size, &k) == 3 && logged == s && size < vertices) need[size] = k;
  }
  for (int size = s + 1; size < vertices; ++size)
    if (need[size] == 0) return 3;
  const Instance instance(vertices, s, budget, need);
  std::vector<Wide> layer{0};
  int decided = instance.topSum() + 1;
  IndependentSetSearch shared(vertices, s);
  while (decided > 3 && !layer.empty() && layer.size() < 40000) {
    std::vector<Wide> below;
    --decided;
    for (const Wide chosen : layer)
      for (const Wide option : {chosen | (Wide{1} << decided), chosen})
        if (instance.survives(option, decided, shared)) below.push_back(option);
    layer.swap(below);
  }
  std::atomic<std::size_t> cursor{part};
  std::atomic<bool> finished{false};
  std::atomic<std::uint64_t> visited{0};
  std::atomic<bool> solved{false};
  std::vector<std::thread> pool;
  for (int worker = 0; worker < workers; ++worker)
    pool.emplace_back([&] {
      IndependentSetSearch search(vertices, s);
      Result mine;
      for (std::size_t index = cursor.fetch_add(parts); index < layer.size() && !finished; index = cursor.fetch_add(parts))
        explore(instance, layer[index], decided, search, finished, mine);
      visited += mine.visited;
      if (mine.solution) solved = true;
    });
  for (std::thread& worker : pool) worker.join();
  std::cout << (solved ? "SAT" : "UNSAT") << " s=" << s << " N=" << vertices << " k=" << budget << " part=" << part << "/" << parts
            << " layer=" << layer.size() << " nodes=" << visited << std::endl;
}
