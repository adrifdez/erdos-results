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
  const int largest = std::stoi(argv[2]);
  const int limit = std::stoi(argv[3]);
  const int workers = std::stoi(argv[4]);
  std::ifstream log(argv[5]);
  std::vector<int> need(kMaxVertices + 2, 0);
  int vertices = s + 1;
  int budget = 0;
  std::string line;
  while (std::getline(log, line)) {
    char verdict[16];
    int logged = 0;
    int size = 0;
    int k = 0;
    if (std::sscanf(line.c_str(), "%15s s=%d N=%d k=%d", verdict, &logged, &size, &k) != 4 || logged != s) continue;
    if (size != vertices || k != budget) return 3;
    if (verdict[0] == 'S') {
      need[vertices] = budget;
      ++vertices;
    } else {
      ++budget;
    }
  }
  for (; vertices <= largest; ++vertices) {
    for (;;) {
      if (s + budget > limit) {
        std::cout << "EXCEEDS s=" << s << " N=" << vertices << " K>=" << budget << std::endl;
        return 0;
      }
      const auto begin = std::chrono::steady_clock::now();
      const Instance instance(vertices, s, budget, need);
      const Result result = decide(instance, workers);
      const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - begin;
      std::cout << (result.solution ? "SAT" : "UNSAT") << " s=" << s << " N=" << vertices << " k=" << budget
                << " nodes=" << result.visited << " seconds=" << elapsed.count()
                << " T=" << listing(result.solution.value_or(0)) << std::endl;
      if (result.solution) break;
      ++budget;
    }
    need[vertices] = budget;
  }
}
