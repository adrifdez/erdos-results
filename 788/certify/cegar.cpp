#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <random>
#include <set>
#include <string>
#include <vector>
#include "cadical.hpp"

struct Lemma {
  int length;
  int minimum;
};

struct Encoder {
  CaDiCaL::Solver& solver;
  int vertices;
  int budget;
  int firstSum = 3;
  int lastSum = 2 * vertices - 1;

  int chosen(int sum) const { return sum - firstSum + 1; }
  int atLeast(int sum, int amount) const {
    return (lastSum - firstSum + 1) + (sum - firstSum) * (budget + 1) + amount;
  }
  void clause(std::initializer_list<int> literals) {
    for (const int literal : literals) solver.add(literal);
    solver.add(0);
  }
  void counters() {
    for (int sum = firstSum; sum <= lastSum; ++sum) {
      for (int amount = 1; amount <= budget + 1; ++amount) {
        const int here = atLeast(sum, amount);
        const bool first = sum == firstSum;
        if (first && amount > 1) {
          clause({-here});
          continue;
        }
        if (first) {
          clause({-here, chosen(sum)});
          clause({here, -chosen(sum)});
          continue;
        }
        const int before = atLeast(sum - 1, amount);
        clause({-before, here});
        clause({-here, before, chosen(sum)});
        if (amount == 1) {
          clause({-chosen(sum), here});
        } else {
          const int oneLess = atLeast(sum - 1, amount - 1);
          clause({-chosen(sum), -oneLess, here});
          clause({-here, before, oneLess});
        }
      }
    }
    clause({-atLeast(lastSum, budget + 1)});
  }
  void window(int firstVertex, const Lemma& lemma) {
    const int lastVertex = firstVertex + lemma.length - 1;
    const int before = 2 * firstVertex;
    const int upTo = 2 * lastVertex - 1;
    for (int amount = 0; amount <= budget + 1; ++amount) {
      if (before < firstSum && amount > 0) break;
      const int needed = amount + lemma.minimum;
      const int tail = needed <= budget ? atLeast(upTo, needed) : 0;
      if (amount == 0) {
        clause({tail});
      } else if (tail) {
        clause({-atLeast(before, amount), tail});
      } else {
        clause({-atLeast(before, amount)});
      }
    }
  }
  void reflection() { clause({-atLeast(vertices, budget / 2 + 1)}); }
  void independentSet(const std::vector<int>& members) {
    std::set<int> sums;
    for (size_t i = 0; i < members.size(); ++i)
      for (size_t j = 0; j < i; ++j) sums.insert(members[i] + members[j]);
    for (const int sum : sums) solver.add(chosen(sum));
    solver.add(0);
  }
};

struct Finder {
  int vertices;
  int target;
  std::vector<uint64_t> conflicts;
  std::vector<int> order;
  std::vector<int> best;

  bool extend(uint64_t candidates, std::vector<int>& members) {
    if (static_cast<int>(members.size()) == target) {
      best = members;
      return true;
    }
    if (static_cast<int>(members.size()) + std::popcount(candidates) < target) return false;
    int pick = -1;
    int fewest = 99;
    for (const int vertex : order) {
      if (!((candidates >> vertex) & 1)) continue;
      const int clashes = std::popcount(conflicts[vertex] & candidates);
      if (clashes < fewest) {
        fewest = clashes;
        pick = vertex;
      }
    }
    std::vector<int> options{pick};
    for (const int vertex : order)
      if ((candidates & conflicts[pick]) >> vertex & 1) options.push_back(vertex);
    for (const int vertex : options) {
      members.push_back(vertex);
      if (extend(candidates & ~conflicts[vertex] & ~(uint64_t{1} << vertex), members)) return true;
      members.pop_back();
      candidates &= ~(uint64_t{1} << vertex);
    }
    return false;
  }
};

int sumCount(const std::vector<int>& members) {
  std::set<int> sums;
  for (size_t i = 0; i < members.size(); ++i)
    for (size_t j = 0; j < i; ++j) sums.insert(members[i] + members[j]);
  return static_cast<int>(sums.size());
}

int main(int argc, char** argv) {
  if (argc < 5) {
    std::fprintf(stderr, "usage: cegar <independence> <vertices> <budget> <output> [length:minimum ...]\n");
    return 2;
  }
  const int independence = std::atoi(argv[1]);
  const int vertices = std::atoi(argv[2]);
  const int budget = std::atoi(argv[3]);
  std::vector<Lemma> lemmas;
  for (int index = 5; index < argc; ++index) {
    const std::string text = argv[index];
    const size_t colon = text.find(':');
    lemmas.push_back({std::stoi(text.substr(0, colon)), std::stoi(text.substr(colon + 1))});
  }
  CaDiCaL::Solver solver;
  Encoder encoder{solver, vertices, budget};
  encoder.counters();
  encoder.reflection();
  for (const Lemma& lemma : lemmas)
    for (int first = 1; first + lemma.length - 1 <= vertices; ++first) encoder.window(first, lemma);

  std::mt19937 random(788);
  std::set<std::vector<int>> collected;
  const auto start = std::chrono::steady_clock::now();
  int rounds = 0;
  while (true) {
    ++rounds;
    if (solver.solve() == 20) break;
    std::vector<int> sums;
    for (int sum = 3; sum <= 2 * vertices - 1; ++sum)
      if (solver.val(encoder.chosen(sum)) > 0) sums.push_back(sum);
    Finder finder{vertices, independence + 1, std::vector<uint64_t>(vertices + 1, 0), {}, {}};
    for (int vertex = 1; vertex <= vertices; ++vertex) finder.order.push_back(vertex);
    for (const int sum : sums)
      for (int vertex = 1; vertex <= vertices; ++vertex) {
        const int partner = sum - vertex;
        if (partner >= 1 && partner <= vertices && partner != vertex) finder.conflicts[vertex] |= uint64_t{1} << partner;
      }
    const uint64_t everyone = ((uint64_t{1} << vertices) - 1) << 1;
    std::vector<std::vector<int>> found;
    for (int attempt = 0; attempt < 12; ++attempt) {
      if (attempt) std::shuffle(finder.order.begin(), finder.order.end(), random);
      std::vector<int> members;
      if (!finder.extend(everyone, members)) break;
      std::sort(finder.best.begin(), finder.best.end());
      found.push_back(finder.best);
    }
    if (found.empty()) {
      std::printf("SAT s=%d N=%d k=%d T=", independence, vertices, budget);
      for (size_t index = 0; index < sums.size(); ++index) std::printf("%s%d", index ? "," : "", sums[index]);
      std::printf("\n");
      return 10;
    }
    std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return sumCount(a) < sumCount(b); });
    if (found.size() > 4) found.resize(4);
    for (const auto& members : found) {
      const int span = members.back() - members.front();
      for (int first = 1; first + span <= vertices; ++first) {
        std::vector<int> shifted;
        std::vector<int> mirrored;
        for (const int vertex : members) shifted.push_back(vertex - members.front() + first);
        for (auto it = members.rbegin(); it != members.rend(); ++it) mirrored.push_back(members.back() - *it + first);
        for (const auto& image : {shifted, mirrored})
          if (collected.insert(image).second) encoder.independentSet(image);
      }
    }
  }
  std::ofstream output(argv[4]);
  for (const auto& members : collected) {
    for (size_t index = 0; index < members.size(); ++index) output << (index ? " " : "") << members[index];
    output << "\n";
  }
  const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
  std::printf("UNSAT s=%d N=%d k=%d rounds=%d sets=%zu seconds=%.2f\n", independence, vertices, budget, rounds,
              collected.size(), seconds);
}
