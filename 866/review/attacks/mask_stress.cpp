#define main search_main
#include "search.cpp"
#undef main
#include <functional>
#include <random>
#include <set>

std::set<int> naive_forbidden(const std::set<int>& chosen, int terms, int top) {
  std::set<int> result;
  std::vector<int> members;
  std::function<void()> grow = [&] {
    const int size = static_cast<int>(members.size());
    if (size == terms - 1) {
      for (int last = members.back() + 1; last + members.back() <= top; ++last) {
        bool fits = true;
        for (int index = 0; index + 1 < size && fits; ++index) fits = chosen.count(last + members[index]) > 0;
        if (fits) result.insert(last + members.back());
      }
      return;
    }
    for (int next = members.empty() ? -2 * top : members.back() + 1; next <= 2 * top; ++next) {
      bool fits = true;
      for (const int other : members) fits = fits && chosen.count(other + next) > 0;
      if (!fits) continue;
      members.push_back(next);
      grow();
      members.pop_back();
    }
  };
  grow();
  return result;
}

int main(int argc, char** argv) {
  const int rounds = argc > 1 ? std::atoi(argv[1]) : 10;
  std::mt19937 random(866);
  long compared = 0, wrong = 0, marked = 0;
  for (const int blocks : {12, 18, 23, 28, 31})
    for (const int terms : {5, 6, 7, 8, 10})
      for (int round = 0; round < rounds; ++round) {
        const Problem problem{terms, blocks, 2 * blocks, 0, std::vector<int>(blocks + 1, 2 * blocks)};
        Searcher searcher(problem);
        State state;
        std::set<int> chosen;
        const double density = 0.5 + 0.45 * (round % 10) / 10.0;
        const int skipped = static_cast<int>(random() % (blocks));
        for (int value = 1 + skipped; value <= 2 * blocks; ++value) {
          if (state.forbidden & bit(value)) continue;
          if (std::uniform_real_distribution<>(0, 1)(random) > density) continue;
          searcher.include(state, value);
          chosen.insert(value);
        }
        const auto expected = naive_forbidden(chosen, terms, 2 * blocks);
        std::set<int> actual;
        for (int value = 0; value < 64; ++value)
          if (state.forbidden & bit(value)) actual.insert(value);
        ++compared;
        marked += static_cast<long>(expected.size());
        wrong += actual != expected;
      }
  std::printf("sets %ld marked sums %ld disagreements %ld\n", compared, marked, wrong);
}
