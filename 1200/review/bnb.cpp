#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

typedef unsigned __int128 Mask;

static int n_max;
static std::vector<int> primes;
static std::vector<long double> cost_of;
static std::vector<std::vector<Mask>> class_mask;
static long double limit_cost;
static int split_depth = -1;
static long long split_parts = 1;
static long long split_index = 0;
static long long split_counter = 0;
static long long nodes = 0;
static long long reported = 0;
static long long report_cap = 1000;
static std::vector<int> chosen_class;

static int popcount(Mask m) {
  return __builtin_popcountll((unsigned long long)m) + __builtin_popcountll((unsigned long long)(m >> 64));
}

static int lowest_bit(Mask m) {
  unsigned long long low = (unsigned long long)m;
  if (low) return __builtin_ctzll(low);
  return 64 + __builtin_ctzll((unsigned long long)(m >> 64));
}

static void report(long double cost, const std::vector<std::pair<int, int>> &extra) {
  reported++;
  std::printf("FOUND %.18Lf", cost);
  for (size_t i = 0; i < primes.size(); i++)
    if (chosen_class[i] >= 0) std::printf(" %d:%d", primes[i], chosen_class[i]);
  for (auto &e : extra) std::printf(" %d:%d", e.first, e.second);
  std::printf("\n");
  std::fflush(stdout);
  if (reported >= report_cap) {
    std::printf("CAP\n");
    std::exit(0);
  }
}

static int max_class_cover(int q_index, Mask uncovered, int uncovered_count) {
  const int q = primes[q_index];
  const std::vector<Mask> &masks = class_mask[q_index];
  if (uncovered_count < q) {
    int counts[128];
    int touched[128];
    int touched_count = 0;
    int best = 0;
    Mask rest = uncovered;
    while (rest) {
      const int bit = lowest_bit(rest);
      rest &= rest - 1;
      const int residue = (bit + 1) % q;
      bool seen = false;
      for (int t = 0; t < touched_count; t++)
        if (touched[t] == residue) { counts[t]++; best = std::max(best, counts[t]); seen = true; break; }
      if (!seen) {
        touched[touched_count] = residue;
        counts[touched_count] = 1;
        touched_count++;
        best = std::max(best, 1);
      }
    }
    return best;
  }
  int best = 0;
  for (int a = 0; a < q; a++) best = std::max(best, popcount(uncovered & masks[a]));
  return best;
}

static void search(int index, Mask uncovered, long double cost, int depth) {
  nodes++;
  if (!uncovered) {
    report(cost, {});
    return;
  }
  const int count = popcount(uncovered);
  const int remaining = (int)primes.size() - index;
  if (remaining <= 0) return;
  if (split_depth >= 0 && depth == split_depth) {
    const long long ticket = split_counter++;
    if (ticket % split_parts != split_index) return;
  }
  struct Item { long double ratio; int q; int capacity; };
  std::vector<Item> local;
  local.reserve(remaining);
  int capacity_total = 0;
  bool all_single = true;
  for (int q = index; q < (int)primes.size(); q++) {
    const int capacity = max_class_cover(q, uncovered, count);
    if (capacity == 0) continue;
    if (capacity > 1) all_single = false;
    capacity_total += capacity;
    local.push_back({cost_of[q] / capacity, q, capacity});
  }
  if (capacity_total < count) return;
  std::sort(local.begin(), local.end(), [](const Item &x, const Item &y) { return x.ratio < y.ratio || (x.ratio == y.ratio && x.q < y.q); });
  long double bound = 0;
  int need = count;
  for (auto &item : local) {
    if (item.capacity >= need) {
      bound += cost_of[item.q] * need / item.capacity;
      need = 0;
      break;
    }
    bound += cost_of[item.q];
    need -= item.capacity;
  }
  if (cost + bound >= limit_cost) return;
  if (all_single) {
    std::vector<std::pair<int, int>> extra;
    Mask rest = uncovered;
    long double total = cost;
    for (auto &item : local) {
      if (!rest) break;
      const int bit = lowest_bit(rest);
      rest &= rest - 1;
      extra.push_back({primes[item.q], (bit + 1) % primes[item.q]});
      total += cost_of[item.q];
    }
    report(total, extra);
    return;
  }
  const int p = primes[index];
  if (cost + cost_of[index] < limit_cost) {
    std::vector<std::pair<int, int>> options;
    if (count < p) {
      Mask rest = uncovered;
      std::vector<int> residues;
      while (rest) {
        const int bit = lowest_bit(rest);
        rest &= rest - 1;
        const int residue = (bit + 1) % p;
        if (std::find(residues.begin(), residues.end(), residue) == residues.end()) residues.push_back(residue);
      }
      for (int a : residues) options.push_back({-popcount(uncovered & class_mask[index][a]), a});
    } else {
      for (int a = 0; a < p; a++) {
        const int hit = popcount(uncovered & class_mask[index][a]);
        if (hit) options.push_back({-hit, a});
      }
    }
    std::sort(options.begin(), options.end());
    for (auto &option : options) {
      chosen_class[index] = option.second;
      search(index + 1, uncovered & ~class_mask[index][option.second], cost + cost_of[index], depth + 1);
    }
    chosen_class[index] = -1;
  }
  search(index + 1, uncovered, cost, depth + 1);
}

int main(int argc, char **argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: bnb N limit [--allowed p,q,...] [--split depth parts index] [--cap k]\n");
    return 1;
  }
  n_max = std::atoi(argv[1]);
  limit_cost = std::strtold(argv[2], nullptr);
  std::vector<int> allowed;
  for (int a = 3; a < argc; a++) {
    if (!std::strcmp(argv[a], "--allowed")) {
      std::string list = argv[++a];
      size_t start = 0;
      while (start < list.size()) {
        size_t end = list.find(',', start);
        if (end == std::string::npos) end = list.size();
        allowed.push_back(std::atoi(list.substr(start, end - start).c_str()));
        start = end + 1;
      }
    } else if (!std::strcmp(argv[a], "--split")) {
      split_depth = std::atoi(argv[++a]);
      split_parts = std::atoll(argv[++a]);
      split_index = std::atoll(argv[++a]);
    } else if (!std::strcmp(argv[a], "--cap")) {
      report_cap = std::atoll(argv[++a]);
    }
  }
  for (int c = 2; c <= n_max; c++) {
    bool is_prime = true;
    for (int d = 2; d * d <= c; d++)
      if (c % d == 0) { is_prime = false; break; }
    if (!is_prime) continue;
    if (!allowed.empty() && std::find(allowed.begin(), allowed.end(), c) == allowed.end()) continue;
    primes.push_back(c);
  }
  for (int p : primes) {
    cost_of.push_back(1.0L / p);
    std::vector<Mask> masks(p, 0);
    for (int n = 1; n <= n_max; n++) masks[n % p] |= (Mask)1 << (n - 1);
    class_mask.push_back(masks);
  }
  chosen_class.assign(primes.size(), -1);
  Mask all = 0;
  for (int n = 1; n <= n_max; n++) all |= (Mask)1 << (n - 1);
  const auto started = std::chrono::steady_clock::now();
  search(0, all, 0.0L, 0);
  const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
  std::printf("DONE nodes=%lld reported=%lld seconds=%.3f split_counter=%lld\n", nodes, reported, seconds, split_counter);
  return 0;
}
