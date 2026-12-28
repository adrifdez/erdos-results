#include <algorithm>
#include <atomic>
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using Mask = std::uint64_t;

struct Problem {
  int terms;
  int blocks;
  int top;
  int target;
  std::vector<int> maxima;
};

constexpr Mask bit(int position) { return Mask{1} << position; }

Mask shifted(Mask chosen, int amount) {
  if (amount >= 64 || amount <= -64) return 0;
  return amount >= 0 ? chosen << amount : chosen >> -amount;
}

struct State {
  Mask chosen = 0;
  Mask forbidden = 0;
  int count = 0;
};

class Searcher {
 public:
  explicit Searcher(const Problem& problem) : problem_(problem), offset_(problem.blocks) {}

  std::uint64_t nodes = 0;

  Mask partners(Mask chosen, int integer) const { return shifted(chosen, offset_ - integer); }

  bool has_clique(Mask chosen, Mask candidates, int size) const {
    if (size == 0) return true;
    while (std::popcount(candidates) >= size) {
      const int highest = 63 - std::countl_zero(candidates);
      candidates ^= bit(highest);
      if (has_clique(chosen, candidates & partners(chosen, highest - offset_), size - 1)) return true;
    }
    return false;
  }

  void include(State& state, int value) const {
    state.chosen |= bit(value);
    ++state.count;
    const int others = problem_.terms - 3;
    for (int largest = value / 2 + 1; value - largest >= others; ++largest) {
      const int third = value - largest;
      const Mask below_third = bit(third + offset_) - 1;
      const Mask base = partners(state.chosen, largest) & partners(state.chosen, third) & below_third;
      if (std::popcount(base) < others) continue;
      const int limit = std::min(largest - 1, problem_.top - largest);
      for (int second = third + 1; second <= limit; ++second) {
        if (state.forbidden & bit(second + largest)) continue;
        if (!(state.chosen & bit(second + third))) continue;
        if (has_clique(state.chosen, base & partners(state.chosen, second), others))
          state.forbidden |= bit(second + largest);
      }
    }
  }

  bool can_reach_target(const State& state, int next) const {
    const Mask available = ~state.forbidden & ~(bit(next) - 1);
    for (int split = next / 2; split <= problem_.blocks; ++split) {
      const Mask prefix = bit(2 * split + 1) - 1;
      const int bound = state.count + std::popcount(available & prefix) + problem_.maxima[problem_.blocks - split];
      if (bound < problem_.target) return false;
    }
    return true;
  }

  template <typename Visit>
  void explore(const State& state, int next, int stop, Visit&& visit) {
    ++nodes;
    if (!can_reach_target(state, next)) return;
    if (next > stop) {
      visit(state);
      return;
    }
    if (!(state.forbidden & bit(next))) {
      State extended = state;
      include(extended, next);
      explore(extended, next + 1, stop, visit);
    }
    explore(state, next + 1, stop, visit);
  }

 private:
  const Problem& problem_;
  int offset_;
};

int main(int argc, char** argv) {
  if (argc != 5) {
    std::fprintf(stderr, "usage: search TERMS LAST_N THREADS TABLE_FILE\n");
    return 2;
  }
  const int terms = std::atoi(argv[1]);
  const int last = std::atoi(argv[2]);
  const int threads = std::atoi(argv[3]);
  if (terms < 5 || last > 31 || threads < 1) {
    std::fprintf(stderr, "need TERMS >= 5, LAST_N <= 31 and THREADS >= 1\n");
    return 2;
  }
  std::vector<int> maxima{0};
  std::vector<Mask> witnesses{0};
  if (std::ifstream known(argv[4]); known) {
    int known_terms, blocks, size, excess;
    Mask witness;
    std::uint64_t refuted;
    double seconds;
    for (std::string line; std::getline(known, line);) {
      std::istringstream fields(line);
      const bool complete = static_cast<bool>(fields >> known_terms >> blocks >> size >> excess >> witness >> refuted >> seconds);
      if (!complete || known.eof() || known_terms != terms || blocks != static_cast<int>(maxima.size()) ||
          excess != size + 1 - blocks || std::popcount(witness) != size) {
        std::fprintf(stderr, "unexpected line %zu in %s\n", maxima.size(), argv[4]);
        return 1;
      }
      maxima.push_back(size);
      witnesses.push_back(witness);
    }
  }
  std::ofstream output(argv[4], std::ios::app);
  for (int blocks = static_cast<int>(maxima.size()); blocks <= last; ++blocks) {
    const auto start = std::chrono::steady_clock::now();
    int size = maxima[blocks - 1];
    Mask witness = witnesses[blocks - 1];
    std::uint64_t refutation_nodes = 0;
    maxima.push_back(size + 2);
    while (size < maxima[blocks - 1] + 2) {
      maxima[blocks] = maxima[blocks - 1] + 2;
      const Problem problem{terms, blocks, 2 * blocks, size + 1, maxima};
      std::vector<State> tasks;
      const int depth = std::min(2 * blocks, 14);
      Searcher(problem).explore(State{}, 1, depth, [&](const State& state) { tasks.push_back(state); });
      std::atomic<std::size_t> cursor{0};
      std::atomic<std::uint64_t> nodes{0};
      std::atomic<bool> found{false};
      Mask solution = 0;
      std::mutex guard;
      std::vector<std::thread> pool;
      for (int index = 0; index < threads; ++index)
        pool.emplace_back([&] {
          Searcher searcher(problem);
          while (!found) {
            const std::size_t task = cursor++;
            if (task >= tasks.size()) break;
            searcher.explore(tasks[task], depth + 1, 2 * blocks, [&](const State& state) {
              if (found.exchange(true)) return;
              const std::lock_guard<std::mutex> lock(guard);
              solution = state.chosen;
            });
          }
          nodes += searcher.nodes;
        });
      for (auto& worker : pool) worker.join();
      if (!found) {
        refutation_nodes = nodes;
        break;
      }
      size = std::popcount(solution);
      witness = solution;
    }
    maxima[blocks] = size;
    witnesses.push_back(witness);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    output << terms << ' ' << blocks << ' ' << size << ' ' << size + 1 - blocks << ' ' << witness << ' '
           << refutation_nodes << ' ' << seconds << std::endl;
    std::printf("k=%d N=%d max=%d g=%d nodes=%llu seconds=%.2f\n", terms, blocks, size, size + 1 - blocks,
                static_cast<unsigned long long>(refutation_nodes), seconds);
    std::fflush(stdout);
  }
}
