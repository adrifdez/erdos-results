#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

using u64 = std::uint64_t;
using u128 = unsigned __int128;

constexpr int kMaxMarks = 14;
constexpr int kMaxDiameter = 127;
constexpr int kUnreachable = 1 << 20;

struct WideBits {
  u128 low = 0;
  u128 high = 0;
};

inline WideBits operator|(WideBits a, WideBits b) { return {a.low | b.low, a.high | b.high}; }
inline WideBits operator&(WideBits a, WideBits b) { return {a.low & b.low, a.high & b.high}; }
inline WideBits andNot(WideBits a, WideBits b) { return {a.low & ~b.low, a.high & ~b.high}; }

inline int popcount(u128 value) {
  return __builtin_popcountll(static_cast<u64>(value)) + __builtin_popcountll(static_cast<u64>(value >> 64));
}

inline int popcount(const WideBits& bits) { return popcount(bits.low) + popcount(bits.high); }

inline u128 bit(int position) { return static_cast<u128>(1) << position; }

inline u128 belowMask(int bound) {
  if (bound <= 0) return 0;
  if (bound >= 128) return ~static_cast<u128>(0);
  return bit(bound) - 1;
}

inline u128 rangeMask(int first, int last) {
  if (first > last) return 0;
  return belowMask(last + 1) & ~belowMask(first);
}

inline WideBits wideRange(int first, int last) {
  WideBits result;
  if (first > last) return result;
  result.low = rangeMask(first, std::min(last, 127));
  result.high = rangeMask(std::max(first, 128) - 128, last - 128);
  return result;
}

inline void setWideBit(WideBits& bits, int position) {
  if (position < 128) {
    bits.low |= bit(position);
  } else {
    bits.high |= bit(position - 128);
  }
}

inline bool testWideBit(const WideBits& bits, int position) {
  if (position < 128) return (bits.low >> position) & 1;
  return (bits.high >> (position - 128)) & 1;
}

inline u128 windowStartingAt(const WideBits& bits, int start) {
  if (start == 0) return bits.low;
  return (bits.low >> start) | (bits.high << (128 - start));
}

inline WideBits shiftUp(u128 value, int amount) {
  if (amount == 0) return {value, 0};
  return {value << amount, value >> (128 - amount)};
}

inline int lowestBit(u128 value) {
  const u64 lowWord = static_cast<u64>(value);
  if (lowWord) return __builtin_ctzll(lowWord);
  return 64 + __builtin_ctzll(static_cast<u64>(value >> 64));
}

inline int highestBit(u128 value) {
  const u64 highWord = static_cast<u64>(value >> 64);
  if (highWord) return 127 - __builtin_clzll(highWord);
  return 63 - __builtin_clzll(static_cast<u64>(value));
}

inline int secondSmallest(u128 set) { return lowestBit(set & (set - 1)); }

inline int secondLargest(u128 set) { return highestBit(set & ~bit(highestBit(set))); }

inline bool lexicographicallySmaller(u128 candidate, u128 reference) {
  const u128 difference = candidate ^ reference;
  if (!difference) return false;
  return (candidate >> lowestBit(difference)) & 1;
}

inline int pairCount(int size) { return size * (size + 1) / 2; }

struct BinaryCounters {
  u128 plane[4] = {0, 0, 0, 0};

  void add(u128 addend) {
    u128 carry = addend;
    for (int level = 0; level < 4 && carry; ++level) {
      const u128 both = plane[level] & carry;
      plane[level] ^= carry;
      carry = both;
    }
  }

  u128 equalTo(int value) const {
    u128 result = ~static_cast<u128>(0);
    for (int level = 0; level < 4; ++level) {
      result &= ((value >> level) & 1) ? plane[level] : ~plane[level];
    }
    return result;
  }

