#include "cadical.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <fcntl.h>
#include <unistd.h>

using u64 = std::uint64_t;
using Clause = std::vector<int>;
using Unary = std::vector<int>;

struct Options {
  bool symmetryBreaking = true;
  bool dominance = true;
  int cutsPerRound = 8;
  double minimizeSeconds = 0.0;
  bool verbose = false;
  std::string dumpPath;
  long long selfCheckLimit = 300000000;
};

struct Instance {
  int n = 0;
  int r = 0;
  std::vector<int> primes;
  std::vector<u64> support;
  std::vector<int> classOf;
  std::vector<u64> classMask;
  std::vector<std::vector<int>> classElems;
  std::vector<std::vector<int>> classVars;
  std::vector<int> forcedElems;
  int elementVars = 0;
};

struct Result {
  int n = 0;
  int r = 0;
  int M = 0;
  std::vector<int> witness;
  std::vector<u64> cuts;
  long long rounds = 0;
  long long satCalls = 0;
  long long cutsAdded = 0;
  long long oracleNodes = 0;
  long long selfCheckSets = 0;
  double searchSeconds = 0;
  double minimizeSeconds = 0;
};

[[noreturn]] void die(const std::string& message) {
  std::fprintf(stderr, "error: %s\n", message.c_str());
  std::exit(2);
}

int popcount(u64 x) { return __builtin_popcountll(x); }

Instance buildInstance(int n, int r) {
  Instance in;
  in.n = n;
  in.r = r;
  std::vector<char> composite(n + 1, 0);
  for (int p = 2; p <= n; ++p) {
    if (composite[p]) continue;
    in.primes.push_back(p);
    for (long long q = 1LL * p * p; q <= n; q += p) composite[q] = 1;
  }
  if (in.primes.size() > 64) die("more than 64 primes");
  if (r < 0 || r > (int)in.primes.size()) die("r out of range");
  in.support.assign(n + 1, 0);
  in.classOf.assign(n + 1, -1);
  std::map<u64, int> indexOfMask;
  for (int m = 1; m <= n; ++m) {
    u64 mask = 0;
    for (size_t i = 0; i < in.primes.size(); ++i)
      if (m % in.primes[i] == 0) mask |= u64{1} << i;
    in.support[m] = mask;
    if (popcount(mask) > r) {
      in.forcedElems.push_back(m);
      continue;
    }
    auto [it, inserted] = indexOfMask.try_emplace(mask, (int)in.classMask.size());
    if (inserted) {
      in.classMask.push_back(mask);
      in.classElems.emplace_back();
    }
    in.classOf[m] = it->second;
    in.classElems[it->second].push_back(m);
  }
  int nextVar = 0;
  in.classVars.resize(in.classMask.size());
  for (size_t c = 0; c < in.classMask.size(); ++c)
    for (size_t j = 0; j < in.classElems[c].size(); ++j) in.classVars[c].push_back(++nextVar);
  in.elementVars = nextVar;
  return in;
}

class Encoder {
 public:
  Encoder(CaDiCaL::Solver& solver, int lastUsedVar) : solver_(solver), lastVar_(lastUsedVar) {}

  int fresh() { return ++lastVar_; }

  void clause(const Clause& literals) {
    if (selector_ != 0) solver_.add(-selector_);
    for (int lit : literals) solver_.add(lit);
    solver_.add(0);
    if (record_ != nullptr && selector_ == 0) record_->push_back(literals);
  }

  void record(std::vector<Clause>* sink) { record_ = sink; }

  int lastVar() const { return lastVar_; }

  void setSelector(int selector) { selector_ = selector; }

 private:
  CaDiCaL::Solver& solver_;
  int lastVar_;
  int selector_ = 0;
  std::vector<Clause>* record_ = nullptr;
};

void atMostSequential(Encoder& enc, const std::vector<int>& lits, int bound) {
  const int m = (int)lits.size();
  if (m <= bound) return;
  if (bound == 0) {
    for (int lit : lits) enc.clause({-lit});
    return;
  }
  std::vector<int> prev(bound);
  for (auto& v : prev) v = enc.fresh();
  enc.clause({-lits[0], prev[0]});
  for (int j = 1; j < bound; ++j) enc.clause({-prev[j]});
  for (int i = 1; i < m - 1; ++i) {
    std::vector<int> cur(bound);
    for (auto& v : cur) v = enc.fresh();
    enc.clause({-lits[i], cur[0]});
    enc.clause({-prev[0], cur[0]});
    for (int j = 1; j < bound; ++j) {
      enc.clause({-lits[i], -prev[j - 1], cur[j]});
      enc.clause({-prev[j], cur[j]});
    }
    enc.clause({-lits[i], -prev[bound - 1]});
    prev.swap(cur);
  }
  enc.clause({-lits[m - 1], -prev[bound - 1]});
}

