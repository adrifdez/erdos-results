#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using Set = std::uint64_t;

constexpr Set single(int value) { return Set{1} << value; }

struct Enumerator {
  int terms;
  int top;
  std::vector<int> members;
  std::vector<Set> masks;

  void extend(Set sums) {
    if (static_cast<int>(members.size()) == terms) {
      masks.push_back(sums);
      return;
    }
    for (int next = members.empty() ? -top : members.back() + 1; next <= 2 * top; ++next) {
      Set grown = sums;
      bool inside = true;
      for (const int other : members) {
        const int total = other + next;
        if (total < 1 || total > top) {
          inside = false;
          break;
        }
        grown |= single(total);
      }
      if (!inside) continue;
      members.push_back(next);
      extend(grown);
      members.pop_back();
    }
  }
};

std::vector<Set> all_configurations(int terms, int top) {
  Enumerator enumerator{terms, top, {}, {}};
  enumerator.extend(0);
  auto masks = std::move(enumerator.masks);
  std::sort(masks.begin(), masks.end(), [](Set a, Set b) {
    const int left = std::popcount(a), right = std::popcount(b);
    return left != right ? left < right : a < b;
  });
  masks.erase(std::unique(masks.begin(), masks.end()), masks.end());
  return masks;
}

std::vector<Set> drop_supersets(const std::vector<Set>& masks, std::size_t probes) {
  std::vector<Set> kept;
  for (const Set mask : masks) {
    bool redundant = false;
    const std::size_t limit = std::min(probes, kept.size());
    for (std::size_t index = 0; index < limit && !redundant; ++index) redundant = (kept[index] & mask) == kept[index];
    if (!redundant) kept.push_back(mask);
  }
  return kept;
}

class HittingSet {
 public:
  HittingSet(int blocks, int budget, std::vector<int> window) : blocks_(blocks), budget_(budget), window_(std::move(window)) {}

  std::uint64_t nodes = 0;
  Set answer = 0;

  bool solve(const std::vector<Set>& alive, Set removed, Set fixed) {
    ++nodes;
    const int spent = std::popcount(removed);
    if (spent > budget_) return false;
    if (alive.empty()) {
      answer = removed;
      return true;
    }
    if (spent == budget_) return false;
    if (!window_.empty() && window_bound(removed) > budget_) return false;
    Set chosen = 0;
    int fewest = 65;
    for (const Set mask : alive) {
      const int open = std::popcount(mask & ~fixed);
      if (open < fewest) {
        fewest = open;
        chosen = mask;
        if (open <= 1) break;
      }
    }
    if (fewest == 0) return false;
    if (fewest > 1 && spent + packing(alive, fixed, chosen) > budget_) return false;
    std::vector<std::pair<int, int>> order;
    for (Set rest = chosen & ~fixed; rest; rest &= rest - 1) {
      const int value = std::countr_zero(rest);
      int hits = 0;
      for (const Set mask : alive) hits += mask >> value & 1;
      order.emplace_back(-hits, value);
    }
    std::sort(order.begin(), order.end());
    for (const auto& [score, value] : order) {
      std::vector<Set> remaining;
      remaining.reserve(alive.size() + score);
      for (const Set mask : alive)
        if (!(mask >> value & 1)) remaining.push_back(mask);
      if (solve(remaining, removed | single(value), fixed)) return true;
      fixed |= single(value);
    }
    return false;
  }

 private:
  int packing(const std::vector<Set>& alive, Set fixed, Set first) const {
    Set used = first & ~fixed;
    int count = 1;
    for (const Set mask : alive) {
      const Set open = mask & ~fixed;
      if (open & used) continue;
      used |= open;
      ++count;
    }
    return count;
  }

  int window_bound(Set removed) const {
    int best[33] = {0};
    for (int end = 1; end <= blocks_; ++end) {
      best[end] = 0;
      for (int start = 0; start < end; ++start) {
        const Set range = (single(2 * end + 1) - 1) & ~(single(2 * start + 1) - 1);
        const int known = end - start < static_cast<int>(window_.size()) ? window_[end - start] : 0;
        best[end] = std::max(best[end], best[start] + std::max(known, std::popcount(removed & range)));
      }
    }
    return best[blocks_];
  }

  int blocks_;
  int budget_;
  std::vector<int> window_;
};

int main(int argc, char** argv) {
  if (argc < 5) {
    std::fprintf(stderr, "usage: hitting TERMS FIRST LAST MODE(plain|window|odd) [r(0) r(1) ...]\n");
    return 2;
  }
  const int terms = std::atoi(argv[1]);
  const int first = std::atoi(argv[2]);
  const int last = std::atoi(argv[3]);
  const bool windowed = std::string(argv[4]) == "window";
  const bool odd_kept = std::string(argv[4]) == "odd";
  std::vector<int> omitted;
  for (int index = 5; index < argc; ++index) omitted.push_back(std::atoi(argv[index]));
  if (omitted.empty()) omitted.push_back(0);
  if (windowed && static_cast<int>(omitted.size()) != first) {
    std::fprintf(stderr, "window mode needs r(0) to r(FIRST-1)\n");
    return 2;
  }
  for (int blocks = first; blocks <= last; ++blocks) {
    const auto start = std::chrono::steady_clock::now();
    const auto every = all_configurations(terms, 2 * blocks);
    const auto minimal = drop_supersets(every, 20000);
    int budget = omitted.back();
    std::uint64_t refuted = 0;
    while (true) {
      HittingSet search(blocks, budget, windowed ? omitted : std::vector<int>{});
      const bool feasible = search.solve(minimal, 0, odd_kept ? 0x5555555555555555ull << 1 & (single(2 * blocks + 1) - 1) : 0);
      const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
      if (feasible) {
        std::printf("k=%d N=%d r=%d g=%d mode=%s configurations=%zu minimal=%zu refuted_nodes=%llu found_nodes=%llu seconds=%.1f removed", terms, blocks, budget,
                    blocks - budget + 1, argv[4], every.size(), minimal.size(), static_cast<unsigned long long>(refuted), static_cast<unsigned long long>(search.nodes), seconds);
        for (Set rest = search.answer; rest; rest &= rest - 1) std::printf(" %d", std::countr_zero(rest));
        std::printf("\n");
        std::fflush(stdout);
        break;
      }
      refuted = search.nodes;
      std::printf("refuted k=%d N=%d r=%d mode=%s nodes=%llu seconds=%.1f\n", terms, blocks, budget, argv[4], static_cast<unsigned long long>(refuted), seconds);
      std::fflush(stdout);
      ++budget;
    }
    omitted.push_back(budget);
  }
}
