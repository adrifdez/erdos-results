#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using Bits = std::uint32_t;

struct G {
  int n = 0;
  std::array<Bits, 32> adj{};
  bool has(int a, int b) const { return (adj[a] >> b) & 1; }
  void flip(int a, int b) { adj[a] ^= Bits{1} << b; adj[b] ^= Bits{1} << a; }
  Bits all() const { return n == 32 ? ~Bits{0} : (Bits{1} << n) - 1; }
};

bool parse(const std::string& s, G& g) {
  if (s.empty()) return false;
  int n = s[0] - 63;
  if (n < 1 || n > 31) return false;
  std::size_t need = 1 + (n * (n - 1) / 2 + 5) / 6;
  if (s.size() != need) return false;
  for (std::size_t i = 1; i < s.size(); ++i)
    if (s[i] < 63 || s[i] > 126) return false;
  g = G{};
  g.n = n;
  int k = 0;
  for (int j = 1; j < n; ++j)
    for (int i = 0; i < j; ++i, ++k)
      if (((s[1 + k / 6] - 63) >> (5 - k % 6)) & 1) g.flip(i, j);
  int total = n * (n - 1) / 2;
  int pad = (6 - total % 6) % 6;
  if (pad && ((s.back() - 63) & ((1 << pad) - 1))) return false;
  return true;
}

std::string emit(const G& g) {
  std::string s(1, char(63 + g.n));
  int v = 0, c = 0;
  for (int j = 1; j < g.n; ++j)
    for (int i = 0; i < j; ++i) {
      v = 2 * v + (g.has(i, j) ? 1 : 0);
      if (++c == 6) { s.push_back(char(63 + v)); v = c = 0; }
    }
  if (c) s.push_back(char(63 + (v << (6 - c))));
  return s;
}

int alphaOf(const G& g, Bits cand) {
  if (!cand) return 0;
  int v = __builtin_ctz(cand);
  Bits rest = cand & ~(Bits{1} << v);
  int with = 1 + alphaOf(g, rest & ~g.adj[v]);
  if (with > __builtin_popcount(rest)) return with;
  int without = alphaOf(g, rest);
  return std::max(with, without);
}

bool k4free(const G& g) {
  for (int a = 0; a < g.n; ++a)
    for (int b = a + 1; b < g.n; ++b) {
      if (!g.has(a, b)) continue;
      Bits c = g.adj[a] & g.adj[b] & ~((Bits{1} << (b + 1)) - 1);
      for (Bits r = c; r; r &= r - 1) {
        int x = __builtin_ctz(r);
        if (g.adj[x] & c) return false;
      }
    }
  return true;
}

bool plusProperty(const G& g) {
  for (int a = 0; a < g.n; ++a)
    for (int b = a + 1; b < g.n; ++b)
      if (!g.has(a, b) && !(g.adj[a] & g.adj[b])) return false;
  return true;
}

bool maximalK4free(const G& g) {
  for (int a = 0; a < g.n; ++a)
    for (int b = a + 1; b < g.n; ++b) {
      if (g.has(a, b)) continue;
      Bits c = g.adj[a] & g.adj[b];
      bool edge = false;
      for (Bits r = c; r && !edge; r &= r - 1) edge = g.adj[__builtin_ctz(r)] & c;
      if (!edge) return false;
    }
  return true;
}

