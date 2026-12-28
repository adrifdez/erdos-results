#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string>
#include <vector>
#include "cadical.hpp"

struct Lemma {
  int blocks;
  int minimum;
};

class Formula {
 public:
  Formula(CaDiCaL::Solver& solver, int blocks, int budget) : solver_(solver), top_(2 * blocks), budget_(budget) {}

  int removed(int value) const { return value; }

  void counters() {
    for (int value = 1; value <= top_; ++value) {
      for (int amount = 1; amount <= budget_ + 1; ++amount) {
        const int here = at_least(value, amount);
        if (value == 1) {
          if (amount > 1) {
            clause({-here});
          } else {
            clause({-here, removed(1)});
            clause({here, -removed(1)});
          }
          continue;
        }
        const int before = at_least(value - 1, amount);
        clause({-before, here});
        clause({-here, before, removed(value)});
        if (amount == 1) {
          clause({-removed(value), here});
          continue;
        }
        const int one_less = at_least(value - 1, amount - 1);
        clause({-removed(value), -one_less, here});
        clause({-here, before, one_less});
      }
    }
    clause({-at_least(top_, budget_ + 1)});
  }

  void window(int start, const Lemma& lemma) {
    const int end = start + 2 * lemma.blocks;
    for (int amount = 0; amount <= budget_ + 1; ++amount) {
      if (start == 0 && amount > 0) break;
      std::vector<int> literals;
      if (amount > 0) literals.push_back(-at_least(start, amount));
      if (amount + lemma.minimum <= budget_ + 1) literals.push_back(at_least(end, amount + lemma.minimum));
      clause(literals);
    }
  }

  void hit(const std::vector<int>& integers) {
    std::set<int> sums;
    for (std::size_t i = 0; i < integers.size(); ++i)
      for (std::size_t j = 0; j < i; ++j) sums.insert(integers[i] + integers[j]);
    clause(std::vector<int>(sums.begin(), sums.end()));
  }

 private:
  int at_least(int value, int amount) const { return top_ + (value - 1) * (budget_ + 1) + amount; }
  void clause(const std::vector<int>& literals) {
    for (const int literal : literals) solver_.add(literal);
    solver_.add(0);
  }

  CaDiCaL::Solver& solver_;
  int top_;
  int budget_;
};

class Finder {
 public:
  Finder(int terms, const std::vector<bool>& kept) : terms_(terms), kept_(kept), top_(static_cast<int>(kept.size()) - 1) {}

  std::vector<std::vector<int>> every_top_pair() {
    std::vector<std::vector<int>> found;
    for (int first = -top_; first <= top_; ++first)
      for (int second = std::max(first + 1, 1 - first); first + second <= top_; ++second) {
        if (!kept(first + second)) continue;
        std::vector<int> members{first, second};
        std::vector<int> candidates;
        for (int next = second + 1; next + second <= top_; ++next)
          if (kept(next + first) && kept(next + second)) candidates.push_back(next);
        if (extend(members, candidates)) found.push_back(members);
      }
    return found;
  }

 private:
  bool kept(int value) const { return value >= 1 && value <= top_ && kept_[value]; }

  bool extend(std::vector<int>& members, const std::vector<int>& candidates) {
    if (static_cast<int>(members.size()) == terms_) return true;
    if (members.size() + candidates.size() < static_cast<std::size_t>(terms_)) return false;
    for (std::size_t index = 0; index < candidates.size(); ++index) {
      std::vector<int> remaining;
      for (std::size_t later = index + 1; later < candidates.size(); ++later)
        if (kept(candidates[index] + candidates[later])) remaining.push_back(candidates[later]);
      members.push_back(candidates[index]);
      if (extend(members, remaining)) return true;
      members.pop_back();
    }
    return false;
  }

  int terms_;
  const std::vector<bool>& kept_;
  int top_;
};

std::size_t distinct_sums(const std::vector<int>& integers) {
  std::set<int> sums;
  for (std::size_t i = 0; i < integers.size(); ++i)
    for (std::size_t j = 0; j < i; ++j) sums.insert(integers[i] + integers[j]);
  return sums.size();
}

int main(int argc, char** argv) {
  if (argc < 5) {
    std::fprintf(stderr, "usage: cegar TERMS N BUDGET OUTPUT [BLOCKS:MINIMUM ...]\n");
    return 2;
  }
  const int terms = std::atoi(argv[1]);
  const int blocks = std::atoi(argv[2]);
  const int budget = std::atoi(argv[3]);
  const auto start = std::chrono::steady_clock::now();
  CaDiCaL::Solver solver;
  Formula formula(solver, blocks, budget);
  formula.counters();
  for (int index = 5; index < argc; ++index) {
    const std::string text = argv[index];
    const std::size_t colon = text.find(':');
    const Lemma lemma{std::stoi(text.substr(0, colon)), std::stoi(text.substr(colon + 1))};
    for (int first = 0; first + lemma.blocks <= blocks; ++first) formula.window(2 * first, lemma);
  }
  std::vector<std::vector<int>> used;
  constexpr std::size_t batch = 25;
  int rounds = 0;
  while (true) {
    ++rounds;
    const int status = solver.solve();
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    if (status == 20) {
      std::ofstream output(argv[4]);
      for (const auto& integers : used) {
        for (std::size_t index = 0; index < integers.size(); ++index) output << (index ? " " : "") << integers[index];
        output << '\n';
      }
      std::printf("UNSAT k=%d N=%d budget=%d rounds=%d tuples=%zu seconds=%.1f\n", terms, blocks, budget, rounds, used.size(), seconds);
      return 20;
    }
    if (status != 10) return 1;
    std::vector<bool> kept(2 * blocks + 1, false);
    for (int value = 1; value <= 2 * blocks; ++value) kept[value] = solver.val(formula.removed(value)) < 0;
    auto found = Finder(terms, kept).every_top_pair();
    if (found.empty()) {
      std::printf("SAT k=%d N=%d budget=%d rounds=%d seconds=%.1f removed", terms, blocks, budget, rounds, seconds);
      for (int value = 1; value <= 2 * blocks; ++value)
        if (!kept[value]) std::printf(" %d", value);
      std::printf("\n");
      return 10;
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return distinct_sums(a) < distinct_sums(b); });
    if (found.size() > batch) found.resize(batch);
    for (const auto& integers : found) {
      formula.hit(integers);
      used.push_back(integers);
    }
  }
}