  u128 atMost(int value) const {
    if (value < 0) return 0;
    if (value >= 15) return ~static_cast<u128>(0);
    u128 below = 0;
    u128 tied = ~static_cast<u128>(0);
    for (int level = 3; level >= 0; --level) {
      if ((value >> level) & 1) {
        below |= tied & ~plane[level];
        tied &= plane[level];
      } else {
        tied &= ~plane[level];
      }
    }
    return below | tied;
  }

  int valueAt(int position) const {
    int value = 0;
    for (int level = 0; level < 4; ++level) value |= static_cast<int>((plane[level] >> position) & 1) << level;
    return value;
  }

  int sumOfSmallest(u128 domain, int needed, int cap) const {
    int total = 0;
    for (int value = 0; value < 16 && needed > 0; ++value) {
      const int available = popcount(domain & equalTo(value));
      const int taken = std::min(available, needed);
      total += taken * value;
      needed -= taken;
      if (total > cap) return total;
    }
    if (needed > 0) return kUnreachable;
    return total;
  }
};

template <int Levels>
struct SaturatingCounters {
  u128 atLeast[Levels + 1] = {};

  void add(u128 addend) {
    for (int level = Levels; level >= 2; --level) atLeast[level] |= atLeast[level - 1] & addend;
    atLeast[1] |= addend;
  }

  u128 equalTo(int value) const {
    const u128 reached = value == 0 ? ~static_cast<u128>(0) : atLeast[value];
    if (value >= Levels) return reached;
    return reached & ~atLeast[value + 1];
  }

  u128 atMost(int value) const {
    if (value < 0) return 0;
    if (value >= Levels) return ~static_cast<u128>(0);
    return ~atLeast[value + 1];
  }

  int valueAt(int position) const {
    int value = 0;
    for (int level = 1; level <= Levels; ++level) value += static_cast<int>((atLeast[level] >> position) & 1);
    return value;
  }

  int sumOfSmallest(u128 domain, int needed, int cap) const {
    int total = 0;
    for (int value = 0; value <= Levels && needed > 0; ++value) {
      const int available = popcount(domain & equalTo(value));
      const int taken = std::min(available, needed);
      total += taken * value;
      needed -= taken;
      if (total > cap) return total;
    }
    if (needed > 0) return kUnreachable;
    return total;
  }
};

struct LossFloorTable {
  std::vector<std::vector<int>> values;

  LossFloorTable() : values(kMaxMarks + 1) {}

  int get(int size, int diameter) const {
    if (diameter < size - 1) return kUnreachable;
    if (size <= 2) return 0;
    return values[size][std::min(diameter, kMaxDiameter)];
  }

  bool ready(int size) const { return size <= 2 || !values[size].empty(); }
};

struct Node {
  WideBits sums;
  u128 elements = 0;
  u128 halvedSums = 0;
  int loss = 0;
  int low = 0;
  int high = 0;
  int leftCount = 0;
  int rightCount = 0;
};

struct Tally {
  int bestLoss = kUnreachable;
  u64 count = 0;
  u128 witness = 0;
  u64 nodes = 0;
};

class CellSearch {
 public:
  CellSearch(int marks, int diameter, const LossFloorTable& floors, std::atomic<int>& threshold)
      : marks_(marks), diameter_(diameter), totalPairs_(pairCount(marks)), floors_(floors), threshold_(threshold) {}

  Node root() const {
    Node node;
    node.elements = bit(0) | bit(diameter_);
    setWideBit(node.sums, 0);
    setWideBit(node.sums, diameter_);
    setWideBit(node.sums, 2 * diameter_);
    node.halvedSums = bit(0) | bit(diameter_);
    if (diameter_ % 2 == 0) node.halvedSums |= bit(diameter_ / 2);
    node.loss = 3 - popcount(node.sums);
    node.low = 0;
    node.high = diameter_;
    node.leftCount = 1;
    node.rightCount = 1;
    return node;
  }

