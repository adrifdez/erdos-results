#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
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

static G without(const G& g, M gone) {
  std::vector<int> kept;
  for (int v = 0; v < g.n; ++v)
    if (!(gone >> v & 1)) kept.push_back(v);
  G r{static_cast<int>(kept.size()), std::vector<M>(kept.size(), 0)};
  for (std::size_t i = 0; i < kept.size(); ++i)
    for (std::size_t j = 0; j < kept.size(); ++j)
      if (g.a[kept[i]] >> kept[j] & 1) r.a[i] |= 1u << j;
  return r;
}

static bool colours(const G& g, int k) {
  std::vector<M> cls;
  return paint(g, cls, (1u << g.n) - 1, k);
}

int main(int argc, char** argv) {
  const int order = std::stoi(argv[1]);
  const int alphaWanted = std::stoi(argv[2]);
  const int chi = std::stoi(argv[3]);
  const int wanted = std::stoi(argv[4]);
  std::mt19937_64 rng(argc);
  std::vector<std::string> lines;
  for (std::string s; std::getline(std::cin, s);) lines.push_back(s);
  for (int made = 0; made < wanted;) {
    G g = parse(lines[rng() % lines.size()]);
    while (g.n > order) g = without(g, 1u << (rng() % g.n));
    std::vector<std::pair<int, int>> pairs;
    for (int j = 0; j < g.n; ++j)
      for (int i = 0; i < j; ++i)
        if (!(g.a[i] >> j & 1)) pairs.push_back({i, j});
    std::shuffle(pairs.begin(), pairs.end(), rng);
    for (const auto& [i, j] : pairs)
      if (!edgeIn(g, g.a[i] & g.a[j])) {
        g.a[i] |= 1u << j;
        g.a[j] |= 1u << i;
      }
    if (alpha(g, (1u << g.n) - 1) != alphaWanted || colours(g, chi - 1)) continue;
    for (int attempt = 0; attempt < 200; ++attempt) {
      M open = (1u << g.n) - 1, chosen = 0;
      while (open && __builtin_popcount(chosen) < alphaWanted) {
        const int v = static_cast<int>(rng() % g.n);
        if (!(open >> v & 1)) continue;
        chosen |= 1u << v;
        open &= ~g.a[v] & ~(1u << v);
      }
      if (__builtin_popcount(chosen) != alphaWanted) continue;
      const G k = without(g, chosen);
      if (colours(k, chi - 2)) continue;
      std::cout << print(k) << ' ' << print(g) << '\n';
      ++made;
      break;
    }
  }
}