Unary countSequential(Encoder& enc, const std::vector<int>& lits) {
  Unary prev;
  for (size_t i = 0; i < lits.size(); ++i) {
    Unary cur(i + 1);
    for (auto& v : cur) v = enc.fresh();
    for (size_t j = 0; j <= i; ++j) {
      if (j < prev.size()) enc.clause({-prev[j], cur[j]});
      if (j == 0) enc.clause({-lits[i], cur[0]});
      else enc.clause({-lits[i], -prev[j - 1], cur[j]});
    }
    prev.swap(cur);
  }
  return prev;
}

std::vector<int> elementVarsAscending(const Instance& in, u64 cut, bool restrictToCut) {
  std::vector<int> vars;
  for (int m = 1; m <= in.n; ++m) {
    const int c = in.classOf[m];
    if (c < 0) continue;
    if (restrictToCut && (in.classMask[c] & ~cut) != 0) continue;
    const auto& elems = in.classElems[c];
    const size_t j = std::find(elems.begin(), elems.end(), m) - elems.begin();
    vars.push_back(in.classVars[c][j]);
  }
  return vars;
}

void addOrdering(const Instance& in, Encoder& enc) {
  for (const auto& vars : in.classVars)
    for (size_t j = 1; j < vars.size(); ++j) enc.clause({-vars[j], vars[j - 1]});
}

Unary addGlobalCounter(const Instance& in, Encoder& enc) {
  std::vector<int> negated;
  for (int v : elementVarsAscending(in, 0, false)) negated.push_back(-v);
  return countSequential(enc, negated);
}

void addCut(const Instance& in, Encoder& enc, u64 cut) {
  atMostSequential(enc, elementVarsAscending(in, cut, true), in.r);
}

void addLexGeq(Encoder& enc, const Unary& a, const Unary& b) {
  if (a.size() != b.size()) die("lex vectors of different length");
  int prefixEqual = 0;
  for (size_t t = 0; t < a.size(); ++t) {
    Clause step;
    if (prefixEqual != 0) step.push_back(-prefixEqual);
    step.push_back(a[t]);
    step.push_back(-b[t]);
    enc.clause(step);
    if (t + 1 == a.size()) break;
    const int equalNow = enc.fresh();
    Clause bothTrue{-a[t], -b[t], equalNow};
    Clause bothFalse{a[t], b[t], equalNow};
    if (prefixEqual != 0) {
      bothTrue.push_back(-prefixEqual);
      bothFalse.push_back(-prefixEqual);
    }
    enc.clause(bothTrue);
    enc.clause(bothFalse);
    prefixEqual = equalNow;
  }
}

Unary primeBlock(const Instance& in, int p) {
  Unary block;
  std::vector<char> seen(in.classMask.size(), 0);
  for (int u = 1; u <= in.n / p; ++u) {
    const int c = in.classOf[p * u];
    if (c < 0 || seen[c]) continue;
    seen[c] = 1;
    block.insert(block.end(), in.classVars[c].begin(), in.classVars[c].end());
  }
  return block;
}

std::vector<std::vector<int>> interchangeableGroups(const Instance& in) {
  std::map<int, std::vector<int>> byQuotient;
  for (int p : in.primes)
    if (1LL * p * p > in.n) byQuotient[in.n / p].push_back(p);
  std::vector<std::vector<int>> groups;
  for (auto& [quotient, members] : byQuotient)
    if (members.size() > 1) groups.push_back(members);
  return groups;
}

void addSymmetryBreaking(const Instance& in, Encoder& enc) {
  for (const auto& group : interchangeableGroups(in))
    for (size_t i = 0; i + 1 < group.size(); ++i)
      addLexGeq(enc, primeBlock(in, group[i]), primeBlock(in, group[i + 1]));
}

void addDominance(const Instance& in, Encoder& enc) {
  for (size_t low = 0; low < in.classMask.size(); ++low)
    for (size_t high = 0; high < in.classMask.size(); ++high) {
      const u64 a = in.classMask[low];
      const u64 b = in.classMask[high];
      if (a == b || (a & ~b) != 0) continue;
      enc.clause({-in.classVars[low].front(), in.classVars[high].back()});
    }
}

