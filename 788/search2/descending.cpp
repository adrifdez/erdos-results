#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using Wide = unsigned __int128;
using Row = std::uint64_t;

constexpr int kMaxVertices = 62;
constexpr std::size_t kPatternLimit = 96;

inline int bits(Wide value) {
  return __builtin_popcountll(static_cast<Row>(value)) + __builtin_popcountll(static_cast<Row>(value >> 64));
}

inline bool holds(Wide set, int position) { return static_cast<bool>((set >> position) & 1); }

struct Pattern {
  Wide relativeSums;
  int span;
};

class IndependentSetSearch {
 public:
  IndependentSetSearch(int vertices, int independence) : vertices_(vertices), independence_(independence) {}

  bool existsStartingAt(Wide chosen, int start) {
    const Wide relative = chosen >> (2 * start);
    for (std::size_t index = 0; index < patterns_.size(); ++index) {
      if (start + patterns_[index].span > vertices_) continue;
      if (relative & patterns_[index].relativeSums) continue;
      if (index) std::swap(patterns_[index], patterns_[index / 2]);
      return true;
    }
    const int size = vertices_ - start;
    for (int offset = 1; offset <= size; ++offset) {
      Row row = 0;
      for (int other = 1; other <= size; ++other)
        if (other != offset && holds(relative, offset + other)) row |= Row{1} << other;
      adjacency_[offset] = row;
    }
    Row open = 0;
    for (int offset = 1; offset <= size; ++offset)
      if (!holds(relative, offset)) open |= Row{1} << offset;
    picked_.assign(1, 0);
    if (!grow(open, independence_)) return false;
    remember();
    return true;
  }

 private:
  bool grow(Row open, int missing) {
    if (missing == 0) return true;
    if (__builtin_popcountll(open) < missing) return false;
    if (matchingBound(open) < missing) return false;
    int pivot = 0;
    int smallest = 100;
    for (Row rest = open; rest; rest &= rest - 1) {
      const int offset = __builtin_ctzll(rest);
      const int degree = __builtin_popcountll(adjacency_[offset] & open);
      if (degree >= smallest) continue;
      smallest = degree;
      pivot = offset;
      if (degree == 0) break;
    }
    Row options = (adjacency_[pivot] & open) | (Row{1} << pivot);
    int offset = pivot;
    while (options) {
      picked_.push_back(offset);
      if (grow(open & ~adjacency_[offset] & ~(Row{1} << offset), missing - 1)) return true;
      picked_.pop_back();
      open &= ~(Row{1} << offset);
      options &= ~(Row{1} << offset);
      if (options) offset = __builtin_ctzll(options);
    }
    return false;
  }

  int matchingBound(Row open) const {
    int bound = 0;
    while (open) {
      const int offset = __builtin_ctzll(open);
      open &= open - 1;
      const Row partners = adjacency_[offset] & open;
      if (partners) open &= ~(partners & -partners);
      ++bound;
    }
    return bound;
  }

  void remember() {
    Pattern pattern{0, *std::max_element(picked_.begin(), picked_.end())};
    for (std::size_t i = 0; i < picked_.size(); ++i)
      for (std::size_t j = 0; j < i; ++j) pattern.relativeSums |= Wide{1} << (picked_[i] + picked_[j]);
    if (patterns_.size() < kPatternLimit) {
      patterns_.push_back(pattern);
      return;
    }
    replaced_ = (replaced_ + 1) % (kPatternLimit / 2);
    patterns_[kPatternLimit / 2 + replaced_] = pattern;
  }

  int vertices_;
  int independence_;
  std::array<Row, 64> adjacency_{};
  std::vector<int> picked_;
  std::vector<Pattern> patterns_;
  std::size_t replaced_ = 0;
};

class Instance {
 public:
  Instance(int vertices, int independence, int budget, const std::vector<int>& need)
      : vertices_(vertices), independence_(independence), budget_(budget), need_(need) {
    for (int next = 0; next <= 2 * vertices; ++next)
      for (int last = 1; last <= vertices; ++last) {
        int best = 0;
        for (int first = 1; first <= last && 2 * first < next; ++first) {
          const int length = last - first + 1;
          if (length < vertices) best = std::max(best, need_[first] + need_[length]);
        }
        outstanding_[next][last] = best;
      }
  }

  int topSum() const { return 2 * vertices_ - 1; }
  int vertices() const { return vertices_; }
  int independence() const { return independence_; }

  bool survives(Wide chosen, int decided, IndependentSetSearch& search) const {
    const int used = bits(chosen);
    if (used > budget_) return false;
    const int centre = vertices_ + 1;
    const int high = bits(chosen >> (centre + 1));
    if (2 * high + (decided <= centre && holds(chosen, centre) ? 1 : 0) > budget_) return false;
    const int spare = budget_ - used;
    for (int last = (decided + 1) / 2; last <= vertices_; ++last) {
      if (last < 1) continue;
      const int inside = used - bits(chosen >> (2 * last));
      if (outstanding_[decided][last] - inside > spare) return false;
    }
    if (decided % 2 == 0) return true;
    const int first = (decided - 1) / 2;
    for (int last = first + 1; last <= vertices_; ++last) {
      const int length = last - first + 1;
      if (length < vertices_ && used - bits(chosen >> (2 * last)) < need_[length]) return false;
    }
    return !search.existsStartingAt(chosen, first);
  }

