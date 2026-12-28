#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

using Sums = unsigned __int128;

struct Search {
  int vertices;
  int wanted;
  bool all;
  uint64_t nodes = 0;
  std::vector<Sums> solutions;
  std::vector<int> members;

  static bool has(Sums set, int value) { return (set >> value) & 1; }

  bool extend(Sums chosen, uint64_t open, int missing) {
    if (missing == 0) return true;
    if (std::popcount(open) < missing) return false;
    while (std::popcount(open) >= missing) {
      int pick = -1;
      int fewest = 1000;
      for (uint64_t rest = open; rest; rest &= rest - 1) {
        const int vertex = std::countr_zero(rest);
        int degree = 0;
        for (uint64_t others = open; others; others &= others - 1) {
          const int other = std::countr_zero(others);
          if (other != vertex && has(chosen, vertex + other)) ++degree;
        }
        if (degree < fewest) {
          fewest = degree;
          pick = vertex;
        }
      }
      uint64_t next = open & ~(uint64_t{1} << pick);
      for (uint64_t others = next; others; others &= others - 1) {
        const int other = std::countr_zero(others);
        if (has(chosen, pick + other)) next &= ~(uint64_t{1} << other);
      }
      members.push_back(pick);
      if (extend(chosen, next, missing - 1)) return true;
      members.pop_back();
      if (fewest == 0) return false;
      open &= ~(uint64_t{1} << pick);
    }
    return false;
  }

  bool run(Sums chosen, Sums banned, int budget) {
    ++nodes;
    members.clear();
    const uint64_t everyone = ((uint64_t{1} << vertices) - 1) << 1;
    if (!extend(chosen, everyone, wanted)) {
      solutions.push_back(chosen);
      return !all;
    }
    if (budget == 0) return false;
    Sums choices = 0;
    for (size_t i = 0; i < members.size(); ++i)
      for (size_t j = 0; j < i; ++j) choices |= Sums{1} << (members[i] + members[j]);
    choices &= ~banned;
    for (int sum = 3; sum < 2 * vertices; ++sum) {
      if (!has(choices, sum)) continue;
      if (run(chosen | (Sums{1} << sum), banned, budget - 1)) return true;
      banned |= Sums{1} << sum;
    }
    return false;
  }
};

#ifndef HITTING_AS_LIBRARY
int main(int argc, char** argv) {
  const int s = std::atoi(argv[1]);
  const int lastVertices = std::atoi(argv[2]);
  const uint64_t nodeLimit = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : ~uint64_t{0};
  int budget = 0;
  std::printf("s=%d K:", s);
  for (int vertices = s + 1; vertices <= lastVertices; ++vertices) {
    uint64_t spent = 0;
    while (true) {
      Search search{vertices, s + 1, false};
      const bool found = search.run(0, 0, budget);
      spent += search.nodes;
      if (found) break;
      ++budget;
    }
    std::printf(" %d:%d", vertices, budget);
    std::fflush(stdout);
    if (spent > nodeLimit) break;
  }
  std::printf("\n");
}
#endif