struct BaseModel {
  Unary missingCounter;
  int capacity;

  int sizeAtLeast(int target) const { return -missingCounter[capacity - target]; }
};

BaseModel addBase(const Instance& in, Encoder& enc, const Options& opt) {
  addOrdering(in, enc);
  BaseModel model{addGlobalCounter(in, enc), in.elementVars};
  if (opt.symmetryBreaking) addSymmetryBreaking(in, enc);
  if (opt.dominance) addDominance(in, enc);
  return model;
}

struct Weighted {
  u64 mask;
  long long weight;
};

class MaxCover {
 public:
  MaxCover(const std::vector<Weighted>& items, int r) : items_(items), r_(r) {
    long long scale = 1;
    for (int d = 2; d <= std::max(r, 1); ++d) scale = std::lcm(scale, (long long)d);
    scale_ = scale;
    std::vector<long long> load(64, 0);
    u64 relevant = 0;
    for (const auto& it : items_) {
      relevant |= it.mask;
      for (u64 b = it.mask; b; b &= b - 1) load[__builtin_ctzll(b)] += it.weight;
    }
    for (u64 b = relevant; b; b &= b - 1) order_.push_back(__builtin_ctzll(b));
    std::stable_sort(order_.begin(), order_.end(), [&](int x, int y) { return load[x] > load[y]; });
  }

  bool findAbove(long long threshold, u64& bestSet, long long& bestValue, long long& nodes) {
    best_ = threshold;
    found_ = false;
    nodes_ = 0;
    search(0, 0, 0, 0);
    nodes += nodes_;
    if (!found_) return false;
    bestSet = bestSet_;
    bestValue = best_;
    return true;
  }

 private:
  long long coverage(u64 set) const {
    long long total = 0;
    for (const auto& it : items_)
      if ((it.mask & ~set) == 0) total += it.weight;
    return total;
  }

  long long scaledGainBound(u64 set, u64 excluded, int budget) {
    long long gain[64] = {0};
    for (const auto& it : items_) {
      const u64 rest = it.mask & ~set;
      if (rest == 0 || (it.mask & excluded) != 0) continue;
      const int missing = popcount(rest);
      if (missing > budget) continue;
      const long long share = it.weight * (scale_ / missing);
      for (u64 b = rest; b; b &= b - 1) gain[__builtin_ctzll(b)] += share;
    }
    std::vector<long long> values;
    for (int bit : order_)
      if (gain[bit] > 0) values.push_back(gain[bit]);
    if ((int)values.size() > budget) {
      std::nth_element(values.begin(), values.begin() + budget, values.end(), std::greater<long long>());
      values.resize(budget);
    }
    return std::accumulate(values.begin(), values.end(), 0LL);
  }

  void search(size_t pos, u64 set, int count, u64 excluded) {
    ++nodes_;
    const long long cov = coverage(set);
    if (cov > best_) {
      best_ = cov;
      bestSet_ = set;
      found_ = true;
    }
    if (count == r_ || pos == order_.size()) return;
    const long long bound = cov * scale_ + scaledGainBound(set, excluded, r_ - count);
    if (bound < (best_ + 1) * scale_) return;
    const u64 bit = u64{1} << order_[pos];
    search(pos + 1, set | bit, count + 1, excluded);
    search(pos + 1, set, count, excluded | bit);
  }

  const std::vector<Weighted>& items_;
  int r_;
  long long scale_ = 1;
  std::vector<int> order_;
  long long best_ = 0;
  u64 bestSet_ = 0;
  bool found_ = false;
  long long nodes_ = 0;
};

u64 padCut(const Instance& in, u64 set) {
  while (popcount(set) < in.r) {
    long long bestGain = -1;
    int bestBit = -1;
    for (size_t i = 0; i < in.primes.size(); ++i) {
      const u64 bit = u64{1} << i;
      if (set & bit) continue;
      long long gain = 0;
      for (size_t c = 0; c < in.classMask.size(); ++c) {
        const u64 mask = in.classMask[c];
        if ((mask & ~(set | bit)) == 0 && (mask & ~set) != 0)
          gain += std::min<long long>(in.classElems[c].size(), in.r + 1);
      }
      if (gain > bestGain) {
        bestGain = gain;
        bestBit = (int)i;
      }
    }
    set |= u64{1} << bestBit;
  }
  return set;
}

