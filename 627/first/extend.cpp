#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using Mask = std::uint32_t;

constexpr int kWords = 16;
using CandidateSet = std::array<std::uint64_t, kWords>;

struct Graph {
  int order;
  std::array<Mask, 32> adjacency{};
};

Graph decode(const std::string& text) {
  Graph graph{text[0] - 63, {}};
  int bit = 0;
  for (int column = 1; column < graph.order; ++column)
    for (int row = 0; row < column; ++row, ++bit)
      if (((text[1 + bit / 6] - 63) >> (5 - bit % 6)) & 1) {
        graph.adjacency[row] |= Mask{1} << column;
        graph.adjacency[column] |= Mask{1} << row;
      }
  return graph;
}

std::string encode(const Graph& graph) {
  std::string text(1, static_cast<char>(63 + graph.order));
  int value = 0;
  int filled = 0;
  for (int column = 1; column < graph.order; ++column)
    for (int row = 0; row < column; ++row) {
      value = 2 * value + static_cast<int>((graph.adjacency[column] >> row) & 1);
      if (++filled < 6) continue;
      text.push_back(static_cast<char>(63 + value));
      value = filled = 0;
    }
  if (filled) text.push_back(static_cast<char>(63 + (value << (6 - filled))));
  return text;
}

enum class Mode { count, write, deepen };

struct Settings {
  int added;
  int independence;
  int chromatic;
  Mode mode;
  bool maximal;
};

using Classes = std::array<Mask, 8>;

bool colourable(const Graph& graph, Mask open, int colours, Classes* classes = nullptr) {
  if (!open) return true;
  if (colours == 0) return false;
  int first = __builtin_ctz(open);
  for (Mask rest = open; rest; rest &= rest - 1) {
    const int vertex = __builtin_ctz(rest);
    if (__builtin_popcount(graph.adjacency[vertex] & open) > __builtin_popcount(graph.adjacency[first] & open)) first = vertex;
  }
  std::array<std::pair<Mask, Mask>, 64> stack;
  int height = 0;
  stack[height++] = {Mask{1} << first, open & ~graph.adjacency[first] & ~(Mask{1} << first)};
  while (height) {
    const auto [part, candidates] = stack[--height];
    if (!candidates) {
      if (classes) (*classes)[colours - 1] = part;
      if (colourable(graph, open & ~part, colours - 1, classes)) return true;
      continue;
    }
    const int vertex = __builtin_ctz(candidates);
    const Mask bit = Mask{1} << vertex;
    if (graph.adjacency[vertex] & candidates) stack[height++] = {part, candidates & ~bit};
    stack[height++] = {part | bit, candidates & ~graph.adjacency[vertex] & ~bit};
  }
  return false;
}

int degreeKey(const Graph& graph, Mask set) {
  int total = 0;
  int squares = 0;
  for (Mask rest = set; rest; rest &= rest - 1) {
    const int degree = __builtin_popcount(graph.adjacency[__builtin_ctz(rest)]);
    total += degree;
    squares += degree * degree;
  }
  return 4096 * total + squares;
}

bool heavierIndependentSet(const Graph& graph, Mask candidates, Mask chosen, int left, int key) {
  if (left == 0) return degreeKey(graph, chosen) > key;
  while (__builtin_popcount(candidates) >= left) {
    const int vertex = __builtin_ctz(candidates);
    candidates &= candidates - 1;
    if (heavierIndependentSet(graph, candidates & ~graph.adjacency[vertex], chosen | Mask{1} << vertex, left - 1, key)) return true;
  }
  return false;
}

Graph join(const Graph& base, const Mask* neighbourhoods, int added) {
  Graph result = base;
  result.order += added;
  for (int k = 0; k < added; ++k)
    for (Mask rest = neighbourhoods[k]; rest; rest &= rest - 1) {
      const int vertex = __builtin_ctz(rest);
      result.adjacency[vertex] |= Mask{1} << (base.order + k);
      result.adjacency[base.order + k] |= Mask{1} << vertex;
    }
  return result;
}

bool heaviestIsAdded(const Graph& graph, int added) {
  const Mask everything = (Mask{1} << graph.order) - 1;
  const Mask fresh = everything & ~((Mask{1} << (graph.order - added)) - 1);
  return !heavierIndependentSet(graph, everything, 0, added, degreeKey(graph, fresh));
}

