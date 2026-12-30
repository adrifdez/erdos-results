#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

typedef unsigned __int128 Mask;

static const int kMaxPrimes = 40;
static int n_max;
static int prime_count;
static int primes[kMaxPrimes];
static long double cost_of[kMaxPrimes];
static int max_class_size[kMaxPrimes];
static Mask low_mask[kMaxPrimes];
static std::vector<Mask> class_mask[kMaxPrimes];
static int mirror_of[kMaxPrimes][128];
static long double limit_cost;
static bool use_symmetry = true;
static bool minimize_mode = false;
static bool use_pair_bound = true;
static bool use_exact_matching = false;
static int split_depth = -1;
static long long split_parts = 1;
static long long split_index = 0;
static long long split_counter = 0;
static long long nodes = 0;
static long long reported = 0;
static long long report_cap = 1000;
static int chosen_class[kMaxPrimes];

static inline int popcount(Mask m) {
  return __builtin_popcountll((unsigned long long)m) + __builtin_popcountll((unsigned long long)(m >> 64));
}

static inline int lowest_bit(Mask m) {
  unsigned long long low = (unsigned long long)m;
  if (low) return __builtin_ctzll(low);
  return 64 + __builtin_ctzll((unsigned long long)(m >> 64));
}

static void report(long double cost, const int *extra_primes, const int *extra_classes, int extra_count) {
  reported++;
  std::printf("FOUND %.18Lf", cost);
  for (int i = 0; i < prime_count; i++)
    if (chosen_class[i] >= 0) std::printf(" %d:%d", primes[i], chosen_class[i]);
  for (int e = 0; e < extra_count; e++) std::printf(" %d:%d", extra_primes[e], extra_classes[e]);
  std::printf("\n");
  std::fflush(stdout);
  if (minimize_mode && cost - 1e-13L < limit_cost) limit_cost = cost - 1e-13L;
  if (reported >= report_cap) {
    std::printf("CAP\n");
    std::exit(0);
  }
}

static inline int capacity_of(int index, Mask uncovered) {
  const int q = primes[index];
  const int size = max_class_size[index];
  if (size <= 8) {
    Mask at_least[10];
    at_least[0] = low_mask[index];
    for (int k = 1; k <= size; k++) at_least[k] = 0;
    for (int j = 0; j < size; j++) {
      const Mask term = (uncovered >> (j * q)) & low_mask[index];
      for (int k = j + 1; k >= 1; k--) at_least[k] |= at_least[k - 1] & term;
    }
    for (int k = size; k >= 1; k--)
      if (at_least[k]) return k;
    return 0;
  }
  int best = 0;
  const std::vector<Mask> &masks = class_mask[index];
  for (int a = 0; a < q; a++) {
    const int c = popcount(uncovered & masks[a]);
    if (c > best) best = c;
  }
  return best;
}

static bool augment(int x, const Mask *adjacency, Mask &visited, int *match_of_high) {
  Mask options = adjacency[x] & ~visited;
  while (options) {
    const int y = lowest_bit(options);
    options &= options - 1;
    visited |= (Mask)1 << y;
    if (match_of_high[y] < 0 || augment(match_of_high[y], adjacency, visited, match_of_high)) {
      match_of_high[y] = x;
      return true;
    }
  }
  return false;
}

static int maximum_matching(int index, Mask uncovered) {
  Mask adjacency[128];
  Mask lows = 0;
  for (int q = index; q < prime_count; q++) {
    if (max_class_size[q] > 2) continue;
    Mask pairs = uncovered & (uncovered >> primes[q]);
    while (pairs) {
      const int x = lowest_bit(pairs);
      pairs &= pairs - 1;
      if (!((lows >> x) & 1)) {
        adjacency[x] = 0;
        lows |= (Mask)1 << x;
      }
      adjacency[x] |= (Mask)1 << (x + primes[q]);
    }
  }
  int match_of_high[128];
  for (int y = 0; y < 128; y++) match_of_high[y] = -1;
  int size = 0;
  Mask rest = lows;
  while (rest) {
    const int x = lowest_bit(rest);
    rest &= rest - 1;
    Mask visited = 0;
    if (augment(x, adjacency, visited, match_of_high)) size++;
  }
  return size;
}

struct Item {
  long double ratio;
  int index;
  int capacity;
};

