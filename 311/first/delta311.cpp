#include <gmpxx.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

using std::vector;

static vector<int> primes_up_to(int limit) {
  vector<char> composite(limit + 1, 0);
  vector<int> primes;
  for (int i = 2; i <= limit; ++i) {
    if (composite[i]) continue;
    primes.push_back(i);
    for (long j = (long)i * i; j <= limit; j += i) composite[j] = 1;
  }
  return primes;
}

static int largest_prime_factor(int n) {
  int best = 1;
  for (int d = 2; (long)d * d <= n; ++d)
    while (n % d == 0) {
      best = d;
      n /= d;
    }
  return n > 1 ? std::max(best, n) : best;
}

static double log10_mpz(const mpz_class &x) {
  long exponent = 0;
  double mantissa = mpz_get_d_2exp(&exponent, x.get_mpz_t());
  return std::log10(mantissa) + exponent * std::log10(2.0);
}

struct Option {
  mpz_class units;
  uint32_t mask;
  uint64_t small;
  uint64_t residue;
};

struct Level {
  int prime = 0;
  unsigned long modulus = 0;
  vector<int> members;
  bool eligible = true;
  bool in_split = false;
  bool affected = false;
  unsigned long unit_inverse = 0;
  mpz_class level_max;
  mpz_class unit;
  vector<vector<Option>> by_residue;
  vector<int> double_positions;
  vector<vector<vector<Option>>> by_pattern;
  mpz_class below_max;
  vector<mpz_class> subset_mod_p;
  vector<uint64_t> subset_fixed;
};

struct Candidate {
  mpz_class gap;
  mpz_class d;
  uint64_t code_a;
  uint64_t code_b;
};

static int n_max;
static mpz_class lcm_all, lcm_smooth, smooth_unit, split_modulus, width;
static vector<Level> levels;
static vector<int> split_a, split_b, search_order;
static vector<int> smooth_members;
static vector<uint64_t> smooth_weights;
static uint64_t smooth_total = 0;
static vector<uint64_t> smooth_bits;
static vector<uint8_t> smooth_first;
static long long node_limit = 2000000000LL;
static double max_split_bits = 50;
static long long nodes = 0;
static vector<uint32_t> chosen_masks;
static vector<const vector<Option> *> forced_bucket;
static vector<std::pair<int, int>> doubles;
static mpz_class last_step;
static long long fast_checks = 0;
static vector<mpz_class> rest_low, rest_high;
static vector<long long> depth_nodes;

static void build_levels() {
  lcm_all = 1;
  for (int n = 1; n <= n_max; ++n) mpz_lcm_ui(lcm_all.get_mpz_t(), lcm_all.get_mpz_t(), n);
  for (int q : primes_up_to(n_max)) {
    if (q < 11) continue;
    Level level;
    level.prime = q;
    unsigned long power = q;
    while (power * q <= (unsigned long)n_max) power *= q;
    level.modulus = power;
    for (int n = q; n <= n_max; n += q) {
      if (largest_prime_factor(n) == q)
        level.members.push_back(n);
      else
        level.eligible = false;
    }
    level.affected = !level.eligible;
    levels.push_back(level);
  }
  lcm_smooth = lcm_all;
  for (auto &level : levels) lcm_smooth /= level.modulus;
  smooth_unit = lcm_all / lcm_smooth;
  for (int n = 1; n <= n_max; ++n)
    if (largest_prime_factor(n) <= 7) smooth_members.push_back(n);
}

static void choose_split(double margin_digits) {
  double needed = log10_mpz(2 * width) + margin_digits;
  vector<int> order;
  for (int i = 0; i < (int)levels.size(); ++i)
    if (levels[i].eligible && levels[i].members.size() <= 20) order.push_back(i);
  std::sort(order.begin(), order.end(), [](int x, int y) {
    double rx = std::ldexp(1.0, levels[x].members.size()) / levels[x].modulus;
    double ry = std::ldexp(1.0, levels[y].members.size()) / levels[y].modulus;
    return rx < ry;
  });
  double have = 0, subset_bits = 0;
  split_modulus = 1;
  for (int i : order) {
    if (have >= needed && subset_bits * std::log10(2.0) + log10_mpz(2 * width) - have < 3.0) break;
    if (have >= needed && subset_bits + levels[i].members.size() > max_split_bits) break;
    subset_bits += levels[i].members.size();
    if (std::ldexp(1.0, levels[i].members.size()) >= levels[i].modulus) break;
    levels[i].in_split = true;
    have += std::log10((double)levels[i].modulus);
    split_modulus *= levels[i].modulus;
  }
  if (split_modulus <= 2 * width) {
    fprintf(stderr, "split modulus too small\n");
    exit(2);
  }
  vector<int> chosen;
  for (int i = 0; i < (int)levels.size(); ++i)
    if (levels[i].in_split) chosen.push_back(i);
  std::sort(chosen.begin(), chosen.end(), [](int x, int y) { return levels[x].members.size() > levels[y].members.size(); });
  double size_a = 0, size_b = 0;
  for (int i : chosen) {
    double bits = levels[i].members.size();
    if (size_b <= size_a) {
      split_b.push_back(i);
      size_b += bits;
    } else {
      split_a.push_back(i);
      size_a += bits;
    }
  }
  for (int i = (int)levels.size() - 1; i >= 0; --i)
    if (!levels[i].in_split) search_order.push_back(i);
  printf("split primes %zu (a %zu, b %zu), log10 P %.2f, log10 2W %.2f, log2 sizes a %.0f b %.0f\n", chosen.size(),
         split_a.size(), split_b.size(), log10_mpz(split_modulus), log10_mpz(2 * width), size_a, size_b);
}