 private:
  int vertices_;
  int independence_;
  int budget_;
  std::vector<int> need_;
  std::array<std::array<int, kMaxVertices + 1>, 2 * kMaxVertices + 1> outstanding_{};
};

struct Result {
  std::optional<Wide> solution;
  std::uint64_t visited = 0;
};

void explore(const Instance& instance, Wide chosen, int decided, IndependentSetSearch& search,
             std::atomic<bool>& finished, Result& result) {
  if (finished.load(std::memory_order_relaxed)) return;
  ++result.visited;
  if (decided == 3) {
    result.solution = chosen;
    finished = true;
    return;
  }
  const int sum = decided - 1;
  for (const Wide option : {chosen | (Wide{1} << sum), chosen})
    if (instance.survives(option, sum, search)) explore(instance, option, sum, search, finished, result);
}

Result decide(const Instance& instance, int workers) {
  std::vector<Wide> layer{0};
  int decided = instance.topSum() + 1;
  Result total;
  IndependentSetSearch shared(instance.vertices(), instance.independence());
  while (decided > 3 && !layer.empty() && layer.size() < 40000) {
    std::vector<Wide> below;
    --decided;
    for (const Wide chosen : layer)
      for (const Wide option : {chosen | (Wide{1} << decided), chosen})
        if (instance.survives(option, decided, shared)) below.push_back(option);
    total.visited += below.size();
    layer.swap(below);
  }
  std::atomic<std::size_t> cursor{0};
  std::atomic<bool> finished{false};
  std::mutex guard;
  std::vector<std::thread> pool;
  for (int worker = 0; worker < workers; ++worker)
    pool.emplace_back([&] {
      IndependentSetSearch search(instance.vertices(), instance.independence());
      Result mine;
      for (std::size_t index = cursor++; index < layer.size() && !finished; index = cursor++)
        explore(instance, layer[index], decided, search, finished, mine);
      const std::lock_guard lock(guard);
      total.visited += mine.visited;
      if (mine.solution) total.solution = mine.solution;
    });
  for (std::thread& worker : pool) worker.join();
  return total;
}

std::string listing(Wide chosen) {
  std::ostringstream text;
  const char* separator = "";
  for (int sum = 3; sum < 2 * kMaxVertices; ++sum)
    if (holds(chosen, sum)) {
      text << separator << sum;
      separator = ",";
    }
  return text.str();
}

void report(const Result& result, int independence, int vertices, int budget, double seconds) {
  std::cout << (result.solution ? "SAT" : "UNSAT") << " s=" << independence << " N=" << vertices << " k=" << budget
            << " nodes=" << result.visited << " seconds=" << seconds << " T=" << listing(result.solution.value_or(0))
            << std::endl;
}

Result timedStep(int independence, int vertices, int budget, const std::vector<int>& need, int workers) {
  const auto begin = std::chrono::steady_clock::now();
  const Instance instance(vertices, independence, budget, need);
  const Result result = decide(instance, workers);
  const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - begin;
  report(result, independence, vertices, budget, elapsed.count());
  return result;
}

std::vector<int> boundsProvedIn(const std::string& log, int independence) {
  std::vector<int> need(kMaxVertices + 2, 0);
  std::ifstream input(log);
  for (std::string line; std::getline(input, line);) {
    int s = 0;
    int vertices = 0;
    int budget = 0;
    if (std::sscanf(line.c_str(), "UNSAT s=%d N=%d k=%d", &s, &vertices, &budget) != 3) continue;
    if (s == independence && vertices <= kMaxVertices) need[vertices] = std::max(need[vertices], budget + 1);
  }
  for (std::size_t vertices = 1; vertices < need.size(); ++vertices)
    need[vertices] = std::max(need[vertices], need[vertices - 1]);
  return need;
}

int main(int argc, char** argv) {
  if (argc != 5 && argc != 6) {
    std::cerr << "usage: descending <independence> <maxVertices> <valueLimit> <threads> [log with proved steps]\n";
    return 2;
  }
  const int independence = std::stoi(argv[1]);
  const int largest = std::min(std::stoi(argv[2]), kMaxVertices);
  const int limit = std::stoi(argv[3]);
  const int workers = std::stoi(argv[4]);
  if (argc == 6) {
    timedStep(independence, largest, limit - independence, boundsProvedIn(argv[5], independence), workers);
    return 0;
  }
  std::vector<int> need(kMaxVertices + 2, 0);
  int budget = 0;
  for (int vertices = independence + 1; vertices <= largest; ++vertices) {
    for (;;) {
      if (independence + budget > limit) {
        std::cout << "EXCEEDS s=" << independence << " N=" << vertices << " K>=" << budget << std::endl;
        return 0;
      }
      const Result result = timedStep(independence, vertices, budget, need, workers);
      if (result.solution) break;
      ++budget;
    }
    need[vertices] = budget;
  }
  std::cout << "REACHED s=" << independence << " N=" << largest << " K=" << budget << std::endl;
}
