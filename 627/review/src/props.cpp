#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

struct G {
  int n = 0;
  std::vector<std::vector<char>> e;
};

static G parse(const std::string& s) {
  G g;
  g.n = s.at(0) - 63;
  const std::size_t need = 1 + (g.n * (g.n - 1) / 2 + 5) / 6;
  if (s.size() != need) throw std::runtime_error("bad length " + s);
  g.e.assign(g.n, std::vector<char>(g.n, 0));
  int k = 0;
  for (int j = 0; j < g.n; ++j)
    for (int i = 0; i < j; ++i, ++k) {
      const int six = s.at(1 + k / 6) - 63;
      if (six < 0 || six > 63) throw std::runtime_error("bad char");
      if (six & (32 >> (k % 6))) g.e[i][j] = g.e[j][i] = 1;
    }
  return g;
}

static int largest(const G& g, std::vector<int> pool, bool clique) {
  if (pool.empty()) return 0;
  const int v = pool.back();
  pool.pop_back();
  std::vector<int> kept;
  for (const int u : pool)
    if (static_cast<bool>(g.e[v][u]) == clique) kept.push_back(u);
  const int with = 1 + largest(g, kept, clique);
  if (with > static_cast<int>(pool.size())) return with;
  return std::max(with, largest(g, pool, clique));
}

static bool paint(const G& g, std::vector<int>& c, int k, int used) {
  int pick = -1;
  int bestSeen = -1;
  int bestDegree = -1;
  for (int v = 0; v < g.n; ++v) {
    if (c[v] >= 0) continue;
    std::uint32_t seen = 0;
    int degree = 0;
    for (int u = 0; u < g.n; ++u)
      if (g.e[v][u]) {
        if (c[u] >= 0) seen |= 1u << c[u];
        else ++degree;
      }
    const int count = __builtin_popcount(seen);
    if (count > bestSeen || (count == bestSeen && degree > bestDegree)) {
      pick = v;
      bestSeen = count;
      bestDegree = degree;
    }
  }
  if (pick < 0) return true;
  for (int colour = 0; colour < std::min(used + 1, k); ++colour) {
    bool clash = false;
    for (int u = 0; u < g.n; ++u) clash |= g.e[pick][u] && c[u] == colour;
    if (clash) continue;
    c[pick] = colour;
    if (paint(g, c, k, std::max(used, colour + 1))) return true;
    c[pick] = -1;
  }
  return false;
}

static int chromatic(const G& g) {
  for (int k = 1;; ++k) {
    std::vector<int> c(g.n, -1);
    if (paint(g, c, k, 0)) return k;
  }
}

static bool plus(const G& g) {
  for (int a = 0; a < g.n; ++a)
    for (int b = 0; b < a; ++b) {
      if (g.e[a][b]) continue;
      bool found = false;
      for (int c = 0; c < g.n; ++c) found |= g.e[a][c] && g.e[b][c];
      if (!found) return false;
    }
  return true;
}

static bool maximal(const G& g) {
  for (int a = 0; a < g.n; ++a)
    for (int b = 0; b < a; ++b) {
      if (g.e[a][b]) continue;
      bool found = false;
      for (int c = 0; c < g.n; ++c)
        for (int d = 0; d < c; ++d) found |= g.e[a][c] && g.e[b][c] && g.e[a][d] && g.e[b][d] && g.e[c][d];
      if (!found) return false;
    }
  return true;
}

int main(int argc, char** argv) {
  int minChi = 0, maxChi = 99, minAlpha = 0, maxAlpha = 99, maxOmega = 3;
  bool wantPlus = false, wantMaximal = false, show = false;
  for (int i = 1; i < argc; ++i) {
    const std::string o = argv[i];
    if (o == "plus") wantPlus = true;
    else if (o == "maximal") wantMaximal = true;
    else if (o == "show") show = true;
    else if (o == "chi") minChi = std::stoi(argv[++i]);
    else if (o == "chimax") maxChi = std::stoi(argv[++i]);
    else if (o == "amin") minAlpha = std::stoi(argv[++i]);
    else if (o == "amax") maxAlpha = std::stoi(argv[++i]);
    else if (o == "omega") maxOmega = std::stoi(argv[++i]);
    else return 2;
  }
  std::ios::sync_with_stdio(false);
  std::string s;
  long read = 0, kept = 0;
  while (std::getline(std::cin, s)) {
    ++read;
    const G g = parse(s);
    if (wantPlus && !plus(g)) continue;
    if (wantMaximal && !maximal(g)) continue;
    std::vector<int> all;
    for (int v = 0; v < g.n; ++v) all.push_back(v);
    const int a = largest(g, all, false);
    if (a < minAlpha || a > maxAlpha) continue;
    if (largest(g, all, true) > maxOmega) continue;
    if (minChi > 1 || maxChi < 99 || show) {
      const int x = chromatic(g);
      if (x < minChi || x > maxChi) continue;
      if (show) {
        ++kept;
        std::cout << s << " n " << g.n << " alpha " << a << " chi " << x << " plus " << plus(g) << " maximal " << maximal(g) << '\n';
        continue;
      }
    }
    ++kept;
    std::cout << s << '\n';
  }
  std::cout.flush();
  std::cerr << "read " << read << " kept " << kept << '\n';
  return std::cout ? 0 : 3;
}