static uint64_t residue_modulus = 2116800;
static size_t residue_words = 0;
static std::deque<vector<uint64_t>> residue_sets;
static std::map<std::pair<const vector<Option> *, int>, int> residue_ids;
static size_t residue_cache_cap = 4096;
static vector<const vector<uint64_t> *> reach;
static vector<vector<uint64_t>> reach_scratch;
static long long residue_rejects = 0;

static void rotate_or(vector<uint64_t> &dst, const vector<uint64_t> &src, uint64_t shift) {
  size_t word_shift = shift / 64, bit_shift = shift % 64;
  for (size_t i = 0; i < residue_words; ++i) {
    uint64_t value = src[i] << bit_shift;
    if (bit_shift) value |= src[(i + residue_words - 1) % residue_words] >> (64 - bit_shift);
    dst[(i + word_shift) % residue_words] |= value;
  }
}

static void residue_sumset(vector<uint64_t> &out, const vector<uint64_t> &below, const Level &level, const vector<Option> &bucket) {
  uint64_t unit_mod = mpz_fdiv_ui(level.unit.get_mpz_t(), residue_modulus);
  vector<uint64_t> shifts;
  for (const Option &o : bucket) shifts.push_back((unsigned __int128)o.residue * unit_mod % residue_modulus);
  std::sort(shifts.begin(), shifts.end());
  shifts.erase(std::unique(shifts.begin(), shifts.end()), shifts.end());
  out.assign(residue_words, 0);
  for (uint64_t s : shifts) rotate_or(out, below, s);
}

static void build_residue_base() {
  residue_words = residue_modulus / 64;
  vector<uint64_t> base(residue_words, 0);
  uint64_t multiplier = mpz_fdiv_ui(smooth_unit.get_mpz_t(), residue_modulus);
  for (size_t w = 0; w < smooth_bits.size(); ++w) {
    uint64_t word = smooth_bits[w];
    while (word) {
      uint64_t b = (uint64_t)w * 64 + __builtin_ctzll(word);
      word &= word - 1;
      if (b > smooth_total) break;
      uint64_t res = (unsigned __int128)b * multiplier % residue_modulus;
      base[res / 64] |= (uint64_t)1 << (res % 64);
    }
  }
  residue_sets.clear();
  residue_ids.clear();
  residue_sets.push_back(std::move(base));
}

static bool residue_allowed(const vector<uint64_t> &set, const mpz_class &value) {
  uint64_t res = mpz_fdiv_ui(value.get_mpz_t(), residue_modulus);
  return set[res / 64] >> (res % 64) & 1;
}

static void prepare_reach() {
  size_t depth_count = search_order.size();
  reach.assign(depth_count + 1, nullptr);
  reach_scratch.resize(depth_count + 1);
  if (residue_sets.size() > residue_cache_cap) {
    vector<uint64_t> base = std::move(residue_sets[0]);
    residue_sets.clear();
    residue_ids.clear();
    residue_sets.push_back(std::move(base));
  }
  reach[depth_count] = &residue_sets[0];
  int below_id = 0;
  for (int depth = (int)depth_count - 1; depth >= 0; --depth) {
    const vector<Option> &bucket = *forced_bucket[depth];
    const Level &level = levels[search_order[depth]];
    if (below_id >= 0 && bucket.size() > 16) {
      auto key = std::make_pair(&bucket, below_id);
      auto found = residue_ids.find(key);
      if (found == residue_ids.end()) {
        vector<uint64_t> made;
        residue_sumset(made, residue_sets[below_id], level, bucket);
        residue_sets.push_back(std::move(made));
        found = residue_ids.emplace(key, (int)residue_sets.size() - 1).first;
      }
      below_id = found->second;
      reach[depth] = &residue_sets[below_id];
    } else {
      residue_sumset(reach_scratch[depth], *reach[depth + 1], level, bucket);
      reach[depth] = &reach_scratch[depth];
      below_id = -1;
    }
  }
}