  template <bool Collect>
  void explore(const Node& node, Tally& tally, std::vector<Node>* collected, int collectPlaced) {
    ++tally.nodes;
    const int placed = node.leftCount + node.rightCount;
    const int remaining = marks_ - placed;
    if (remaining == 0) {
      record(node.loss, node.elements, tally);
      return;
    }
    if (Collect && placed == collectPlaced) {
      collected->push_back(node);
      return;
    }
    const int limit = threshold_.load(std::memory_order_relaxed);
    const int floorLoss = floors_.get(remaining, node.high - node.low - 2);
    const int budget = limit - node.loss - floorLoss;
    switch (budget) {
      case 0:
        expand<Collect, SaturatingCounters<1>>(node, remaining, limit, budget, tally, collected, collectPlaced);
        break;
      case 1:
        expand<Collect, SaturatingCounters<2>>(node, remaining, limit, budget, tally, collected, collectPlaced);
        break;
      case 2:
        expand<Collect, SaturatingCounters<3>>(node, remaining, limit, budget, tally, collected, collectPlaced);
        break;
      case 3:
        expand<Collect, SaturatingCounters<4>>(node, remaining, limit, budget, tally, collected, collectPlaced);
        break;
      default:
        if (budget > 3) expand<Collect, BinaryCounters>(node, remaining, limit, budget, tally, collected, collectPlaced);
        break;
    }
  }

  template <bool Collect, class Counters>
  void expand(const Node& node, int remaining, int limit, int budget, Tally& tally, std::vector<Node>* collected,
              int collectPlaced) {
    const u128 gap = rangeMask(node.low + 1, node.high - 1);
    Counters counters;
    counters.add(node.halvedSums & gap);
    for (u128 rest = node.elements; rest; rest &= rest - 1) {
      counters.add(windowStartingAt(node.sums, lowestBit(rest)) & gap);
    }
    const bool leftTurn = node.leftCount <= node.rightCount;
    u128 allowed = gap & counters.atMost(budget);
    if (marks_ == 3) {
      allowed &= belowMask(diameter_ / 2 + 1);
    } else if (!leftTurn && node.rightCount == 1) {
      allowed &= belowMask(diameter_ - secondSmallest(node.elements) + 1);
    }
    if (remaining == 1) {
      for (u128 candidates = allowed; candidates; candidates &= candidates - 1) {
        const int position = lowestBit(candidates);
        record(node.loss + counters.valueAt(position), node.elements | bit(position), tally);
      }
      return;
    }
    if (counters.sumOfSmallest(gap, remaining, budget) > budget) return;
    WideBits reachable = wideRange(2 * node.low + 2, 2 * node.high - 2);
    for (u128 rest = node.elements; rest; rest &= rest - 1) {
      reachable = reachable | shiftUp(gap, lowestBit(rest));
    }
    const int freePositions = popcount(andNot(reachable, node.sums));
    if (totalPairs_ - popcount(node.sums) - freePositions > limit) return;
    if (leftTurn) {
      for (u128 candidates = allowed & belowMask(node.high - remaining + 1); candidates; candidates &= candidates - 1) {
        const int position = lowestBit(candidates);
        limit = threshold_.load(std::memory_order_relaxed);
        const int floorWithFirst = floors_.get(remaining, node.high - 1 - position);
        if (node.loss + floorWithFirst > limit) break;
        const int collisions = counters.valueAt(position);
        const int spare = limit - node.loss - floorWithFirst - collisions;
        if (spare < 0) continue;
        if (counters.sumOfSmallest(rangeMask(position + 1, node.high - 1), remaining - 1, spare) > spare) continue;
        Node child = withElement(node, position, collisions);
        child.low = position;
        ++child.leftCount;
        explore<Collect>(child, tally, collected, collectPlaced);
      }
    } else {
      for (u128 candidates = allowed & ~belowMask(node.low + remaining); candidates;
           candidates &= ~bit(highestBit(candidates))) {
        const int position = highestBit(candidates);
        limit = threshold_.load(std::memory_order_relaxed);
        const int floorWithLast = floors_.get(remaining, position - node.low - 1);
        if (node.loss + floorWithLast > limit) break;
        const int collisions = counters.valueAt(position);
        const int spare = limit - node.loss - floorWithLast - collisions;
        if (spare < 0) continue;
        if (counters.sumOfSmallest(rangeMask(node.low + 1, position - 1), remaining - 1, spare) > spare) continue;
        Node child = withElement(node, position, collisions);
        child.high = position;
        ++child.rightCount;
        explore<Collect>(child, tally, collected, collectPlaced);
      }
    }
  }

