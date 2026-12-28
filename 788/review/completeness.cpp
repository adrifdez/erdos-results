#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <omp.h>
#include <cstdio>
#include <map>
#include <vector>
#define HITTING_AS_LIBRARY
#include "hitting.cpp"
namespace ascending {
#define main ascendingMain
#include "windows_body.inc"
#undef main
}
namespace falling {
#define main fallingMain
#include "descending_body.inc"
#undef main
}

int main(int argc, char** argv) {
  const int s = std::atoi(argv[1]);
  const int lastVertices = std::atoi(argv[2]);
  const int slack = std::atoi(argv[3]);
  std::vector<int> need(70, 0);
  int budget = 0;
  for (int vertices = s + 1; vertices <= lastVertices; ++vertices) {
    while (true) {
      Search search{vertices, s + 1, false};
      if (search.run(0, 0, budget)) break;
      ++budget;
    }
    for (int extra = 0; extra <= slack; ++extra) {
      const int allowed = budget + extra;
      Search search{vertices, s + 1, true};
      search.run(0, 0, allowed);
      uint64_t upward = 0;
      uint64_t downward = 0;
      uint64_t lost = 0;
      std::vector<int> minimum(need.begin(), need.begin() + vertices + 2);
      const ascending::Problem problem{vertices, s, allowed, &minimum};
      const falling::Instance instance(vertices, s, allowed, need);
      falling::IndependentSetSearch memory(vertices, s);
      for (const Sums solution : search.solutions) {
        int low = 0;
        int high = 0;
        for (int sum = 3; sum < 2 * vertices; ++sum)
          if (solution >> sum & 1) (sum <= vertices ? low : high) += sum != vertices + 1;
        if (low <= high) {
          ++upward;
          for (int vertex = 2; vertex <= vertices; ++vertex)
            if (!ascending::admissible(problem, solution & ascending::sumsUpTo(2 * vertex - 1), vertex)) {
              ++lost;
              break;
            }
        }
        if (high <= low) {
          ++downward;
          for (int sum = 2 * vertices - 1; sum >= 3; --sum)
            if (!instance.survives(solution >> sum << sum, sum, memory)) {
              ++lost;
              break;
            }
        }
      }
      std::printf("s=%d N=%d K=%d allowed=%d solutions=%zu up=%llu down=%llu lost=%llu\n", s, vertices, budget, allowed,
                  search.solutions.size(), (unsigned long long)upward, (unsigned long long)downward, (unsigned long long)lost);
      std::fflush(stdout);
    }
    need[vertices] = budget;
  }
}