std::vector<u64> findViolatedCuts(const Instance& in, const std::vector<int>& counts, int maxCuts,
                                  const std::set<u64>& known, long long& nodes) {
  std::vector<Weighted> items;
  for (size_t c = 0; c < counts.size(); ++c)
    if (counts[c] > 0) items.push_back({in.classMask[c], counts[c]});
  std::vector<u64> cuts;
  std::set<u64> batch;
  while ((int)cuts.size() < maxCuts && !items.empty()) {
    MaxCover search(items, in.r);
    u64 set = 0;
    long long value = 0;
    if (!search.findAbove(in.r, set, value, nodes)) break;
    const u64 cut = padCut(in, set);
    if (known.count(cut)) die("oracle returned a known cut");
    if (batch.insert(cut).second) cuts.push_back(cut);
    std::vector<Weighted> rest;
    for (const auto& it : items)
      if ((it.mask & ~set) != 0) rest.push_back(it);
    items.swap(rest);
  }
  return cuts;
}

bool nextCombination(u64& x) {
  const u64 lowest = x & (~x + 1);
  const u64 ripple = x + lowest;
  if (ripple == 0) return false;
  x = ripple | (((x ^ ripple) >> 2) / lowest);
  return true;
}

long long binomial(int total, int k) {
  long double value = 1;
  for (int i = 1; i <= k; ++i) value = value * (total - k + i) / i;
  return (long long)(value + 0.5);
}

long long selfCheckWitness(const Instance& in, const std::vector<int>& witness, long long limit) {
  std::vector<u64> masks;
  u64 relevant = 0;
  for (int a : witness)
    if (popcount(in.support[a]) <= in.r) {
      masks.push_back(in.support[a]);
      relevant |= in.support[a];
    }
  std::vector<int> bits;
  for (u64 b = relevant; b; b &= b - 1) bits.push_back(__builtin_ctzll(b));
  const int total = (int)bits.size();
  const int k = std::min(in.r, total);
  const long long sets = binomial(total, k);
  if (sets > limit) return -1;
  u64 local = k == 0 ? 0 : (u64{1} << k) - 1;
  long long checked = 0;
  while (true) {
    u64 set = 0;
    for (int i = 0; i < total; ++i)
      if (local >> i & 1) set |= u64{1} << bits[i];
    long long cov = 0;
    for (u64 m : masks)
      if ((m & ~set) == 0) ++cov;
    if (cov > in.r) die("self-check: witness violates a set");
    ++checked;
    if (k == 0 || k == total) break;
    if (!nextCombination(local) || local >= (u64{1} << total)) break;
  }
  if (checked != sets) die("self-check: enumeration count mismatch");
  return checked;
}

std::vector<int> countsFromModel(const Instance& in, CaDiCaL::Solver& solver) {
  std::vector<int> counts(in.classVars.size(), 0);
  for (size_t c = 0; c < in.classVars.size(); ++c)
    for (int v : in.classVars[c])
      if (solver.val(v) > 0) ++counts[c];
  return counts;
}

std::vector<int> witnessFromCounts(const Instance& in, const std::vector<int>& counts) {
  std::vector<int> witness = in.forcedElems;
  for (size_t c = 0; c < counts.size(); ++c)
    for (int j = 0; j < counts[c]; ++j) witness.push_back(in.classElems[c][j]);
  std::sort(witness.begin(), witness.end());
  return witness;
}