  bool verifyCollisions = false;

 private:
  Node withElement(const Node& node, int position, int collisions) const {
    Node child = node;
    WideBits added = shiftUp(node.elements, position);
    setWideBit(added, 2 * position);
    if (verifyCollisions && popcount(added & node.sums) != collisions) {
      std::fprintf(stderr, "collision count mismatch at %d\n", position);
      std::abort();
    }
    child.sums = node.sums | added;
    child.loss = node.loss + collisions;
    child.elements = node.elements | bit(position);
    child.halvedSums |= bit(position);
    for (u128 rest = node.elements; rest; rest &= rest - 1) {
      const int element = lowestBit(rest);
      if (((element + position) & 1) == 0) child.halvedSums |= bit((element + position) / 2);
    }
    return child;
  }

  void record(int loss, u128 set, Tally& tally) {
    int current = threshold_.load(std::memory_order_relaxed);
    if (loss > current) return;
    if (verifyCollisions) verifyLoss(loss, set);
    const u64 weight = secondSmallest(set) < diameter_ - secondLargest(set) ? 2 : 1;
    if (loss < tally.bestLoss) {
      tally.bestLoss = loss;
      tally.count = 0;
      tally.witness = set;
    }
    if (loss == tally.bestLoss) {
      tally.count += weight;
      if (lexicographicallySmaller(set, tally.witness)) tally.witness = set;
    }
    while (loss < current && !threshold_.compare_exchange_weak(current, loss, std::memory_order_relaxed)) {
    }
  }

  void verifyLoss(int loss, u128 set) const {
    WideBits sums;
    int pairs = 0;
    for (u128 outer = set; outer; outer &= outer - 1) {
      for (u128 inner = outer; inner; inner &= inner - 1) {
        setWideBit(sums, lowestBit(outer) + lowestBit(inner));
        ++pairs;
      }
    }
    if (popcount(set) != marks_ || pairs - popcount(sums) != loss || lowestBit(set) != 0 ||
        highestBit(set) != diameter_) {
      std::fprintf(stderr, "solution verification failed\n");
      std::abort();
    }
  }

  int marks_;
  int diameter_;
  int totalPairs_;
  const LossFloorTable& floors_;
  std::atomic<int>& threshold_;
};

struct CellResult {
  int diameter = 0;
  int sumsetSize = 0;
  u128 witness = 0;
  u64 count = 0;
  u64 nodes = 0;
  double seconds = 0;
  int passes = 0;
  int startLimit = 0;
  int tasks = 0;
};

struct SearchOptions {
  int threads = 1;
  bool verify = false;
};