struct Tally {
  std::uint64_t raw = 0;
  std::uint64_t accepted = 0;
  std::uint64_t deepRaw = 0;
  std::uint64_t deepAccepted = 0;
  std::string output;
};

constexpr int kDeepWords = 6;

struct Bits {
  std::array<std::uint64_t, kDeepWords> words{};
  void add(int index) { words[index / 64] |= std::uint64_t{1} << (index % 64); }
  void remove(int index) { words[index / 64] &= ~(std::uint64_t{1} << (index % 64)); }
};

class Extender {
 public:
  Extender(const Graph& base, const Settings& settings, Tally& tally)
      : base_(base), settings_(settings), tally_(tally), everything_((Mask{1} << base.order) - 1) {
    tabulateSubsets();
    collectCandidates();
    collectItems();
  }

  void run() {
    if (candidates_.empty()) return;
    CandidateSet allowed{};
    for (std::size_t index = 0; index < candidates_.size(); ++index) allowed[index / 64] |= std::uint64_t{1} << (index % 64);
    std::vector<int> open(covering_.size());
    for (std::size_t item = 0; item < open.size(); ++item) open[item] = static_cast<int>(item);
    choose(allowed, open, settings_.added);
  }

 private:
  void tabulateSubsets() {
    const std::size_t total = std::size_t{1} << base_.order;
    alpha_.assign(total, 0);
    triangleFree_.assign(total, 1);
    edgeless_.assign(total, 1);
    triangleFreeSets_.push_back(0);
    for (std::size_t subset = 1; subset < total; ++subset) {
      const int vertex = __builtin_ctz(static_cast<unsigned>(subset));
      const Mask rest = static_cast<Mask>(subset) & ~(Mask{1} << vertex);
      const Mask adjacency = base_.adjacency[vertex];
      alpha_[subset] = std::max<int>(alpha_[rest], 1 + alpha_[rest & ~adjacency]);
      edgeless_[subset] = edgeless_[rest] && !(rest & adjacency);
      triangleFree_[subset] = triangleFree_[rest] && edgeless_[rest & adjacency];
      if (triangleFree_[subset]) triangleFreeSets_.push_back(static_cast<Mask>(subset));
    }
  }

  bool linked(Mask common) const { return settings_.maximal ? !edgeless_[common] : common != 0; }

  void collectCandidates() {
    for (Mask subset = 1; subset <= everything_; ++subset) {
      if (!triangleFree_[subset] || alpha_[everything_ & ~subset] > settings_.independence - 1) continue;
      bool dominating = true;
      for (Mask rest = everything_ & ~subset; rest && dominating; rest &= rest - 1)
        dominating = linked(base_.adjacency[__builtin_ctz(rest)] & subset);
      if (dominating) candidates_.push_back(subset);
    }
    if (candidates_.size() > kWords * 64) {
      std::cerr << "too many neighbourhoods: " << candidates_.size() << "\n";
      std::exit(3);
    }
    compatible_.assign(candidates_.size(), {});
    for (std::size_t a = 0; a < candidates_.size(); ++a)
      for (std::size_t b = 0; b < candidates_.size(); ++b)
        if (linked(candidates_[a] & candidates_[b]) &&
            alpha_[everything_ & ~(candidates_[a] | candidates_[b])] <= settings_.independence - 2)
          compatible_[a][b / 64] |= std::uint64_t{1} << (b % 64);
  }

  template <typename Covers>
  void addItem(Covers covers) {
    CandidateSet set{};
    for (std::size_t index = 0; index < candidates_.size(); ++index)
      if (covers(candidates_[index])) set[index / 64] |= std::uint64_t{1} << (index % 64);
    covering_.push_back(set);
  }

  void collectItems() {
    for (int a = 0; a < base_.order; ++a)
      for (int b = 0; b < a; ++b) {
        const Mask common = base_.adjacency[a] & base_.adjacency[b];
        if ((base_.adjacency[a] >> b) & 1 || linked(common)) continue;
        const Mask pair = Mask{1} << a | Mask{1} << b;
        const bool needsEdge = settings_.maximal;
        addItem([=](Mask set) { return (set & pair) == pair && (!needsEdge || (set & common)); });
      }
    std::vector<Mask> classes;
    if (base_.order <= 10) colour(0, classes);
    std::sort(covering_.begin(), covering_.end());
    covering_.erase(std::unique(covering_.begin(), covering_.end()), covering_.end());
    std::sort(covering_.begin(), covering_.end(), [](const CandidateSet& a, const CandidateSet& b) { return size(a) < size(b); });
  }

