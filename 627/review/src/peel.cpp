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

static bool plus(const G& g) {
  for (int a = 0; a < g.n; ++a)
    for (int b = 0; b < a; ++b)
      if (!(g.a[a] >> b & 1) && !(g.a[a] & g.a[b])) return false;
  return true;
}

int main(int, char** argv) {
  const int amax = std::stoi(argv[1]), chi = std::stoi(argv[2]);
  for (std::string s; std::getline(std::cin, s);) {
    const G g = parse(s);
    for (int j = 0; j < g.n; ++j)
      for (int i = 0; i < j; ++i) {
        if (!(g.a[i] >> j & 1)) continue;
        G h = g;
        h.a[i] ^= 1u << j;
        h.a[j] ^= 1u << i;
        std::vector<M> cls;
        if (!plus(h) || alpha(h, (1u << h.n) - 1) > amax || paint(h, cls, (1u << h.n) - 1, chi - 1)) continue;
        std::cout << print(h) << '\n';
      }
  }
}