bool runPass(int marks, int diameter, int limit, const LossFloorTable& floors, const SearchOptions& options,
             CellResult& result) {
  std::atomic<int> threshold(limit);
  CellSearch search(marks, diameter, floors, threshold);
  search.verifyCollisions = options.verify;
  Tally collectTally;
  std::vector<Node> tasks{search.root()};
  int placed = 2;
  const std::size_t targetTasks = static_cast<std::size_t>(options.threads) * 256;
  while (tasks.size() < targetTasks && marks - (placed + 1) >= 2 && !tasks.empty()) {
    std::vector<Node> expanded;
    for (const Node& task : tasks) search.explore<true>(task, collectTally, &expanded, placed + 1);
    tasks.swap(expanded);
    ++placed;
  }
  std::vector<Tally> tallies(options.threads);
  std::atomic<std::size_t> nextTask(0);
  auto worker = [&](int index) {
    for (std::size_t task = nextTask.fetch_add(1); task < tasks.size(); task = nextTask.fetch_add(1)) {
      search.explore<false>(tasks[task], tallies[index], nullptr, 0);
    }
  };
  if (options.threads == 1 || tasks.size() <= 1) {
    worker(0);
  } else {
    std::vector<std::thread> pool;
    for (int index = 0; index < options.threads; ++index) pool.emplace_back(worker, index);
    for (std::thread& thread : pool) thread.join();
  }
  tallies.push_back(collectTally);
  int best = kUnreachable;
  for (const Tally& tally : tallies) {
    best = std::min(best, tally.bestLoss);
    result.nodes += tally.nodes;
  }
  result.tasks += static_cast<int>(tasks.size());
  if (best > limit) return false;
  result.count = 0;
  result.witness = 0;
  for (const Tally& tally : tallies) {
    if (tally.bestLoss != best) continue;
    result.count += tally.count;
    if (!result.witness || lexicographicallySmaller(tally.witness, result.witness)) result.witness = tally.witness;
  }
  result.sumsetSize = pairCount(marks) - best;
  return true;
}

CellResult solveCell(int marks, int diameter, int startLimit, const LossFloorTable& floors,
                     const SearchOptions& options) {
  CellResult result;
  result.diameter = diameter;
  result.startLimit = startLimit;
  const auto started = std::chrono::steady_clock::now();
  for (int limit = startLimit;; ++limit) {
    ++result.passes;
    if (runPass(marks, diameter, limit, floors, options, result)) break;
    if (limit > pairCount(marks)) {
      std::fprintf(stderr, "no set found for k=%d D=%d\n", marks, diameter);
      std::exit(3);
    }
  }
  result.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
  return result;
}

std::string formatLine(int marks, const CellResult& result) {
  std::ostringstream line;
  line << result.diameter << ' ' << result.sumsetSize << " witness";
  int listed = 0;
  for (u128 rest = result.witness; rest; rest &= rest - 1) {
    line << ' ' << lowestBit(rest);
    ++listed;
  }
  if (listed != marks) {
    std::fprintf(stderr, "witness of wrong size\n");
    std::exit(3);
  }
  line << ' ' << result.count;
  return line.str();
}

bool parseLine(const std::string& text, int marks, CellResult& result) {
  std::istringstream line(text);
  std::string keyword;
  if (!(line >> result.diameter >> result.sumsetSize >> keyword) || keyword != "witness") return false;
  result.witness = 0;
  for (int index = 0; index < marks; ++index) {
    int element;
    if (!(line >> element) || element < 0 || element > kMaxDiameter) return false;
    result.witness |= bit(element);
  }
  return static_cast<bool>(line >> result.count);
}

int independentSumsetSize(u128 set) {
  WideBits sums;
  for (u128 outer = set; outer; outer &= outer - 1) {
    for (u128 inner = outer; inner; inner &= inner - 1) setWideBit(sums, lowestBit(outer) + lowestBit(inner));
  }
  return popcount(sums);
}

void writeFileAtomically(const std::filesystem::path& path, const std::string& content) {
  const std::filesystem::path temporary = path.string() + ".partial";
  {
    std::ofstream stream(temporary, std::ios::trunc);
    stream << content;
    stream.flush();
    if (!stream) {
      std::fprintf(stderr, "cannot write %s\n", temporary.c_str());
      std::exit(4);
    }
  }
  std::filesystem::rename(temporary, path);
}

struct RunOptions {
  int firstReportedMarks = 10;
  int lastMarks = 13;
  int minimumLastDiameter = 0;
  int maximumDiameter = kMaxDiameter;
  std::string stateDirectory = "state";
  std::string outputDirectory = "out";
  std::string summaryDirectory = "summary";
  std::string logPath = "logs/cells.log";
  std::vector<std::pair<int, int>> samples;
  SearchOptions search;
};

