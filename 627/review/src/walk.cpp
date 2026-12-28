#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

using M = std::uint32_t;

struct G {
  int n = 0;
  std::vector<M> a;
};

static G parse(const std::string& s) {
  G g{s[0] - 63, std::vector<M>(s[0] - 63, 0)};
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

static bool edgeIn(const G& g, M set) {
  for (M r = set; r; r &= r - 1)
    if (g.a[__builtin_ctz(r)] & set) return true;
  return false;
}

static int alpha(const G& g, M set) {
  if (!set) return 0;
  const int v = __builtin_ctz(set);
  const M rest = set & (set - 1);
  if (!(g.a[v] & rest)) return 1 + alpha(g, rest);
  return std::max(1 + alpha(g, rest & ~g.a[v]), alpha(g, rest));
}

static bool paint(const G& g, std::vector<M>& cls, M open, int k) {
  if (!open) return true;
  int pick = -1, best = -1;
  for (M r = open; r; r &= r - 1) {
    const int v = __builtin_ctz(r);
    int seen = 0;
    for (const M c : cls) seen += (g.a[v] & c) != 0;
    const int score = 64 * seen + __builtin_popcount(g.a[v] & open);
    if (score > best) {
      best = score;
      pick = v;
    }
  }
  for (std::size_t c = 0; c < cls.size(); ++c) {
    if (cls[c] & g.a[pick]) continue;
    cls[c] |= 1u << pick;
    if (paint(g, cls, open & ~(1u << pick), k)) return true;
    cls[c] &= ~(1u << pick);
  }
  if (static_cast<int>(cls.size()) == k) return false;
  cls.push_back(1u << pick);
  if (paint(g, cls, open & ~(1u << pick), k)) return true;
  cls.pop_back();
  return false;
}

int main(int argc, char** argv) {
  std::ifstream in(argv[1]);
  const int k = std::stoi(argv[2]);
  const int amax = std::stoi(argv[3]);
  const long rounds = std::stol(argv[4]);
  std::mt19937_64 rng(std::stoull(argv[5]));
  std::vector<std::string> seeds;
  for (std::string s; std::getline(in, s);) seeds.push_back(s);
  std::unordered_set<std::string> printed;
  G current = parse(seeds[rng() % seeds.size()]);
  int age = 0;
  for (long round = 0; round < rounds; ++round) {
    if (++age > 400) {
      current = parse(seeds[rng() % seeds.size()]);
      age = 0;
    }
    G g = current;
    const int n = g.n;
    if (rng() % 3 == 0) {
      const int v = static_cast<int>(rng() % n);
      for (int u = 0; u < n; ++u) g.a[u] &= ~(1u << v);
      g.a[v] = 0;
    } else {
      const int drop = 1 + static_cast<int>(rng() % 8);
      for (int t = 0; t < drop; ++t) {
        const int u = static_cast<int>(rng() % n), v = static_cast<int>(rng() % n);
        g.a[u] &= ~(1u << v);
        g.a[v] &= ~(1u << u);
      }
    }
    std::vector<std::pair<int, int>> pairs;
    for (int j = 0; j < n; ++j)
      for (int i = 0; i < j; ++i)
        if (!(g.a[i] >> j & 1)) pairs.push_back({i, j});
    std::shuffle(pairs.begin(), pairs.end(), rng);
    for (const auto& [i, j] : pairs)
      if (!edgeIn(g, g.a[i] & g.a[j])) {
        g.a[i] |= 1u << j;
        g.a[j] |= 1u << i;
      }
    const M all = (1u << n) - 1;
    if (alpha(g, all) > amax) continue;
    std::vector<M> cls;
    if (paint(g, cls, all, k - 1)) continue;
    current = g;
    const std::string s = print(g);
    if (printed.insert(s).second) std::cout << s << '\n';
  }
}