static void build_split_tables() {
  mpz_class two64 = mpz_class(1) << 64;
  for (int i : split_a) {
    Level &level = levels[i];
    size_t count = (size_t)1 << level.members.size();
    level.subset_mod_p.resize(count);
    level.subset_fixed.resize(count);
    for (size_t mask = 0; mask < count; ++mask) {
      mpz_class total = 0;
      for (size_t k = 0; k < level.members.size(); ++k)
        if (mask >> k & 1) total += lcm_all / level.members[k];
      total %= split_modulus;
      level.subset_mod_p[mask] = total;
      mpz_class fixed = (total * two64) / split_modulus;
      level.subset_fixed[mask] = mpz_get_ui(fixed.get_mpz_t());
    }
  }
  for (int i : split_b) {
    Level &level = levels[i];
    size_t count = (size_t)1 << level.members.size();
    level.subset_mod_p.resize(count);
    level.subset_fixed.resize(count);
    for (size_t mask = 0; mask < count; ++mask) {
      mpz_class total = 0;
      for (size_t k = 0; k < level.members.size(); ++k)
        if (mask >> k & 1) total += lcm_all / level.members[k];
      total %= split_modulus;
      level.subset_mod_p[mask] = total;
      mpz_class fixed = (total * two64) / split_modulus;
      level.subset_fixed[mask] = mpz_get_ui(fixed.get_mpz_t());
    }
  }
}

static void build_search_tables() {
  mpz_class running_max = 0;
  for (size_t k = 0; k < smooth_members.size(); ++k) running_max += lcm_all / smooth_members[k];
  for (int idx = (int)search_order.size() - 1; idx >= 0; --idx) {
    Level &level = levels[search_order[idx]];
    level.below_max = running_max;
    for (int n : level.members) running_max += lcm_all / n;
  }
  for (int idx : search_order) {
    Level &level = levels[idx];
    level.unit = 1;
    for (auto &other : levels)
      if (other.prime > level.prime) level.unit *= other.modulus;
    for (size_t k = 0; k < level.members.size(); ++k)
      if (largest_prime_factor(level.members[k] / level.prime) >= 11 ||
          [&]() {
            int m = level.members[k];
            for (int p = 11; p < level.prime; ++p)
              if (m % p == 0 && largest_prime_factor(p) == p) return true;
            return false;
          }())
        level.double_positions.push_back((int)k);
    level.by_pattern.assign((size_t)1 << level.double_positions.size(), vector<vector<Option>>(level.modulus));
    size_t count = (size_t)1 << level.members.size();
    vector<mpz_class> member_units;
    for (int n : level.members) member_units.push_back(lcm_all / (level.unit * n));
    for (size_t mask = 0; mask < count; ++mask) {
      mpz_class total = 0;
      for (size_t k = 0; k < level.members.size(); ++k)
        if (mask >> k & 1) total += member_units[k];
      unsigned long residue = mpz_fdiv_ui(total.get_mpz_t(), level.modulus);
      size_t pattern = 0;
      for (size_t d = 0; d < level.double_positions.size(); ++d)
        if (mask >> level.double_positions[d] & 1) pattern |= (size_t)1 << d;
      level.by_pattern[pattern][residue].push_back({total, (uint32_t)mask, total.fits_ulong_p() ? mpz_get_ui(total.get_mpz_t()) : UINT64_MAX, mpz_fdiv_ui(total.get_mpz_t(), residue_modulus)});
    }
    for (auto &table : level.by_pattern)
      for (auto &bucket : table)
        std::sort(bucket.begin(), bucket.end(), [](const Option &x, const Option &y) { return x.units < y.units; });
    level.level_max = 0;
    for (int n : level.members) level.level_max += lcm_all / n;
    mpz_class unit_mod = level.unit % level.modulus, inverse;
    mpz_invert(inverse.get_mpz_t(), unit_mod.get_mpz_t(), mpz_class(level.modulus).get_mpz_t());
    level.unit_inverse = mpz_get_ui(inverse.get_mpz_t());
  }
}