void usage() {
  std::fprintf(stderr,
               "usage: sumset_extremal [--report-from K] [--last-marks K] [--threads T] [--through D]\n"
               "                       [--max-diameter D] [--state DIR] [--out DIR] [--summary DIR] [--log FILE]\n"
               "                       [--verify]\n"
               "                       [--sample D:L,D:L,...]\n");
  std::exit(2);
}

RunOptions parseArguments(int argc, char** argv) {
  RunOptions options;
  for (int index = 1; index < argc; ++index) {
    const std::string flag = argv[index];
    auto value = [&]() -> std::string {
      if (index + 1 >= argc) usage();
      return argv[++index];
    };
    if (flag == "--report-from") {
      options.firstReportedMarks = std::stoi(value());
    } else if (flag == "--last-marks") {
      options.lastMarks = std::stoi(value());
    } else if (flag == "--threads") {
      options.search.threads = std::stoi(value());
    } else if (flag == "--through") {
      options.minimumLastDiameter = std::stoi(value());
    } else if (flag == "--max-diameter") {
      options.maximumDiameter = std::stoi(value());
    } else if (flag == "--state") {
      options.stateDirectory = value();
    } else if (flag == "--out") {
      options.outputDirectory = value();
    } else if (flag == "--summary") {
      options.summaryDirectory = value();
    } else if (flag == "--log") {
      options.logPath = value();
    } else if (flag == "--sample") {
      std::istringstream list(value());
      std::string item;
      while (std::getline(list, item, ',')) {
        const std::size_t colon = item.find(':');
        if (colon == std::string::npos) usage();
        options.samples.emplace_back(std::stoi(item.substr(0, colon)), std::stoi(item.substr(colon + 1)));
      }
    } else if (flag == "--verify") {
      options.search.verify = true;
    } else {
      usage();
    }
  }
  if (options.lastMarks < 2 || options.lastMarks > kMaxMarks || options.search.threads < 1 ||
      options.search.threads > 64 || options.maximumDiameter > kMaxDiameter) {
    usage();
  }
  return options;
}

}