double secondsSince(std::chrono::steady_clock::time_point start) {
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

std::vector<u64> minimizeCuts(const Instance& in, const Options& opt, const std::vector<u64>& cuts, int target) {
  CaDiCaL::Solver solver;
  Encoder enc(solver, in.elementVars);
  const BaseModel model = addBase(in, enc, opt);
  std::vector<int> selectors;
  for (u64 cut : cuts) {
    const int selector = enc.fresh();
    selectors.push_back(selector);
    enc.setSelector(selector);
    addCut(in, enc, cut);
    enc.setSelector(0);
  }
  std::vector<size_t> active(cuts.size());
  std::iota(active.begin(), active.end(), 0);
  auto solveWith = [&](const std::vector<size_t>& subset) {
    solver.assume(model.sizeAtLeast(target));
    for (size_t i : subset) solver.assume(selectors[i]);
    return solver.solve();
  };
  auto failedOf = [&](const std::vector<size_t>& subset) {
    std::vector<size_t> core;
    for (size_t i : subset)
      if (solver.failed(selectors[i])) core.push_back(i);
    return core;
  };
  if (solveWith(active) != 20) die("minimization: cut set not refuting");
  active = failedOf(active);
  {
    const auto start = std::chrono::steady_clock::now();
    std::vector<size_t> kept;
    std::vector<size_t> pending = active;
    std::reverse(pending.begin(), pending.end());
    while (!pending.empty() && secondsSince(start) < opt.minimizeSeconds) {
      const size_t candidate = pending.back();
      pending.pop_back();
      std::vector<size_t> trial = kept;
      trial.insert(trial.end(), pending.begin(), pending.end());
      if (solveWith(trial) == 20) {
        std::vector<size_t> failed = failedOf(trial);
        std::set<size_t> failedSet(failed.begin(), failed.end());
        std::vector<size_t> remaining;
        for (size_t i : pending)
          if (failedSet.count(i)) remaining.push_back(i);
        pending.swap(remaining);
        std::vector<size_t> keptNow;
        for (size_t i : kept)
          if (failedSet.count(i)) keptNow.push_back(i);
        kept.swap(keptNow);
      } else {
        kept.push_back(candidate);
      }
    }
    kept.insert(kept.end(), pending.begin(), pending.end());
    active = kept;
    if (solveWith(active) != 20) die("minimization: minimized set not refuting");
  }
  std::sort(active.begin(), active.end());
  std::vector<u64> core;
  for (size_t i : active) core.push_back(cuts[i]);
  return core;
}

Result solve(int n, int r, const Options& opt) {
  const Instance in = buildInstance(n, r);
  Result res;
  res.n = n;
  res.r = r;
  const auto start = std::chrono::steady_clock::now();
  CaDiCaL::Solver solver;
  Encoder enc(solver, in.elementVars);
  std::vector<Clause> recorded;
  if (!opt.dumpPath.empty()) enc.record(&recorded);
  const BaseModel model = addBase(in, enc, opt);
  const int forced = (int)in.forcedElems.size();
  const int capacity = in.elementVars;
  int lowerBound = forced;
  std::vector<int> bestCounts(in.classVars.size(), 0);
  std::set<u64> known;
  std::vector<u64> cuts;
  int target = 0;
  while (true) {
    target = lowerBound + 1 - forced;
    if (target > capacity) break;
    solver.assume(model.sizeAtLeast(target));
    ++res.satCalls;
    const auto callStart = std::chrono::steady_clock::now();
    const int status = solver.solve();
    if (opt.verbose)
      std::fprintf(stderr, "  call %lld size>=%d cuts=%zu status=%d %.3fs\n", res.satCalls, lowerBound + 1, cuts.size(),
                   status, secondsSince(callStart));
    if (status == 20) break;
    if (status != 10) die("solver returned unknown");
    ++res.rounds;
    const std::vector<int> counts = countsFromModel(in, solver);
    const std::vector<u64> violated = findViolatedCuts(in, counts, opt.cutsPerRound, known, res.oracleNodes);
    if (violated.empty()) {
      const int size = forced + std::accumulate(counts.begin(), counts.end(), 0);
      if (size <= lowerBound) die("feasible model not larger than lower bound");
      lowerBound = size;
      bestCounts = counts;
      continue;
    }
    for (u64 cut : violated) {
      addCut(in, enc, cut);
      known.insert(cut);
      cuts.push_back(cut);
    }
    res.cutsAdded += (long long)violated.size();
  }
  res.M = lowerBound;
  if (!opt.dumpPath.empty() && target <= capacity) {
    std::ofstream dump(opt.dumpPath);
    dump << "p cnf " << enc.lastVar() << ' ' << recorded.size() + 1 << "\n";
    for (const auto& clause : recorded) {
      for (int lit : clause) dump << lit << ' ';
      dump << "0\n";
    }
    dump << model.sizeAtLeast(target) << " 0\n";
  }
  res.witness = witnessFromCounts(in, bestCounts);
  res.searchSeconds = secondsSince(start);
  if ((int)res.witness.size() != res.M) die("witness size mismatch");
  res.selfCheckSets = selfCheckWitness(in, res.witness, opt.selfCheckLimit);
  const auto minimizeStart = std::chrono::steady_clock::now();
  const bool minimize = target <= capacity && !cuts.empty() && opt.minimizeSeconds > 0;
  res.cuts = minimize ? minimizeCuts(in, opt, cuts, target) : cuts;
  if (target > capacity) res.cuts.clear();
  res.minimizeSeconds = secondsSince(minimizeStart);
  return res;
}

std::string outputPath(const std::string& dir, int n, int r) {
  char name[64];
  std::snprintf(name, sizeof name, "/n%03d_r%02d.txt", n, r);
  return dir + name;
}

std::string formatResult(const Result& res, const Instance& in) {
  std::ostringstream out;
  out << "n " << res.n << "\nr " << res.r << "\npi " << in.primes.size() << "\nM " << res.M << "\nwitness";
  for (int a : res.witness) out << ' ' << a;
  out << "\ncuts " << res.cuts.size() << "\n";
  for (u64 cut : res.cuts) {
    out << "cut";
    for (size_t i = 0; i < in.primes.size(); ++i)
      if (cut >> i & 1) out << ' ' << in.primes[i];
    out << "\n";
  }
  char stats[320];
  std::snprintf(stats, sizeof stats,
                "stats rounds=%lld sat_calls=%lld cuts_added=%lld oracle_nodes=%lld self_check_sets=%lld search_s=%.3f "
                "minimize_s=%.3f\n",
                res.rounds, res.satCalls, res.cutsAdded, res.oracleNodes, res.selfCheckSets, res.searchSeconds,
                res.minimizeSeconds);
  out << stats;
  return out.str();
}

void writeAtomically(const std::string& path, const std::string& content) {
  const std::string tmp = path + ".tmp";
  const int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd < 0) die("cannot open " + tmp);
  size_t written = 0;
  while (written < content.size()) {
    const ssize_t k = ::write(fd, content.data() + written, content.size() - written);
    if (k <= 0) die("write failed " + tmp);
    written += (size_t)k;
  }
  if (::fsync(fd) != 0) die("fsync failed " + tmp);
  ::close(fd);
  if (std::rename(tmp.c_str(), path.c_str()) != 0) die("rename failed " + path);
}