  void colour(int vertex, std::vector<Mask>& classes) {
    if (vertex == base_.order) {
      addItem([&classes](Mask set) { return std::all_of(classes.begin(), classes.end(), [set](Mask part) { return part & set; }); });
      return;
    }
    for (std::size_t index = 0; index < classes.size(); ++index) {
      if (classes[index] & base_.adjacency[vertex]) continue;
      classes[index] |= Mask{1} << vertex;
      colour(vertex + 1, classes);
      classes[index] &= ~(Mask{1} << vertex);
    }
    if (static_cast<int>(classes.size()) == settings_.chromatic - 1) return;
    classes.push_back(Mask{1} << vertex);
    colour(vertex + 1, classes);
    classes.pop_back();
  }

  static int size(const CandidateSet& set) {
    int total = 0;
    for (const std::uint64_t word : set) total += __builtin_popcountll(word);
    return total;
  }

  bool fits(int index, int depth) const {
    const Mask mine = candidates_[index];
    for (int a = 0; a < depth; ++a)
      for (int b = 0; b < a; ++b) {
        const Mask two = mine | candidates_[chosen_[a]] | candidates_[chosen_[b]];
        if (alpha_[everything_ & ~two] > settings_.independence - 3) return false;
        for (int c = 0; c < b; ++c)
          if (alpha_[everything_ & ~(two | candidates_[chosen_[c]])] > settings_.independence - 4) return false;
      }
    return true;
  }

  void choose(CandidateSet allowed, const std::vector<int>& open, int left) {
    if (left == 0) {
      if (open.empty()) finish();
      return;
    }
    CandidateSet options = allowed;
    if (left == 1) {
      for (const int item : open)
        for (int word = 0; word < kWords; ++word) options[word] &= covering_[item][word];
    } else if (!open.empty()) {
      int fewest = 1 << 20;
      const CandidateSet* best = nullptr;
      const std::size_t inspected = std::min<std::size_t>(open.size(), 24);
      for (std::size_t position = 0; position < inspected; ++position) {
        CandidateSet trial;
        for (int word = 0; word < kWords; ++word) trial[word] = allowed[word] & covering_[open[position]][word];
        const int count = size(trial);
        if (count >= fewest) continue;
        fewest = count;
        best = &covering_[open[position]];
        if (count == 0) return;
      }
      for (int word = 0; word < kWords; ++word) options[word] &= (*best)[word];
    }
    const int depth = settings_.added - left;
    for (int word = 0; word < kWords; ++word)
      while (options[word]) {
        const int index = 64 * word + __builtin_ctzll(options[word]);
        options[word] &= options[word] - 1;
        if (fits(index, depth)) {
          chosen_[depth] = index;
          CandidateSet next;
          for (int other = 0; other < kWords; ++other) next[other] = allowed[other] & compatible_[index][other];
          std::vector<int> remaining;
          if (left > 1)
            for (const int item : open)
              if (!((covering_[item][word] >> (index % 64)) & 1)) remaining.push_back(item);
          choose(next, remaining, left - 1);
        }
        allowed[word] &= ~(std::uint64_t{1} << (index % 64));
      }
  }

  void finish() {
    ++tally_.raw;
    std::array<Mask, 8> neighbourhoods{};
    for (int k = 0; k < settings_.added; ++k) neighbourhoods[k] = candidates_[chosen_[k]];
    const Graph result = join(base_, neighbourhoods.data(), settings_.added);
    if (settings_.added > 4 && hasIndependent(result, (Mask{1} << result.order) - 1, settings_.independence + 1)) return;
    if (!heaviestIsAdded(result, settings_.added)) return;
    if (base_.order > 10 && colourable(result, (Mask{1} << result.order) - 1, settings_.chromatic - 1)) return;
    ++tally_.accepted;
    if (settings_.mode == Mode::write) tally_.output += encode(result) + '\n';
    if (settings_.mode == Mode::deepen) deepen(result, neighbourhoods);
  }