static void build_smooth_bitmap() {
  for (int n : smooth_members) {
    mpz_class weight = lcm_smooth / n;
    smooth_weights.push_back(mpz_get_ui(weight.get_mpz_t()));
    smooth_total += smooth_weights.back();
  }
  size_t words = smooth_total / 64 + 2;
  smooth_bits.assign(words, 0);
  smooth_first.assign(smooth_total + 1, 255);
  smooth_bits[0] = 1;
  smooth_first[0] = 254;
  uint64_t reach = 0;
  for (size_t item = 0; item < smooth_weights.size(); ++item) {
    uint64_t shift = smooth_weights[item];
    uint64_t word_shift = shift / 64, bit_shift = shift % 64;
    uint64_t top_word = (reach + shift) / 64;
    for (int64_t w = (int64_t)top_word; w >= (int64_t)word_shift; --w) {
      uint64_t source = (uint64_t)w - word_shift;
      uint64_t shifted = smooth_bits[source] << bit_shift;
      if (bit_shift && source > 0) shifted |= smooth_bits[source - 1] >> (64 - bit_shift);
      uint64_t fresh = shifted & ~smooth_bits[w];
      while (fresh) {
        int b = __builtin_ctzll(fresh);
        uint64_t position = (uint64_t)w * 64 + b;
        if (position <= smooth_total) smooth_first[position] = (uint8_t)item;
        fresh &= fresh - 1;
      }
      smooth_bits[w] |= shifted;
    }
    reach += shift;
  }
}

static bool smooth_has(const mpz_class &value) {
  if (value < 0 || value > smooth_total) return false;
  uint64_t v = mpz_get_ui(value.get_mpz_t());
  return smooth_bits[v / 64] >> (v % 64) & 1;
}

struct Sumset {
  uint64_t base = 0;
  uint64_t span = 0;
  vector<uint64_t> shifts;
  vector<uint64_t> bits;
};

static std::unordered_map<const vector<Option> *, Sumset> sumset_cache;
static size_t sumset_bytes = 0;
static size_t sumset_cap_bytes = (size_t)16 << 30;
static long long sumsets_built = 0;
static uint64_t step_small = 0;
static bool use_pair = false;

static const Sumset &sumset_for(const vector<Option> &bucket) {
  auto found = sumset_cache.find(&bucket);
  if (found != sumset_cache.end()) return found->second;
  Sumset made;
  made.base = mpz_get_ui(bucket.front().units.get_mpz_t());
  for (const Option &option : bucket) {
    uint64_t units = mpz_get_ui(option.units.get_mpz_t());
    made.shifts.push_back((units - made.base) / step_small);
  }
  std::sort(made.shifts.begin(), made.shifts.end());
  made.shifts.erase(std::unique(made.shifts.begin(), made.shifts.end()), made.shifts.end());
  made.span = made.shifts.back() + smooth_total + 1;
  size_t words = made.span / 64 + 2;
  size_t source_words = smooth_total / 64 + 1;
  made.bits.assign(words, 0);
  for (uint64_t shift : made.shifts) {
    uint64_t word_shift = shift / 64, bit_shift = shift % 64;
    uint64_t *target = made.bits.data() + word_shift;
    const uint64_t *source = smooth_bits.data();
    if (bit_shift == 0) {
      for (size_t w = 0; w < source_words; ++w) target[w] |= source[w];
    } else {
      target[0] |= source[0] << bit_shift;
      for (size_t w = 1; w < source_words; ++w) target[w] |= source[w] << bit_shift | source[w - 1] >> (64 - bit_shift);
      target[source_words] |= source[source_words - 1] >> (64 - bit_shift);
    }
  }
  size_t bytes = words * 8 + made.shifts.size() * 8;
  if (sumset_bytes + bytes > sumset_cap_bytes) {
    sumset_cache.clear();
    sumset_bytes = 0;
  }
  sumset_bytes += bytes;
  ++sumsets_built;
  return sumset_cache.emplace(&bucket, std::move(made)).first->second;
}