int readStoredM(const std::string& path) {
  std::ifstream file(path);
  if (!file) return -1;
  std::string key;
  long long value;
  while (file >> key) {
    if (key == "M" && file >> value) return (int)value;
    std::string rest;
    std::getline(file, rest);
  }
  return -1;
}

int runOne(int n, int r, const std::string& dir, const Options& opt) {
  const std::string path = outputPath(dir, n, r);
  const int stored = readStoredM(path);
  if (stored >= 0) return stored;
  const Result res = solve(n, r, opt);
  writeAtomically(path, formatResult(res, buildInstance(n, r)));
  std::fprintf(stderr, "n=%d r=%d M=%d cuts=%zu added=%lld rounds=%lld search=%.2fs minimize=%.2fs\n", n, r, res.M,
               res.cuts.size(), res.cutsAdded, res.rounds, res.searchSeconds, res.minimizeSeconds);
  return res.M;
}

int primeCount(int n) {
  int count = 0;
  for (int p = 2; p <= n; ++p) {
    bool prime = true;
    for (int d = 2; d * d <= p; ++d)
      if (p % d == 0) {
        prime = false;
        break;
      }
    count += prime;
  }
  return count;
}

void usage() {
  std::fprintf(stderr,
               "usage: solver one N R OUTDIR [options] | solver row N OUTDIR [options]\n"
               "options: --no-sbp --no-dominance --cuts-per-round K --minimize SECONDS --verbose --dump CNF\n");
  std::exit(2);
}

int main(int argc, char** argv) {
  if (argc < 4) usage();
  const std::string mode = argv[1];
  Options opt;
  std::vector<std::string> positional;
  for (int i = 2; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--no-sbp") opt.symmetryBreaking = false;
    else if (arg == "--no-dominance") opt.dominance = false;
    else if (arg == "--verbose") opt.verbose = true;
    else if (arg == "--dump" && i + 1 < argc) opt.dumpPath = argv[++i];
    else if (arg == "--cuts-per-round" && i + 1 < argc) opt.cutsPerRound = std::atoi(argv[++i]);
    else if (arg == "--minimize" && i + 1 < argc) opt.minimizeSeconds = std::atof(argv[++i]);
    else positional.push_back(arg);
  }
  if (mode == "one" && positional.size() == 3) {
    runOne(std::atoi(positional[0].c_str()), std::atoi(positional[1].c_str()), positional[2], opt);
    return 0;
  }
  if (mode == "row" && positional.size() == 2) {
    const int n = std::atoi(positional[0].c_str());
    const int pi = primeCount(n);
    for (int r = 0; r <= pi; ++r)
      if (runOne(n, r, positional[1], opt) <= pi) break;
    return 0;
  }
  usage();
}