  struct DeepState {
    const Graph* middle;
    Mask everything;
    int words;
    int needed;
    int largest;
    std::vector<Mask> sets;
    std::vector<std::pair<Mask, Mask>> pairs;
    std::vector<Bits> pairCover;
    std::vector<std::array<std::uint64_t, 2>> pairsOf;
    std::vector<Bits> partners;
    std::vector<char> partnersReady;
    std::vector<Classes> colourings;
    std::vector<Bits> colouringCover;
    std::array<Mask, 32> missed;
    std::array<Mask, 8> chosen;
  };

  bool middleEdgeless(const Graph& middle, Mask set) const {
    if (!edgeless_[set & everything_]) return false;
    for (Mask rest = set & ~everything_; rest; rest &= rest - 1)
      if (middle.adjacency[__builtin_ctz(rest)] & set) return false;
    return true;
  }

  void deepen(const Graph& middle, const std::array<Mask, 8>& near) {
    DeepState& state = deep_;
    state.middle = &middle;
    state.everything = (Mask{1} << middle.order) - 1;
    state.pairs.clear();
    state.sets.clear();
    state.colourings.clear();
    for (int a = 0; a < middle.order; ++a)
      for (Mask rest = ~middle.adjacency[a] & ((Mask{1} << a) - 1); rest; rest &= rest - 1) {
        const int b = __builtin_ctz(rest);
        const Mask common = middle.adjacency[a] & middle.adjacency[b];
        if (middleEdgeless(middle, common)) state.pairs.push_back({Mask{1} << a | Mask{1} << b, common});
      }
    auto& missed = state.missed;
    for (int subset = 0; subset < 1 << settings_.added; ++subset) {
      missed[subset] = everything_;
      for (int k = 0; k < settings_.added; ++k)
        if ((subset >> k) & 1) missed[subset] &= ~near[k];
    }
    state.largest = 0;
    for (const Mask old : triangleFreeSets_) {
      int fresh = 0;
      for (int k = 0; k < settings_.added; ++k)
        if (edgeless_[near[k] & old]) fresh |= 1 << k;
      const Mask outside = everything_ & ~old;
      const int absent = ((1 << settings_.added) - 1) & ~fresh;
      bool good = true;
      for (int subset = absent;; subset = (subset - 1) & absent) {
        if (__builtin_popcount(static_cast<unsigned>(subset)) + alpha_[outside & missed[subset]] > settings_.independence - 1) good = false;
        if (!subset || !good) break;
      }
      const Mask set = old | static_cast<Mask>(fresh) << base_.order;
      for (Mask rest = outside; rest && good; rest &= rest - 1) {
        const Mask common = middle.adjacency[__builtin_ctz(rest)] & set;
        good = !middleEdgeless(middle, common);
      }
      if (!good) continue;
      state.sets.push_back(set);
      state.largest = std::max(state.largest, __builtin_popcount(set));
    }
    int heaviest = 0;
    for (const Mask set : near) heaviest += __builtin_popcount(set);
    state.needed = heaviest + settings_.added;
    if (state.largest * settings_.added < state.needed) return;
    prepare(state);
    Bits allowed;
    for (std::size_t index = 0; index < state.sets.size(); ++index) allowed.add(static_cast<int>(index));
    std::array<std::uint64_t, 2> open{};
    for (std::size_t pair = 0; pair < state.pairs.size(); ++pair) open[pair / 64] |= std::uint64_t{1} << (pair % 64);
    cover(state, allowed, Bits{}, open, 0, 0, state.everything);
  }

  void prepare(DeepState& state) const {
    const std::size_t count = state.sets.size();
    if (count > kDeepWords * 64 || state.pairs.size() > 128) {
      std::cerr << "tables too small: " << count << " sets, " << state.pairs.size() << " pairs\n";
      std::exit(3);
    }
    state.words = static_cast<int>((count + 63) / 64);
    state.pairCover.assign(state.pairs.size(), {});
    state.pairsOf.assign(count, {});
    state.partners.assign(count, {});
    state.partnersReady.assign(count, 0);
    state.colouringCover.clear();
    for (std::size_t pair = 0; pair < state.pairs.size(); ++pair)
      for (std::size_t index = 0; index < count; ++index)
        if (covers(state.sets[index], state.pairs[pair])) {
          state.pairCover[pair].add(static_cast<int>(index));
          state.pairsOf[index][pair / 64] |= std::uint64_t{1} << (pair % 64);
        }
  }