static int finish_last(const Level &level, const vector<Option> &bucket, const mpz_class &remainder, size_t depth) {
  ++fast_checks;
  if (bucket.empty() || remainder < 0) return 0;
  if (!mpz_divisible_p(remainder.get_mpz_t(), level.unit.get_mpz_t())) return 0;
  mpz_class r = remainder / level.unit;
  if (r < bucket.front().units || r > bucket.back().units + last_step * smooth_total) return 0;
  const Sumset &sums = sumset_for(bucket);
  uint64_t value = mpz_get_ui(r.get_mpz_t());
  if ((value - sums.base) % step_small != 0) return 0;
  uint64_t c = (value - sums.base) / step_small;
  if (c >= sums.span || !(sums.bits[c / 64] >> (c % 64) & 1)) return 0;
  for (uint64_t shift : sums.shifts) {
    if (shift > c) break;
    uint64_t b = c - shift;
    if (b > smooth_total || !(smooth_bits[b / 64] >> (b % 64) & 1)) continue;
    mpz_class units = mpz_class((unsigned long)sums.base) + last_step * mpz_class((unsigned long)shift);
    auto it = std::lower_bound(bucket.begin(), bucket.end(), units,
                               [](const Option &o, const mpz_class &v) { return o.units < v; });
    if (it != bucket.end() && it->units == units) {
      chosen_masks[depth] = it->mask;
      return 1;
    }
  }
  fprintf(stderr, "sumset bit without witness\n");
  exit(4);
}

static long long pair_checks = 0;

static int finish_two(const Level &level, const vector<Option> &bucket, const mpz_class &remainder, size_t depth) {
  if (bucket.empty() || remainder < 0) return 0;
  if (!mpz_divisible_p(remainder.get_mpz_t(), level.unit.get_mpz_t())) return 0;
  const Level &last = levels[search_order[depth + 1]];
  const vector<Option> &last_bucket = *forced_bucket[depth + 1];
  if (last_bucket.empty()) return 0;
  mpz_class r_big = remainder / level.unit;
  mpz_class ratio_big = last.unit / level.unit;
  mpz_class last_top = last_bucket.back().units + last_step * smooth_total;
  mpz_class low_big = r_big - ratio_big * last_top, high_big = r_big - ratio_big * last_bucket.front().units;
  if (high_big < 0) return 0;
  if (low_big < 0) low_big = 0;
  if (!r_big.fits_ulong_p() || !ratio_big.fits_ulong_p()) {
    fprintf(stderr, "penultimate values exceed 64 bits\n");
    exit(4);
  }
  uint64_t r = mpz_get_ui(r_big.get_mpz_t()), ratio = mpz_get_ui(ratio_big.get_mpz_t());
  uint64_t low = mpz_get_ui(low_big.get_mpz_t()), high = mpz_get_ui(high_big.get_mpz_t());
  const Sumset &sums = sumset_for(last_bucket);
  auto first = std::lower_bound(bucket.begin(), bucket.end(), low, [](const Option &o, uint64_t v) { return o.small < v; });
  for (auto it = first; it != bucket.end() && it->small <= high; ++it) {
    ++pair_checks;
    uint64_t t = r - it->small;
    if (t % ratio) continue;
    uint64_t v = t / ratio;
    if (v < sums.base) continue;
    uint64_t offset = v - sums.base;
    if (offset % step_small) continue;
    uint64_t c = offset / step_small;
    if (c >= sums.span || !(sums.bits[c / 64] >> (c % 64) & 1)) continue;
    mpz_class next = remainder - level.unit * it->units;
    if (finish_last(last, last_bucket, next, depth + 1) != 1) {
      fprintf(stderr, "penultimate hit not confirmed\n");
      exit(4);
    }
    chosen_masks[depth] = it->mask;
    return 1;
  }
  return 0;
}

static int realize(size_t depth, const mpz_class &remainder) {
  if (++nodes > node_limit) return -1;
  ++depth_nodes[depth];
  if (!residue_allowed(*reach[depth], remainder)) {
    ++residue_rejects;
    return 0;
  }
  if (depth == search_order.size()) {
    if (!mpz_divisible_p(remainder.get_mpz_t(), smooth_unit.get_mpz_t())) return 0;
    mpz_class index = remainder / smooth_unit;
    return smooth_has(index) ? 1 : 0;
  }
  Level &level = levels[search_order[depth]];
  const vector<Option> &bucket = *forced_bucket[depth];
  if (depth + 1 == search_order.size()) return finish_last(level, bucket, remainder, depth);
  if (depth + 2 == search_order.size() && use_pair) return finish_two(level, bucket, remainder, depth);
  mpz_class low = remainder - rest_high[depth + 1];
  mpz_class high = remainder - rest_low[depth + 1];
  if (high < 0) return 0;
  mpz_class low_units = 0, high_units;
  if (low > 0) mpz_cdiv_q(low_units.get_mpz_t(), low.get_mpz_t(), level.unit.get_mpz_t());
  mpz_fdiv_q(high_units.get_mpz_t(), high.get_mpz_t(), level.unit.get_mpz_t());
  auto first = std::lower_bound(bucket.begin(), bucket.end(), low_units,
                                [](const Option &o, const mpz_class &v) { return o.units < v; });
  for (auto it = first; it != bucket.end() && it->units <= high_units; ++it) {
    mpz_class next = remainder - level.unit * it->units;
    int result = realize(depth + 1, next);
    if (result != 0) {
      if (result == 1) chosen_masks[depth] = it->mask;
      return result;
    }
  }
  return 0;
}