static void search(int index, Mask uncovered, long double cost, int depth, bool symmetric) {
  nodes++;
  if (!uncovered) {
    report(cost, nullptr, nullptr, 0);
    return;
  }
  if (index >= prime_count) return;
  if (split_depth >= 0 && depth == split_depth) {
    const long long ticket = split_counter++;
    if (ticket % split_parts != split_index) return;
  }
  const int count = popcount(uncovered);
  Item items[kMaxPrimes];
  int item_count = 0;
  int capacity_total = 0;
  bool all_single = true;
  for (int q = index; q < prime_count; q++) {
    const int capacity = capacity_of(q, uncovered);
    if (capacity == 0) continue;
    if (capacity > 1) all_single = false;
    capacity_total += capacity;
    items[item_count++] = {cost_of[q] / capacity, q, capacity};
  }
  if (capacity_total < count) return;
  std::sort(items, items + item_count, [](const Item &x, const Item &y) {
    return x.ratio < y.ratio || (x.ratio == y.ratio && x.index < y.index);
  });
  long double bound = 0;
  int need = count;
  for (int t = 0; t < item_count && need > 0; t++) {
    if (items[t].capacity >= need) {
      bound += cost_of[items[t].index] * need / items[t].capacity;
      need = 0;
      break;
    }
    bound += cost_of[items[t].index];
    need -= items[t].capacity;
  }
  if (cost + bound >= limit_cost) return;
  if (use_pair_bound) {
    long double large_costs[kMaxPrimes];
    int large_count = 0;
    int large_pair_count = 0;
    Item medium[kMaxPrimes];
    int medium_count = 0;
    Mask low_side = 0;
    Mask high_side = 0;
    for (int t = 0; t < item_count; t++) {
      const int q = items[t].index;
      if (max_class_size[q] <= 2) {
        large_costs[large_count++] = cost_of[q];
        if (items[t].capacity == 2) {
          large_pair_count++;
          const Mask pairs = uncovered & (uncovered >> primes[q]);
          low_side |= pairs;
          high_side |= pairs << primes[q];
        }
      } else {
        medium[medium_count++] = items[t];
      }
    }
    std::sort(large_costs, large_costs + large_count);
    int matching_bound = std::min(std::min(popcount(low_side), popcount(high_side)), large_pair_count);
    if (use_exact_matching && matching_bound > 0) {
      matching_bound = std::min(maximum_matching(index, uncovered), large_pair_count);
    }
    long double best = 1e30L;
    long double prefix = 0;
    for (int k = 0; k <= large_count; k++) {
      if (k > 0) prefix += large_costs[k - 1];
      if (cost + prefix >= limit_cost) break;
      const int covered_by_large = k + std::min(matching_bound, k);
      int need_medium = count - covered_by_large;
      long double medium_cost = 0;
      for (int t = 0; t < medium_count && need_medium > 0; t++) {
        if (medium[t].capacity >= need_medium) {
          medium_cost += cost_of[medium[t].index] * need_medium / medium[t].capacity;
          need_medium = 0;
          break;
        }
        medium_cost += cost_of[medium[t].index];
        need_medium -= medium[t].capacity;
      }
      if (need_medium > 0) continue;
      if (prefix + medium_cost < best) best = prefix + medium_cost;
    }
    if (cost + best >= limit_cost) return;
  }
  if (all_single) {
    int extra_primes[kMaxPrimes];
    int extra_classes[kMaxPrimes];
    int extra_count = 0;
    Mask rest = uncovered;
    long double total = cost;
    for (int t = 0; t < item_count && rest; t++) {
      const int bit = lowest_bit(rest);
      rest &= rest - 1;
      extra_primes[extra_count] = primes[items[t].index];
      extra_classes[extra_count] = (bit + 1) % primes[items[t].index];
      extra_count++;
      total += cost_of[items[t].index];
    }
    report(total, extra_primes, extra_classes, extra_count);
    return;
  }
  const int p = primes[index];
  if (cost + cost_of[index] < limit_cost) {
    std::pair<int, int> options[128];
    int option_count = 0;
    for (int a = 0; a < p; a++) {
      const int hit = popcount(uncovered & class_mask[index][a]);
      if (!hit) continue;
      if (use_symmetry && symmetric && mirror_of[index][a] < a) continue;
      options[option_count++] = {-hit, a};
    }
    std::sort(options, options + option_count);
    for (int o = 0; o < option_count; o++) {
      const int a = options[o].second;
      chosen_class[index] = a;
      const bool still_symmetric = symmetric && mirror_of[index][a] == a;
      search(index + 1, uncovered & ~class_mask[index][a], cost + cost_of[index], depth + 1, still_symmetric);
    }
    chosen_class[index] = -1;
  }
  search(index + 1, uncovered, cost, depth + 1, symmetric);
}

int main(int argc, char **argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: bnb4 N limit [--allowed p,q,...] [--split depth parts index] [--cap k] [--no-symmetry] [--minimize] [--no-pair-bound] [--matching]\n");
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
    } else if (!std::strcmp(argv[a], "--no-symmetry")) {
      use_symmetry = false;
    } else if (!std::strcmp(argv[a], "--minimize")) {
      minimize_mode = true;
    } else if (!std::strcmp(argv[a], "--no-pair-bound")) {
      use_pair_bound = false;
    } else if (!std::strcmp(argv[a], "--matching")) {
      use_exact_matching = true;
    }
  }
  if (n_max < 2 || n_max > 127) return 1;
  prime_count = 0;
  for (int c = 2; c <= n_max; c++) {
    bool is_prime = true;
    for (int d = 2; d * d <= c; d++)
      if (c % d == 0) { is_prime = false; break; }
    if (!is_prime) continue;
    if (!allowed.empty() && std::find(allowed.begin(), allowed.end(), c) == allowed.end()) continue;
    primes[prime_count++] = c;
  }
  for (int i = 0; i < prime_count; i++) {
    const int p = primes[i];
    cost_of[i] = 1.0L / p;
    max_class_size[i] = (n_max + p - 1) / p;
    low_mask[i] = 0;
    for (int b = 0; b < p && b < n_max; b++) low_mask[i] |= (Mask)1 << b;
    class_mask[i].assign(p, 0);
    for (int n = 1; n <= n_max; n++) class_mask[i][n % p] |= (Mask)1 << (n - 1);
    for (int a = 0; a < p; a++) mirror_of[i][a] = (((n_max + 1 - a) % p) + p) % p;
    chosen_class[i] = -1;
  }
  Mask all = 0;
  for (int n = 1; n <= n_max; n++) all |= (Mask)1 << (n - 1);
  const auto started = std::chrono::steady_clock::now();
  search(0, all, 0.0L, 0, true);
  const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
  std::printf("DONE nodes=%lld reported=%lld seconds=%.3f split_counter=%lld\n", nodes, reported, seconds, split_counter);
  return 0;
}