  const Bits& partnersOf(DeepState& state, int index) const {
    if (state.partnersReady[index]) return state.partners[index];
    state.partnersReady[index] = 1;
    const Mask mine = state.sets[index];
    for (std::size_t other = 0; other < state.sets.size(); ++other)
      if (!middleEdgeless(*state.middle, mine & state.sets[other]) &&
          middleAlpha(state, state.everything & ~(mine | state.sets[other])) <= settings_.independence - 2)
        state.partners[index].add(static_cast<int>(other));
    return state.partners[index];
  }

  static int overlap(const DeepState& state, const Bits& a, const Bits& b) {
    int total = 0;
    for (int word = 0; word < state.words; ++word) total += __builtin_popcountll(a.words[word] & b.words[word]);
    return total;
  }

  static bool meets(const DeepState& state, const Bits& a, const Bits& b) {
    for (int word = 0; word < state.words; ++word)
      if (a.words[word] & b.words[word]) return true;
    return false;
  }

  static void keepOnly(const DeepState& state, Bits& a, const Bits& b) {
    for (int word = 0; word < state.words; ++word) a.words[word] &= b.words[word];
  }

  bool addColouring(DeepState& state, int depth) const {
    Classes classes{};
    const Graph partial = join(*state.middle, state.chosen.data(), depth);
    if (!colourable(partial, (Mask{1} << partial.order) - 1, settings_.chromatic, &classes)) return false;
    Bits cover;
    for (Mask& part : classes) part &= state.everything;
    for (std::size_t index = 0; index < state.sets.size(); ++index)
      if (blocks(state.sets[index], classes)) cover.add(static_cast<int>(index));
    state.colourings.push_back(classes);
    state.colouringCover.push_back(cover);
    return true;
  }

  static bool covers(Mask set, const std::pair<Mask, Mask>& pair) {
    return (set & pair.first) == pair.first && (set & pair.second);
  }

  void cover(DeepState& state, Bits allowed, const Bits& taken, const std::array<std::uint64_t, 2>& open, int depth, int total,
             Mask untouched) {
    const int left = settings_.added - depth;
    if (total + left * state.largest < state.needed) return;
    if (left == 1) {
      coverLast(state, allowed, taken, open, depth, untouched);
      return;
    }
    const Bits* tightest = nullptr;
    int fewest = 1 << 20;
    const auto consider = [&](const Bits& candidates) {
      const int count = overlap(state, allowed, candidates);
      if (count < fewest) {
        fewest = count;
        tightest = &candidates;
      }
      return count > 0;
    };
    for (int word = 0; word < 2; ++word)
      for (std::uint64_t rest = open[word]; rest; rest &= rest - 1)
        if (!consider(state.pairCover[64 * word + __builtin_ctzll(rest)])) return;
    bool anyOpen = false;
    for (const Bits& candidates : state.colouringCover) {
      if (meets(state, taken, candidates)) continue;
      anyOpen = true;
      if (!consider(candidates)) return;
    }
    if (!anyOpen && addColouring(state, depth) && !consider(state.colouringCover.back())) return;
    Bits options = allowed;
    if (tightest) keepOnly(state, options, *tightest);
    for (int word = 0; word < state.words; ++word)
      while (options.words[word]) {
        const int index = 64 * word + __builtin_ctzll(options.words[word]);
        options.words[word] &= options.words[word] - 1;
        const Mask rest = untouched & ~state.sets[index];
        if (middleAlpha(state, rest) <= settings_.independence - depth - 1) {
          state.chosen[depth] = state.sets[index];
          Bits next = allowed;
          keepOnly(state, next, partnersOf(state, index));
          Bits nowTaken = taken;
          nowTaken.add(index);
          const std::array<std::uint64_t, 2> stillOpen{open[0] & ~state.pairsOf[index][0], open[1] & ~state.pairsOf[index][1]};
          cover(state, next, nowTaken, stillOpen, depth + 1, total + __builtin_popcount(state.sets[index]), rest);
        }
        allowed.remove(index);
      }
  }

