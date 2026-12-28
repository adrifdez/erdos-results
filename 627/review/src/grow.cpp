#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using M = std::uint32_t;

struct G {
  int n = 0;
  M a[32] = {};
};

static G parse(const std::string& s) {
  G g;
  g.n = s[0] - 63;
  int k = 0;
  for (int j = 0; j < g.n; ++j)
    for (int i = 0; i < j; ++i, ++k)
      if ((s.at(1 + k / 6) - 63) & (32 >> (k % 6))) {
        g.a[i] |= 1u << j;
        g.a[j] |= 1u << i;
      }
  return g;
}

static std::string print(const G& g) {
  std::vector<int> b;
  for (int j = 0; j < g.n; ++j)
    for (int i = 0; i < j; ++i) b.push_back(g.a[i] >> j & 1);
  while (b.size() % 6) b.push_back(0);
  std::string s(1, static_cast<char>(63 + g.n));
  for (std::size_t p = 0; p < b.size(); p += 6) {
    int v = 0;
    for (int q = 0; q < 6; ++q) v = 2 * v + b[p + q];
    s.push_back(static_cast<char>(63 + v));
  }
  return s;
}

static int best(const G& g, M set, bool clique) {
  if (!set) return 0;
  const int v = 31 - __builtin_clz(set);
  const M rest = set ^ (1u << v);
  const int with = 1 + best(g, clique ? rest & g.a[v] : rest & ~g.a[v], clique);
  if (with > __builtin_popcount(rest)) return with;
  return std::max(with, best(g, rest, clique));
}

static bool paint(const G& g, std::vector<M>& cls, M open, int k) {
  if (!open) return true;
  int pick = -1, top = -1;
  for (M r = open; r; r &= r - 1) {
    const int v = __builtin_ctz(r);
    int seen = 0;
    for (const M c : cls) seen += (g.a[v] & c) != 0;
    const int score = 64 * seen + __builtin_popcount(g.a[v] & open);
    if (score > top) {
      top = score;
      pick = v;
    }
  }
  const std::size_t used = cls.size();
  for (std::size_t c = 0; c < used; ++c) {
    if (cls[c] & g.a[pick]) continue;
    cls[c] |= 1u << pick;
    if (paint(g, cls, open & ~(1u << pick), k)) return true;
    cls[c] &= ~(1u << pick);
  }
  if (static_cast<int>(used) == k) return false;
  cls.push_back(1u << pick);
  if (paint(g, cls, open & ~(1u << pick), k)) return true;
  cls.pop_back();
  return false;
}

struct Search {
  G base;
  int add, k, amax, w;
  std::vector<M> sets;
  std::vector<std::vector<M>> colourings;
  long made = 0;

  bool blocks(M s, const std::vector<M>& cls) const {
    if (static_cast<int>(cls.size()) < k - 1) return false;
    for (const M c : cls)
      if (!(s & c)) return false;
    return true;
  }

  void rec(const G& g, int depth, std::vector<char> allowed) {
    const M old = (1u << base.n) - 1;
    const std::vector<M>* witness = nullptr;
    for (const auto& c : colourings) {
      bool blocked = false;
      for (int v = base.n; v < g.n && !blocked; ++v) blocked = blocks(g.a[v] & old, c);
      if (!blocked) {
        witness = &c;
        break;
      }
    }
    std::vector<M> cls;
    if (!witness && paint(g, cls, (1u << g.n) - 1, k - 1)) {
      for (M& c : cls) c &= old;
      if (std::count(cls.begin(), cls.end(), 0u) == 0) colourings.push_back(cls);
      witness = &cls;
    }
    if (depth == add) {
      if (witness) return;
      const M all = (1u << g.n) - 1;
      if (best(g, all, false) > amax || best(g, all, true) > w) return;
      ++made;
      std::cout << print(g) << '\n';
      return;
    }
    const std::vector<M> target = witness ? *witness : std::vector<M>{};
    const bool must = witness != nullptr;
    for (std::size_t i = 0; i < sets.size(); ++i) {
      if (!allowed[i] || (must && !blocks(sets[i], target))) continue;
      G next = g;
      const int v = next.n++;
      next.a[v] = sets[i];
      for (M r = sets[i]; r; r &= r - 1) next.a[__builtin_ctz(r)] |= 1u << v;
      M free = old;
      for (int u = base.n; u < next.n; ++u) free &= ~next.a[u];
      if (best(base, free, false) + depth + 1 <= amax) rec(next, depth + 1, allowed);
      allowed[i] = 0;
    }
  }
};

int main(int argc, char** argv) {
  if (argc != 6) return 2;
  const int add = std::stoi(argv[1]), k = std::stoi(argv[2]), amax = std::stoi(argv[3]), w = std::stoi(argv[4]);
  const bool maximal = argv[5][0] == 'm';
  long read = 0, made = 0;
  for (std::string line; std::getline(std::cin, line);) {
    ++read;
    Search s{parse(line), add, k, amax, w, {}, {}};
    const int n = s.base.n;
    const M all = (1u << n) - 1;
    std::vector<char> clique(std::size_t{1} << n, 0), indep(std::size_t{1} << n, 0);
    for (M x = 1; x <= all; ++x) {
      const int v = 31 - __builtin_clz(x);
      const M rest = x ^ (1u << v);
      clique[x] = std::max<char>(clique[rest], 1 + clique[rest & s.base.a[v]]);
      indep[x] = std::max<char>(indep[rest], 1 + indep[rest & ~s.base.a[v]]);
    }
    for (M x = 0; x <= all; ++x) {
      if (clique[x] >= w || indep[all & ~x] > amax - 1) continue;
      bool good = true;
      if (maximal)
        for (M r = all & ~x; r && good; r &= r - 1) good = clique[x | (r & -r)] >= w;
      if (good) s.sets.push_back(x);
    }
    s.rec(s.base, 0, std::vector<char>(s.sets.size(), 1));
    made += s.made;
  }
  std::cerr << "read " << read << " made " << made << '\n';
}