int main(int argc, char** argv) {
  const RunOptions options = parseArguments(argc, argv);
  std::filesystem::create_directories(options.stateDirectory);
  std::filesystem::create_directories(options.outputDirectory);
  std::filesystem::create_directories(options.summaryDirectory);
  const std::filesystem::path logPath(options.logPath);
  if (logPath.has_parent_path()) std::filesystem::create_directories(logPath.parent_path());
  std::FILE* log = std::fopen(options.logPath.c_str(), "a");
  if (!log) {
    std::fprintf(stderr, "cannot open log %s\n", options.logPath.c_str());
    return 4;
  }
  LossFloorTable floors;
  for (int marks = 2; marks <= options.lastMarks; ++marks) {
    const int totalPairs = pairCount(marks);
    if (marks == options.lastMarks && !options.samples.empty()) {
      for (const auto& [diameter, startLimit] : options.samples) {
        const CellResult cell = solveCell(marks, diameter, startLimit, floors, options.search);
        std::printf("sample k=%d D=%d g=%d count=%llu start_loss=%d passes=%d tasks=%d nodes=%llu seconds=%.3f witness=%s\n",
                    marks, diameter, cell.sumsetSize, static_cast<unsigned long long>(cell.count), cell.startLimit,
                    cell.passes, cell.tasks, static_cast<unsigned long long>(cell.nodes), cell.seconds,
                    formatLine(marks, cell).c_str());
        std::fflush(stdout);
      }
      break;
    }
    std::vector<CellResult> cells;
    int bestBefore = 0;
    int saturationDiameter = -1;
    const std::filesystem::path stateFolder = std::filesystem::path(options.stateDirectory) / ("k" + std::to_string(marks));
    std::filesystem::create_directories(stateFolder);
    for (int diameter = marks - 1; diameter <= options.maximumDiameter; ++diameter) {
      if (saturationDiameter >= 0 && diameter > options.minimumLastDiameter) break;
      const std::filesystem::path checkpoint = stateFolder / ("D" + std::to_string(diameter) + ".txt");
      CellResult cell;
      bool loaded = false;
      if (std::filesystem::exists(checkpoint)) {
        std::ifstream stream(checkpoint);
        std::string text;
        std::getline(stream, text);
        loaded = parseLine(text, marks, cell) && cell.diameter == diameter;
        if (!loaded) std::fprintf(stderr, "ignoring unreadable checkpoint %s\n", checkpoint.c_str());
      }
      if (!loaded) {
        for (int size = 3; size <= marks - 2; ++size) {
          if (!floors.ready(size)) {
            std::fprintf(stderr, "loss floor for size %d missing\n", size);
            return 3;
          }
        }
        const int spanLimit = std::max(0, totalPairs - (2 * diameter + 1));
        const int startLimit = diameter == marks - 1 ? spanLimit : std::max(spanLimit, totalPairs - bestBefore - 1);
        cell = solveCell(marks, diameter, std::max(0, startLimit), floors, options.search);
        writeFileAtomically(checkpoint, formatLine(marks, cell) + "\n");
        std::fprintf(log, "k=%d D=%d g=%d count=%llu start_loss=%d passes=%d tasks=%d nodes=%llu seconds=%.3f\n",
                     marks, diameter, cell.sumsetSize, static_cast<unsigned long long>(cell.count), cell.startLimit,
                     cell.passes, cell.tasks, static_cast<unsigned long long>(cell.nodes), cell.seconds);
        std::fflush(log);
        if (marks >= options.firstReportedMarks) {
          std::printf("k=%d D=%d g=%d count=%llu %.2fs\n", marks, diameter, cell.sumsetSize,
                      static_cast<unsigned long long>(cell.count), cell.seconds);
          std::fflush(stdout);
        }
      }
      if (popcount(cell.witness) != marks || lowestBit(cell.witness) != 0 || highestBit(cell.witness) != diameter ||
          independentSumsetSize(cell.witness) != cell.sumsetSize || cell.count == 0) {
        std::fprintf(stderr, "inconsistent cell k=%d D=%d\n", marks, diameter);
        return 3;
      }
      cells.push_back(cell);
      bestBefore = std::max(bestBefore, cell.sumsetSize);
      if (cell.sumsetSize == totalPairs && saturationDiameter < 0) saturationDiameter = diameter;
    }
    if (saturationDiameter < 0) {
      std::fprintf(stderr, "k=%d did not saturate up to D=%d\n", marks, options.maximumDiameter);
      return 3;
    }
    std::vector<int>& table = floors.values[marks];
    table.assign(kMaxDiameter + 1, kUnreachable);
    int running = kUnreachable;
    for (int diameter = 0; diameter <= kMaxDiameter; ++diameter) {
      for (const CellResult& cell : cells) {
        if (cell.diameter == diameter) running = std::min(running, totalPairs - cell.sumsetSize);
      }
      if (diameter >= saturationDiameter) running = 0;
      table[diameter] = running;
    }
    if (marks >= options.firstReportedMarks || options.minimumLastDiameter > 0) {
      std::string rows;
      std::string thresholds;
      int runningBest = 0;
      for (const CellResult& cell : cells) {
        rows += formatLine(marks, cell) + "\n";
        if (cell.sumsetSize > runningBest) {
          runningBest = cell.sumsetSize;
          thresholds += std::to_string(cell.sumsetSize) + " " + std::to_string(cell.diameter + 1) + " " +
                        std::to_string(cell.count) + "\n";
        }
      }
      const std::filesystem::path folder(options.outputDirectory);
      writeFileAtomically(folder / ("k" + std::to_string(marks) + ".txt"), rows);
      writeFileAtomically(std::filesystem::path(options.summaryDirectory) / ("thresholds_k" + std::to_string(marks) + ".txt"),
                          thresholds);
      std::fprintf(log, "k=%d saturates at D=%d\n", marks, saturationDiameter);
      std::fflush(log);
    }
  }
  std::fclose(log);
  return 0;
}
