#include <algorithm>
#include <cstdint>
#include <iostream>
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

static std::vector<M> quads(const G& g) {
  std::vector<M> out;
  for (int a = 0; a < g.n; ++a)
    for (int b = 0; b < a; ++b) {
      if (g.a[a] >> b & 1) continue;
      for (int c = 0; c < b; ++c) {
        if ((g.a[a] | g.a[b]) >> c & 1) continue;
        for (int d = 0; d < c; ++d)
          if (!((g.a[a] | g.a[b] | g.a[c]) >> d & 1)) out.push_back(1u << a | 1u << b | 1u << c | 1u << d);
      }
    }
  return out;
}

static long key(const G& g, M set, bool withTriangles) {
  long sum = 0, squares = 0, triangles = 0;
  for (M r = set; r; r &= r - 1) {
    const int v = __builtin_ctz(r);
    const long d = __builtin_popcount(g.a[v]);
    sum += d;
    squares += d * d;
    for (M q = g.a[v]; q; q &= q - 1) triangles += __builtin_popcount(g.a[__builtin_ctz(q)] & g.a[v]);
  }
  return (sum * 100000 + squares) * 100000 + (withTriangles ? triangles / 2 : 0);
}

static std::vector<M> top(const G& g, const std::vector<M>& sets, bool withTriangles) {
  long best = -1;
  std::vector<M> out;
  for (const M s : sets) {
    const long k = key(g, s, withTriangles);
    if (k > best) {
      best = k;
      out.clear();
    }
    if (k == best) out.push_back(s);
  }
  return out;
}

int main(int argc, char** argv) {
  const bool second = argc > 1 && std::string(argv[1]) == "second";
  long index = 0;
  for (std::string line; std::getline(std::cin, line); ++index) {
    const G g = parse(line);
    const std::vector<M> all = quads(g);
    const std::vector<M> outer = second ? all : top(g, all, false);
    std::vector<std::string> found;
    for (const M a : outer) {
      const G h = without(g, a);
      const std::vector<M> inner = quads(h);
      if (inner.empty()) {
        found.push_back("R");
        continue;
      }
      for (const M b : top(h, inner, second)) found.push_back(print(without(h, b)));
    }
    std::sort(found.begin(), found.end());
    found.erase(std::unique(found.begin(), found.end()), found.end());
    for (const std::string& f : found) std::cout << index << ' ' << f << '\n';
  }
}