static vector<unsigned long> start_mod;
static vector<vector<unsigned long>> double_mod;
static vector<vector<size_t>> double_pattern_bit;

static void build_double_tables() {
  size_t depth_count = search_order.size();
  double_mod.assign(doubles.size(), vector<unsigned long>(depth_count, 0));
  double_pattern_bit.assign(doubles.size(), vector<size_t>(depth_count, 0));
  for (size_t d = 0; d < doubles.size(); ++d) {
    const Level &owner = levels[doubles[d].first];
    int member = owner.members[doubles[d].second];
    for (size_t depth = 0; depth < depth_count; ++depth) {
      int level_index = search_order[depth];
      const Level &level = levels[level_index];
      if (doubles[d].first == level_index) {
        for (size_t k = 0; k < level.double_positions.size(); ++k)
          if (level.double_positions[k] == doubles[d].second) double_pattern_bit[d][depth] = (size_t)1 << k;
      } else if (owner.prime > level.prime && member % level.prime == 0) {
        mpz_class term = lcm_all / member;
        double_mod[d][depth] = mpz_fdiv_ui(term.get_mpz_t(), level.modulus);
      }
    }
  }
}

static void prepare_candidate(const mpz_class &start) {
  size_t depth_count = search_order.size();
  start_mod.assign(depth_count, 0);
  for (size_t depth = 0; depth < depth_count; ++depth)
    start_mod[depth] = mpz_fdiv_ui(start.get_mpz_t(), levels[search_order[depth]].modulus);
}

static bool prepare_case(const mpz_class &start, size_t case_mask) {
  size_t depth_count = search_order.size();
  forced_bucket.assign(depth_count, nullptr);
  for (int depth = (int)depth_count - 1; depth >= 0; --depth) {
    const Level &level = levels[search_order[depth]];
    unsigned long modulus = level.modulus;
    unsigned long key = start_mod[depth];
    size_t pattern = 0;
    for (size_t d = 0; d < doubles.size(); ++d) {
      if (!(case_mask >> d & 1)) continue;
      pattern |= double_pattern_bit[d][depth];
      key = (key + modulus - double_mod[d][depth]) % modulus;
    }
    key = (unsigned long)((unsigned __int128)key * level.unit_inverse % modulus);
    const vector<Option> &bucket = level.by_pattern[pattern][key];
    if (bucket.empty()) return false;
    forced_bucket[depth] = &bucket;
  }
  rest_low.assign(depth_count + 1, 0);
  rest_high.assign(depth_count + 1, 0);
  rest_high[depth_count] = smooth_unit * smooth_total;
  for (int depth = (int)depth_count - 1; depth >= 0; --depth) {
    const Level &level = levels[search_order[depth]];
    rest_low[depth] = rest_low[depth + 1] + level.unit * forced_bucket[depth]->front().units;
    rest_high[depth] = rest_high[depth + 1] + level.unit * forced_bucket[depth]->back().units;
  }
  if (start < rest_low[0] || start > rest_high[0]) return false;
  prepare_reach();
  return true;
}

static vector<int> smooth_subset(uint64_t value) {
  vector<int> out;
  while (value) {
    uint8_t item = smooth_first[value];
    out.push_back(smooth_members[item]);
    value -= smooth_weights[item];
  }
  return out;
}

static void decode(uint64_t code, const vector<int> &group, vector<int> &out) {
  for (int i : group) {
    size_t count = (size_t)1 << levels[i].members.size();
    uint64_t mask = code % count;
    code /= count;
    for (size_t k = 0; k < levels[i].members.size(); ++k)
      if (mask >> k & 1) out.push_back(levels[i].members[k]);
  }
}

static mpz_class decode_value(uint64_t code, const vector<int> &group) {
  mpz_class total = 0;
  for (int i : group) {
    size_t count = (size_t)1 << levels[i].members.size();
    total += levels[i].subset_mod_p[code % count];
    code /= count;
  }
  return total;
}

