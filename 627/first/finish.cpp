#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

#include "graph.hpp"

struct Goal {
  int added;
  int independence;
  int chromatic;
};

class Finisher {
 public:
  Finisher(const Graph& base, const Goal& goal, std::string& output) : base_(base), goal_(goal), output_(output) {
    const std::size_t total = std::size_t{1} << base.order;
    alpha_.assign(total, 0);
    edgeless_.assign(total, 1);
    std::vector<char> triangleFree(total, 1);
    for (std::size_t subset = 1; subset < total; ++subset) {
      const int vertex = __builtin_ctzll(subset);
      const Mask rest = static_cast<Mask>(subset & (subset - 1));
      const Mask adjacency = base.adjacency[vertex];
      alpha_[subset] = std::max<int>(alpha_[rest], 1 + alpha_[rest & ~adjacency]);
      edgeless_[subset] = edgeless_[rest] && !(rest & adjacency);
      triangleFree[subset] = triangleFree[rest] && edgeless_[rest & adjacency];
    }
    for (std::size_t subset = 1; subset < total; ++subset)
      if (triangleFree[subset] && isMaximal(static_cast<Mask>(subset)) &&
          alpha_[base.everything() & ~subset] <= goal.independence - 1)
        sets_.push_back(static_cast<Mask>(subset));
    for (int a = 0; a < base.order; ++a)
      for (int b = 0; b < a; ++b)
        if (!base.linked(a, b) && edgeless_[base.adjacency[a] & base.adjacency[b]])
          pairs_.push_back({Mask{1} << a | Mask{1} << b, base.adjacency[a] & base.adjacency[b]});
  }

  void run() { cover(sets_, pairs_, 0, base_.everything()); }

  std::size_t choices() const { return sets_.size(); }
  std::uint64_t nodes() const { return nodes_; }

 private:
  bool isMaximal(Mask set) const {
    for (Mask rest = base_.everything() & ~set; rest; rest &= rest - 1)
      if (edgeless_[base_.adjacency[__builtin_ctz(rest)] & set]) return false;
    return true;
  }

  static bool covers(Mask set, const std::pair<Mask, Mask>& pair) {
    return (set & pair.first) == pair.first && (set & pair.second);
  }

  bool blocks(Mask set, const Classes& classes) const {
    for (int colour = 0; colour < goal_.chromatic - 1; ++colour)
      if (!(set & classes[colour])) return false;
    return true;
  }

  Graph extended(int depth) const {
    Graph graph = base_;
    graph.order += depth;
    for (int k = 0; k < depth; ++k)
      for (Mask rest = chosen_[k]; rest; rest &= rest - 1) graph.toggle(__builtin_ctz(rest), base_.order + k);
    return graph;
  }

  void cover(std::vector<Mask> allowed, const std::vector<std::pair<Mask, Mask>>& open, int depth, Mask untouched) {
    ++nodes_;
    const Graph partial = extended(depth);
    Classes classes{};
    const bool stillColourable = colourable(partial, partial.everything(), goal_.chromatic - 1, &classes);
    if (depth == goal_.added) {
      if (open.empty() && !stillColourable && !hasIndependent(partial, partial.everything(), goal_.independence + 1))
        output_ += encode(partial) + '\n';
      return;
    }
    if (stillColourable)
      for (Mask& part : classes) part &= base_.everything();
    int fewest = 1 << 30;
    const std::pair<Mask, Mask>* tightest = nullptr;
    if (stillColourable) fewest = static_cast<int>(std::count_if(allowed.begin(), allowed.end(), [&](Mask set) { return blocks(set, classes); }));
    for (const auto& pair : open) {
      const int count = static_cast<int>(std::count_if(allowed.begin(), allowed.end(), [&](Mask set) { return covers(set, pair); }));
      if (count >= fewest) continue;
      fewest = count;
      tightest = &pair;
    }
    const std::vector<Mask> options = allowed;
    for (const Mask set : options) {
      if (tightest ? !covers(set, *tightest) : stillColourable && !blocks(set, classes)) continue;
      const Mask rest = untouched & ~set;
      if (alpha_[rest] <= goal_.independence - depth - 1) {
        chosen_[depth] = set;
        std::vector<Mask> next;
        for (const Mask other : allowed)
          if (!edgeless_[set & other] && alpha_[base_.everything() & ~(set | other)] <= goal_.independence - 2) next.push_back(other);
        std::vector<std::pair<Mask, Mask>> stillOpen;
        for (const auto& pair : open)
          if (!covers(set, pair)) stillOpen.push_back(pair);
        cover(std::move(next), stillOpen, depth + 1, rest);
      }
      allowed.erase(std::find(allowed.begin(), allowed.end(), set));
    }
  }

  Graph base_;
  Goal goal_;
  std::string& output_;
  std::vector<std::int8_t> alpha_;
  std::vector<char> edgeless_;
  std::vector<Mask> sets_;
  std::vector<std::pair<Mask, Mask>> pairs_;
  std::array<Mask, 8> chosen_{};
  std::uint64_t nodes_ = 0;
};

int main(int argc, char** argv) {
  if (argc != 6) {
    std::cerr << "usage: finish <graphs.g6> <added> <independence> <chromatic> <threads>\n";
    return 2;
  }
  const Goal goal{std::stoi(argv[2]), std::stoi(argv[3]), std::stoi(argv[4])};
  std::ifstream input(argv[1]);
  std::vector<std::string> lines;
  for (std::string line; std::getline(input, line);) lines.push_back(line);
  std::atomic<std::size_t> cursor{0};
  std::mutex guard;
  std::uint64_t nodes = 0;
  std::size_t mostChoices = 0;
  std::size_t found = 0;
  std::vector<std::thread> pool;
  for (int worker = 0; worker < std::stoi(argv[5]); ++worker)
    pool.emplace_back([&] {
      std::string output;
      std::uint64_t myNodes = 0;
      std::size_t myChoices = 0;
      for (std::size_t index = cursor++; index < lines.size(); index = cursor++) {
        Finisher finisher(decode(lines[index]), goal, output);
        finisher.run();
        myNodes += finisher.nodes();
        myChoices = std::max(myChoices, finisher.choices());
      }
      const std::lock_guard lock(guard);
      std::cout << output;
      found += static_cast<std::size_t>(std::count(output.begin(), output.end(), '\n'));
      nodes += myNodes;
      mostChoices = std::max(mostChoices, myChoices);
    });
  for (std::thread& worker : pool) worker.join();
  std::cerr << "bases " << lines.size() << " nodes " << nodes << " most choices " << mostChoices << " found " << found << "\n";
}