  void coverLast(DeepState& state, Bits options, const Bits& taken, const std::array<std::uint64_t, 2>& open, int depth, Mask untouched) {
    for (int word = 0; word < 2; ++word)
      for (std::uint64_t rest = open[word]; rest; rest &= rest - 1)
        keepOnly(state, options, state.pairCover[64 * word + __builtin_ctzll(rest)]);
    for (const Bits& candidates : state.colouringCover)
      if (!meets(state, taken, candidates)) keepOnly(state, options, candidates);
    for (int word = 0; word < state.words; ++word)
      while (options.words[word]) {
        const int index = 64 * word + __builtin_ctzll(options.words[word]);
        options.words[word] &= options.words[word] - 1;
        if (middleAlpha(state, untouched & ~state.sets[index]) > settings_.independence - depth - 1) continue;
        state.chosen[depth] = state.sets[index];
        if (addColouring(state, depth + 1)) {
          keepOnly(state, options, state.colouringCover.back());
          continue;
        }
        finishDeep(state);
      }
  }

  int middleAlpha(const DeepState& state, Mask set) const {
    const Mask fresh = set >> base_.order;
    const Mask old = set & everything_;
    int best = 0;
    for (Mask subset = fresh;; subset = (subset - 1) & fresh) {
      best = std::max(best, __builtin_popcount(subset) + alpha_[old & state.missed[subset]]);
      if (!subset) return best;
    }
  }

  bool blocks(Mask set, const Classes& classes) const {
    for (int colour = 0; colour < settings_.chromatic; ++colour)
      if (!(set & classes[colour])) return false;
    return true;
  }

  static bool hasIndependent(const Graph& graph, Mask candidates, int size) {
    if (size == 0) return true;
    while (__builtin_popcount(candidates) >= size) {
      const int vertex = __builtin_ctz(candidates);
      candidates &= candidates - 1;
      if (hasIndependent(graph, candidates & ~graph.adjacency[vertex], size - 1)) return true;
    }
    return false;
  }

  void finishDeep(DeepState& state) {
    ++tally_.deepRaw;
    const Graph result = join(*state.middle, state.chosen.data(), settings_.added);
    const Mask all = (Mask{1} << result.order) - 1;
    if (hasIndependent(result, all, settings_.independence + 1)) return;
    if (colourable(result, all, settings_.chromatic)) return;
    if (!heaviestIsAdded(result, settings_.added)) return;
    ++tally_.deepAccepted;
    tally_.output += encode(result) + '\n';
  }

  const Graph& base_;
  const Settings& settings_;
  Tally& tally_;
  Mask everything_;
  std::vector<std::int8_t> alpha_;
  std::vector<char> triangleFree_;
  std::vector<char> edgeless_;
  std::vector<Mask> triangleFreeSets_;
  std::vector<Mask> candidates_;
  std::vector<CandidateSet> compatible_;
  std::vector<CandidateSet> covering_;
  std::array<int, 8> chosen_{};
  DeepState deep_{};
};

int main(int argc, char** argv) {
  if (argc != 9) {
    std::cerr << "usage: extend <graphs.g6> <added> <independence> <chromatic> <count|write|deepen> <all|maximal> <every> <threads>\n";
    return 2;
  }
  const Settings settings{std::stoi(argv[2]), std::stoi(argv[3]), std::stoi(argv[4]),
                          argv[5][0] == 'c' ? Mode::count : argv[5][0] == 'w' ? Mode::write : Mode::deepen, argv[6][0] == 'm'};
  const std::size_t every = std::stoul(argv[7]);
  std::ifstream input(argv[1]);
  std::vector<std::string> lines;
  std::size_t number = 0;
  for (std::string line; std::getline(input, line);)
    if (number++ % every == 0) lines.push_back(line);
  std::atomic<std::size_t> cursor{0};
  std::mutex guard;
  Tally total;
  std::vector<std::thread> pool;
  for (int worker = 0; worker < std::stoi(argv[8]); ++worker)
    pool.emplace_back([&] {
      Tally mine;
      for (std::size_t index = cursor++; index < lines.size(); index = cursor++) {
        const Graph base = decode(lines[index]);
        Extender(base, settings, mine).run();
        if (mine.output.size() < 1 << 20) continue;
        const std::lock_guard lock(guard);
        std::cout << mine.output;
        mine.output.clear();
      }
      const std::lock_guard lock(guard);
      std::cout << mine.output;
      total.raw += mine.raw;
      total.accepted += mine.accepted;
      total.deepRaw += mine.deepRaw;
      total.deepAccepted += mine.deepAccepted;
    });
  for (std::thread& worker : pool) worker.join();
  std::cerr << "bases " << lines.size() << " raw " << total.raw << " accepted " << total.accepted << " deep raw " << total.deepRaw
            << " deep accepted " << total.deepAccepted << "\n";
}