struct Colourer {
  const G& g;
  int k;
  std::array<int, 32> col{};
  std::array<std::array<int, 32>, 32> forbidCount{};
  Colourer(const G& graph, int colours) : g(graph), k(colours) { col.fill(-1); }
  bool go(int coloured, int used) {
    if (coloured == g.n) return true;
    int best = -1, bestSat = -1, bestDeg = -1;
    for (int v = 0; v < g.n; ++v) {
      if (col[v] >= 0) continue;
      int sat = 0;
      for (int c = 0; c < k; ++c) sat += forbidCount[v][c] > 0;
      int deg = 0;
      for (Bits r = g.adj[v]; r; r &= r - 1) deg += col[__builtin_ctz(r)] < 0;
      if (sat > bestSat || (sat == bestSat && deg > bestDeg)) { best = v; bestSat = sat; bestDeg = deg; }
    }
    int limit = std::min(k, used + 1);
    for (int c = 0; c < limit; ++c) {
      if (forbidCount[best][c]) continue;
      col[best] = c;
      for (Bits r = g.adj[best]; r; r &= r - 1) ++forbidCount[__builtin_ctz(r)][c];
      if (go(coloured + 1, std::max(used, c + 1))) return true;
      for (Bits r = g.adj[best]; r; r &= r - 1) --forbidCount[__builtin_ctz(r)][c];
      col[best] = -1;
    }
    return false;
  }
};

bool colourable(const G& g, int k) {
  Colourer c(g, k);
  return c.go(0, 0);
}

int chiOf(const G& g) {
  for (int k = 1;; ++k)
    if (colourable(g, k)) return k;
}

int main(int argc, char** argv) {
  std::string mode = argc > 1 ? argv[1] : "stats";
  int threads = argc > 2 ? std::stoi(argv[2]) : 8;
  std::vector<std::string> lines;
  for (std::string s; std::getline(std::cin, s);) lines.push_back(s);
  std::mutex m;
  std::map<std::string, long> hist;
  std::atomic<std::size_t> cur{0};
  std::vector<std::thread> pool;
  for (int t = 0; t < threads; ++t)
    pool.emplace_back([&] {
      std::map<std::string, long> local;
      std::string out;
      for (std::size_t i = cur++; i < lines.size(); i = cur++) {
        G g;
        if (!parse(lines[i], g)) { ++local["invalid"]; continue; }
        if (mode == "stats") {
          std::ostringstream key;
          key << "n=" << g.n << " k4free=" << k4free(g) << " alpha=" << alphaOf(g, g.all()) << " chi=" << chiOf(g)
              << " plus=" << plusProperty(g) << " maximal=" << maximalK4free(g);
          ++local[key.str()];
        } else if (mode == "children") {
          int a4 = std::stoi(argv[3]);
          int minChi = std::stoi(argv[4]);
          for (int a = 0; a < g.n; ++a)
            for (int b = a + 1; b < g.n; ++b) {
              if (!g.has(a, b)) continue;
              g.flip(a, b);
              if (plusProperty(g) && alphaOf(g, g.all()) <= a4 && !colourable(g, minChi - 1)) { out += emit(g); out += '\n'; ++local["child"]; }
              g.flip(a, b);
            }
          ++local["parents"];
        } else if (mode == "anychildren") {
          int minChi = std::stoi(argv[3]);
          for (int a = 0; a < g.n; ++a)
            for (int b = a + 1; b < g.n; ++b) {
              if (!g.has(a, b)) continue;
              g.flip(a, b);
              std::ostringstream key;
              key << "remove edge: alpha=" << alphaOf(g, g.all()) << " plus=" << plusProperty(g) << " chi>=" << minChi << ":" << !colourable(g, minChi - 1);
              ++local[key.str()];
              g.flip(a, b);
            }
        } else if (mode == "filter") {
          int maxAlpha = std::stoi(argv[3]);
          int minChi = std::stoi(argv[4]);
          if (k4free(g) && alphaOf(g, g.all()) <= maxAlpha && !colourable(g, minChi - 1)) { out += lines[i]; out += '\n'; ++local["kept"]; }
          ++local["read"];
        }
        if (out.size() > (1u << 20)) { std::lock_guard l(m); std::cout << out; out.clear(); }
      }
      std::lock_guard l(m);
      std::cout << out;
      for (auto& [k, v] : local) hist[k] += v;
    });
  for (auto& t : pool) t.join();
  std::cout.flush();
  for (auto& [k, v] : hist) std::cerr << v << "\t" << k << "\n";
  return std::cout ? 0 : 3;
}