int main(int argc, char **argv) {
  if (argc < 4) {
    fprintf(stderr, "usage: %s N num den [margin_digits node_limit max_split_bits cache_gb residue_modulus]\n", argv[0]);
    return 2;
  }
  setvbuf(stdout, nullptr, _IOLBF, 0);
  auto started = std::chrono::steady_clock::now();
  auto elapsed = [&]() { return std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count(); };
  n_max = atoi(argv[1]);
  mpz_class bound_num(argv[2]), bound_den(argv[3]);
  double margin_digits = argc > 4 ? atof(argv[4]) : 6.0;
  if (argc > 5) node_limit = atoll(argv[5]);
  if (argc > 6) max_split_bits = atof(argv[6]);
  if (argc > 7) sumset_cap_bytes = (size_t)(atof(argv[7]) * (1 << 30));
  if (argc > 8) residue_modulus = strtoull(argv[8], nullptr, 10);
  if (residue_modulus == 0 || residue_modulus % 64 != 0) {
    fprintf(stderr, "residue modulus must be a positive multiple of 64\n");
    return 2;
  }
  build_levels();
  if (!mpz_divisible_p(mpz_class(lcm_all * bound_num).get_mpz_t(), bound_den.get_mpz_t())) {
    fprintf(stderr, "bound denominator does not divide lcm\n");
    return 2;
  }
  width = lcm_all * bound_num / bound_den;
  choose_split(margin_digits);
  build_split_tables();
  printf("split tables %.1f s\n", elapsed());
  build_search_tables();
  printf("search tables %.1f s\n", elapsed());
  build_smooth_bitmap();
  build_residue_base();
  printf("residue filter modulus %lu, %.1f s\n", (unsigned long)residue_modulus, elapsed());
  for (size_t depth = 0; depth < search_order.size(); ++depth) {
    Level &level = levels[search_order[depth]];
    for (int position : level.double_positions) doubles.push_back({search_order[depth], position});
  }
  if (!search_order.empty()) {
    last_step = smooth_unit / levels[search_order.back()].unit;
    if (last_step != levels[search_order.back()].modulus || !last_step.fits_ulong_p()) {
      fprintf(stderr, "unexpected last step\n");
      return 2;
    }
    step_small = mpz_get_ui(last_step.get_mpz_t());
    mpz_class top = levels[search_order.back()].level_max / levels[search_order.back()].unit + last_step * smooth_total;
    if (mpz_sizeinbase(top.get_mpz_t(), 2) > 62) {
      fprintf(stderr, "last level values exceed 62 bits\n");
      return 2;
    }
    if (search_order.size() >= 2) {
      const Level &penultimate = levels[search_order[search_order.size() - 2]];
      mpz_class pen_top = penultimate.level_max / penultimate.unit +
                          (levels[search_order.back()].unit / penultimate.unit) * top;
      use_pair = mpz_sizeinbase(pen_top.get_mpz_t(), 2) <= 62;
    }
    printf("pair level %s\n", use_pair ? "on" : "off");
  }
  build_double_tables();
  printf("doubles in search levels %zu\n", doubles.size());
  printf("search levels %zu, smooth members %zu, smooth total %lu, %.1f s\n", search_order.size(), smooth_members.size(),
         (unsigned long)smooth_total, elapsed());

  vector<std::pair<uint64_t, uint64_t>> table_b;
  {
    uint64_t total_b = 1;
    for (int i : split_b) total_b <<= levels[i].members.size();
    table_b.reserve(total_b);
    for (uint64_t code = 0; code < total_b; ++code) {
      uint64_t c = code, fixed = 0;
      for (int i : split_b) {
        size_t count = (size_t)1 << levels[i].members.size();
        fixed += levels[i].subset_fixed[c % count];
        c /= count;
      }
      table_b.push_back({fixed, code});
    }
    std::sort(table_b.begin(), table_b.end());
    printf("table b sorted %.1f s\n", elapsed());
  }
  mpz_class two64 = mpz_class(1) << 64;
  mpz_class half_window;
  mpz_cdiv_q(half_window.get_mpz_t(), mpz_class(width * two64).get_mpz_t(), split_modulus.get_mpz_t());
  uint64_t slack = mpz_get_ui(half_window.get_mpz_t()) + split_a.size() + split_b.size() + 4;

  vector<Candidate> candidates;
  uint64_t total_a = 1;
  for (int i : split_a) total_a <<= levels[i].members.size();
  uint64_t window_hits = 0;
  for (uint64_t code = 0; code < total_a; ++code) {
    uint64_t c = code, fixed = 0;
    for (int i : split_a) {
      size_t count = (size_t)1 << levels[i].members.size();
      fixed += levels[i].subset_fixed[c % count];
      c /= count;
    }
    uint64_t low = 0 - fixed - slack, high = 0 - fixed + slack;
    auto scan = [&](uint64_t from, uint64_t to) {
      auto it = std::lower_bound(table_b.begin(), table_b.end(), std::make_pair(from, (uint64_t)0));
      for (; it != table_b.end() && it->first <= to; ++it) {
        ++window_hits;
        mpz_class value = decode_value(code, split_a) + decode_value(it->second, split_b);
        value %= split_modulus;
        mpz_class d = (2 * value > split_modulus) ? mpz_class(value - split_modulus) : value;
        mpz_class gap = abs(d);
        if (gap == 0 || gap > width) continue;
        candidates.push_back({gap, d, code, it->second});
      }
    };
    if (low <= high)
      scan(low, high);
    else {
      scan(low, UINT64_MAX);
      scan(0, high);
    }
  }
  std::sort(candidates.begin(), candidates.end(), [](const Candidate &x, const Candidate &y) {
    if (x.gap != y.gap) return x.gap < y.gap;
    return x.d < y.d;
  });
  printf("table b %zu, table a %lu, window hits %lu, candidates %zu, %.1f s\n", table_b.size(), (unsigned long)total_a,
         (unsigned long)window_hits, candidates.size(), elapsed());

  long long undecided = 0, refuted = 0;
  long long total_nodes = 0;
  for (size_t idx = 0; idx < candidates.size(); ++idx) {
    const Candidate &cand = candidates[idx];
    vector<int> split_members;
    decode(cand.code_a, split_a, split_members);
    decode(cand.code_b, split_b, split_members);
    mpz_class remainder = lcm_all + cand.d;
    for (int n : split_members) remainder -= lcm_all / n;
    chosen_masks.assign(search_order.size(), 0);
    depth_nodes.assign(search_order.size() + 1, 0);
    nodes = 0;
    int result = 0;
    if (remainder >= 0) {
      prepare_candidate(remainder);
      for (size_t case_mask = 0; case_mask < ((size_t)1 << doubles.size()) && result == 0; ++case_mask)
        if (prepare_case(remainder, case_mask)) result = realize(0, remainder);
    }
    total_nodes += nodes;
    if (result == -1) {
      ++undecided;
      printf("UNDECIDED candidate %zu gap_log10 %.3f nodes %lld per depth", idx, log10_mpz(cand.gap), nodes);
      for (size_t depth = 0; depth <= search_order.size(); ++depth)
        printf(" %d:%lld", depth < search_order.size() ? levels[search_order[depth]].prime : 7, depth_nodes[depth]);
      printf("\n");
      continue;
    }
    if (result == 0) {
      ++refuted;
      if (refuted % 1000 == 0) printf("refuted %lld nodes %lld %.1f s\n", refuted, total_nodes, elapsed());
      continue;
    }
    vector<int> witness = split_members;
    mpz_class rest = remainder;
    for (size_t depth = 0; depth < search_order.size(); ++depth) {
      Level &level = levels[search_order[depth]];
      for (size_t k = 0; k < level.members.size(); ++k)
        if (chosen_masks[depth] >> k & 1) {
          witness.push_back(level.members[k]);
          rest -= lcm_all / level.members[k];
        }
    }
    mpz_class smooth_index = rest / smooth_unit;
    for (int n : smooth_subset(mpz_get_ui(smooth_index.get_mpz_t()))) witness.push_back(n);
    std::sort(witness.begin(), witness.end());
    mpq_class sum = 0;
    for (int n : witness) sum += mpq_class(1, n);
    sum.canonicalize();
    mpq_class gap_fraction = abs(sum - 1);
    mpq_class claimed(cand.gap, lcm_all);
    claimed.canonicalize();
    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    bool same_as_bound = cand.gap == width;
    printf("RESULT N=%d delta=%s side=%c size=%zu equals_bound=%d checked=%d candidates=%zu refuted_before=%lld "
           "undecided_before=%lld nodes=%lld last_checks=%lld pair_checks=%lld residue_rejects=%lld sumsets=%lld seconds=%.1f\n",
           n_max, claimed.get_str().c_str(), cand.d > 0 ? '+' : '-', witness.size(), same_as_bound ? 1 : 0,
           gap_fraction == claimed ? 1 : 0, candidates.size(), refuted, undecided, total_nodes, fast_checks, pair_checks, residue_rejects, sumsets_built, seconds);
    printf("WITNESS N=%d A=[", n_max);
    for (size_t k = 0; k < witness.size(); ++k) printf(k ? ",%d" : "%d", witness[k]);
    printf("]\n");
    return undecided ? 3 : 0;
  }
  printf("RESULT N=%d none within bound refuted=%lld undecided=%lld nodes=%lld pair_checks=%lld residue_rejects=%lld\n", n_max,
         refuted, undecided, total_nodes, pair_checks, residue_rejects);
  return 1;
}
