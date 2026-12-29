#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace std;
using i64 = long long;

struct Pt {
  int x, y;
};

enum class Mode { Full, Hybrid, Compact };

static int N;
static i64 twoN;
static Mode mode = Mode::Full;
static bool stopOnFind = false;
static string outDir;

static inline i64 dist2(Pt a, Pt b) {
  i64 dx = a.x - b.x, dy = a.y - b.y;
  return dx * dx + dy * dy;
}

static inline bool avoids(Pt p, Pt q, Pt r) {
  i64 a2 = llabs((i64)(q.x - p.x) * (r.y - p.y) - (i64)(q.y - p.y) * (r.x - p.x));
  i64 m = max(dist2(p, q), max(dist2(p, r), dist2(q, r)));
  i64 g = a2 - twoN;
  return g * g > 4 * m;
}

static void putVarint(string& s, uint64_t v) {
  while (v >= 128) {
    s.push_back((char)((v & 127) | 128));
    v >>= 7;
  }
  s.push_back((char)v);
}

static uint64_t zigzag(i64 v) { return v >= 0 ? (uint64_t)v * 2 : (uint64_t)(-v) * 2 - 1; }

static mutex bestLock;
static vector<Pt> bestSet{{0, 0}};
static atomic<int> globalT{1};
static atomic<bool> abortAll{false};

static void offerSet(const vector<Pt>& s) {
  lock_guard<mutex> g(bestLock);
  if (s.size() > bestSet.size()) bestSet = s;
  int cur = globalT.load();
  while ((int)s.size() > cur && !globalT.compare_exchange_weak(cur, (int)s.size())) {
  }
}

struct Level {
  vector<uint64_t> P, U, Q;
  vector<int> order, col;
};

struct Worker {
  Pt B{};
  i64 D2 = 0;
  int n = 0, W = 0;
  vector<Pt> C;
  vector<char> high;
  vector<uint64_t> adj;
  vector<int> colorOf;
  vector<Level> levels;
  vector<int> chosen, extra;
  int need = 0;
  bool found = false;
  vector<int> foundSet;
  string cert;
  i64 nodes = 0, branches = 0, rawBytes = 0, deepNodes = 0, explicitBytes = 0, discardedNodes = 0;
  int bestInPart = 0;
  vector<Pt> bestPartSet;

  void build(Pt b, bool fullAdjacency) {
    B = b;
    D2 = dist2({0, 0}, B);
    C.clear();
    high.clear();
    for (int x = -N; x <= N; x++)
      for (int y = -N; y <= N; y++) {
        Pt q{x, y};
        if ((x == 0 && y == 0) || (x == B.x && y == B.y)) continue;
        if (dist2({0, 0}, q) > D2 || dist2(B, q) > D2) continue;
        if (!avoids({0, 0}, B, q)) continue;
        C.push_back(q);
        high.push_back(llabs((i64)B.x * y - (i64)B.y * x) > twoN);
      }
    n = (int)C.size();
    W = (n + 63) / 64;
    adj.assign((size_t)n * W, 0);
    colorOf.assign(n, 0);
    for (int i = 0; i < n; i++) {
      if (!fullAdjacency && high[i]) continue;
      for (int j = i + 1; j < n; j++) {
        if (!fullAdjacency && high[j]) continue;
        if (dist2(C[i], C[j]) > D2) continue;
        if (!avoids({0, 0}, C[i], C[j]) || !avoids(B, C[i], C[j])) continue;
        adj[(size_t)i * W + (j >> 6)] |= 1ULL << (j & 63);
        adj[(size_t)j * W + (i >> 6)] |= 1ULL << (i & 63);
      }
    }
    if (levels.size() < 600) levels.resize(600);
    for (auto& l : levels) {
      l.P.assign(W, 0);
      l.U.assign(W, 0);
      l.Q.assign(W, 0);
    }
  }

  void expand(int d) {
    if (found || abortAll.load(memory_order_relaxed)) return;
    nodes++;
    if (d > 0) deepNodes++;
    Level& L = levels[d];
    vector<uint64_t>& P = L.P;
    vector<uint64_t>& U = L.U;
    vector<uint64_t>& Q = L.Q;
    L.order.clear();
    L.col.clear();
    U = P;
    int colours = 0;
    int us = 0;
    while (true) {
      while (us < W && !U[us]) us++;
      if (us == W) break;
      colours++;
      for (int i = us; i < W; i++) Q[i] = U[i];
      int qi = us;
      while (true) {
        while (qi < W && !Q[qi]) qi++;
        if (qi == W) break;
        int v = qi * 64 + __builtin_ctzll(Q[qi]);
        uint64_t bit = 1ULL << (v & 63);
        U[qi] &= ~bit;
        Q[qi] &= ~bit;
        const uint64_t* a = &adj[(size_t)v * W];
        for (int i = qi; i < W; i++) Q[i] &= ~a[i];
        L.order.push_back(v);
        L.col.push_back(colours);
      }
    }
    int size = (int)L.order.size();
    int m = need - (int)chosen.size();
    int nb = 0;
    while (nb < size && L.col[size - 1 - nb] >= m) nb++;
    putVarint(cert, size);
    bool explicitHere = mode == Mode::Full || (mode == Mode::Hybrid && (d > 0 || nb > 0));
    if (explicitHere && size > 0) {
      size_t before = cert.size();
      putVarint(cert, colours);
      for (int i = 0; i < size; i++) colorOf[L.order[i]] = L.col[i];
      for (int w = 0; w < W; w++) {
        uint64_t x = P[w];
        while (x) {
          int v = w * 64 + __builtin_ctzll(x);
          x &= x - 1;
          int c = colorOf[v];
          if (colours <= 255)
            cert.push_back((char)c);
          else {
            cert.push_back((char)(c & 255));
            cert.push_back((char)(c >> 8));
          }
        }
      }
      explicitBytes += (i64)(cert.size() - before);
    } else {
      putVarint(cert, 0);
    }
    putVarint(cert, nb);
    for (int k = size - 1; k >= size - nb; k--) {
      int v = L.order[k];
      vector<uint64_t>& NP = levels[d + 1].P;
      const uint64_t* a = &adj[(size_t)v * W];
      for (int i = 0; i < W; i++) NP[i] = P[i] & a[i];
      for (int w = 0; w < W; w++) {
        uint64_t x = NP[w];
        while (x) {
          int b = __builtin_ctzll(x);
          x &= x - 1;
          int u = w * 64 + b;
          bool ok = true;
          for (int s : chosen)
            if (!avoids(C[s], C[v], C[u])) {
              ok = false;
              break;
            }
          if (ok)
            for (int h : extra)
              if (!avoids(C[h], C[v], C[u])) {
                ok = false;
                break;
              }
          if (!ok) NP[w] &= ~(1ULL << b);
        }
      }
      chosen.push_back(v);
      if ((int)chosen.size() >= need) {
        found = true;
        foundSet = chosen;
        chosen.pop_back();
        return;
      }
      expand(d + 1);
      chosen.pop_back();
      if (found || abortAll.load(memory_order_relaxed)) return;
      P[v >> 6] &= ~(1ULL << (v & 63));
    }
  }

  vector<Pt> fixedPoints() const {
    vector<Pt> s{{0, 0}, B};
    for (int h : extra) s.push_back(C[h]);
    return s;
  }

  int runBranch(const vector<uint64_t>& root, string& part, char tag, int h) {
    branches++;
    int fixedCount = 2 + (int)extra.size();
    while (true) {
      int T = globalT.load();
      need = T + 1 - fixedCount;
      if (need <= 0) {
        vector<Pt> s = fixedPoints();
        offerSet(s);
        if ((int)s.size() > bestInPart) {
          bestInPart = (int)s.size();
          bestPartSet = s;
        }
        continue;
      }
      cert.clear();
      found = false;
      chosen.clear();
      levels[0].P = root;
      i64 nodesBefore = nodes, deepBefore = deepNodes, explicitBefore = explicitBytes;
      expand(0);
      if (found) {
        discardedNodes += nodes - nodesBefore;
        nodes = nodesBefore;
        deepNodes = deepBefore;
        explicitBytes = explicitBefore;
      }
      if (abortAll.load()) return -1;
      if (!found) {
        part.push_back(tag);
        if (tag == 'H') {
          putVarint(part, zigzag(C[h].x));
          putVarint(part, zigzag(C[h].y));
        }
        putVarint(part, T + 1);
        part += cert;
        rawBytes += (i64)cert.size();
        return T + 1;
      }
      vector<Pt> s = fixedPoints();
      for (int v : foundSet) s.push_back(C[v]);
      offerSet(s);
      if ((int)s.size() > bestInPart) {
        bestInPart = (int)s.size();
        bestPartSet = s;
      }
      if (stopOnFind) {
        abortAll = true;
        return -1;
      }
    }
  }
};

static string partPath(char phase, Pt b, const string& ext) {
  return outDir + "/parts/" + phase + "_" + to_string(b.x) + "_" + to_string(b.y) + ext;
}

static bool fileExists(const string& p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0;
}

static i64 fileSize(const string& p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0 ? (i64)st.st_size : 0;
}

struct PartStats {
  int maxT = 0;
  i64 branches = 0, nodes = 0, deepNodes = 0, raw = 0, explicitBytes = 0, discarded = 0;
  double cpu = 0;
  vector<Pt> set;
};

static bool readRes(const string& path, PartStats& st) {
  ifstream in(path);
  if (!in) return false;
  string key;
  bool done = false;
  while (in >> key) {
    if (key == "maxt") in >> st.maxT;
    else if (key == "branches") in >> st.branches;
    else if (key == "nodes") in >> st.nodes;
    else if (key == "deep") in >> st.deepNodes;
    else if (key == "raw") in >> st.raw;
    else if (key == "discarded") in >> st.discarded;
    else if (key == "explicit") in >> st.explicitBytes;
    else if (key == "cpu") in >> st.cpu;
    else if (key == "set") {
      int k;
      in >> k;
      st.set.resize(k);
      for (auto& p : st.set) in >> p.x >> p.y;
    } else if (key == "done") done = true;
  }
  return done;
}

static void writeAtomic(const string& path, const string& content, bool durable) {
  string tmp = path + ".tmp";
  FILE* f = fopen(tmp.c_str(), "w");
  if (!f) {
    fprintf(stderr, "cannot write %s\n", tmp.c_str());
    exit(2);
  }
  fwrite(content.data(), 1, content.size(), f);
  fflush(f);
  if (durable) fsync(fileno(f));
  fclose(f);
  rename(tmp.c_str(), path.c_str());
}

static double threadCpu() {
  timespec ts;
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void processPart(Worker& wk, char phase, Pt b) {
  double c0 = threadCpu();
  string zpath = partPath(phase, b, ".zst");
  string tmp = zpath + ".tmp";
  string cmd = "zstd -q -3 -T1 -c > '" + tmp + "'";
  FILE* z = popen(cmd.c_str(), "w");
  if (!z) {
    fprintf(stderr, "popen failed\n");
    exit(2);
  }
  wk.build(b, phase == 'H');
  wk.nodes = wk.branches = wk.rawBytes = wk.deepNodes = wk.explicitBytes = wk.discardedNodes = 0;
  wk.bestInPart = 0;
  wk.bestPartSet.clear();
  int maxT = 0;
  string part;
  if (phase == 'L') {
    part = "P352";
    putVarint(part, N);
    part.push_back('B');
    putVarint(part, b.x);
    putVarint(part, b.y);
    vector<uint64_t> root(wk.W, 0);
    for (int i = 0; i < wk.n; i++)
      if (!wk.high[i]) root[i >> 6] |= 1ULL << (i & 63);
    wk.extra.clear();
    maxT = wk.runBranch(root, part, 'L', -1);
    fwrite(part.data(), 1, part.size(), z);
  } else {
    int highCount = 0;
    vector<uint64_t> root(wk.W, 0);
    for (int h = 0; h < wk.n && !abortAll.load(); h++) {
      if (!wk.high[h]) continue;
      highCount++;
      fill(root.begin(), root.end(), 0);
      const uint64_t* a = &wk.adj[(size_t)h * wk.W];
      for (int i = 0; i < wk.n; i++) {
        if (i == h) continue;
        if (wk.high[i] && i < h) continue;
        if (a[i >> 6] >> (i & 63) & 1) root[i >> 6] |= 1ULL << (i & 63);
      }
      wk.extra.assign(1, h);
      part.clear();
      int t = wk.runBranch(root, part, 'H', h);
      maxT = max(maxT, t);
      fwrite(part.data(), 1, part.size(), z);
    }
    part.clear();
    part.push_back('E');
    putVarint(part, highCount);
    fwrite(part.data(), 1, part.size(), z);
  }
  int rc = pclose(z);
  if (abortAll.load()) {
    remove(tmp.c_str());
    return;
  }
  if (rc != 0) {
    fprintf(stderr, "zstd failed for %s\n", zpath.c_str());
    exit(2);
  }
  rename(tmp.c_str(), zpath.c_str());
  ostringstream res;
  res << "maxt " << maxT << "\nbranches " << wk.branches << "\nnodes " << wk.nodes << "\ndeep " << wk.deepNodes
      << "\ndiscarded " << wk.discardedNodes << "\nraw " << wk.rawBytes << "\nexplicit " << wk.explicitBytes << "\ncpu " << (threadCpu() - c0) << "\n";
  if (!wk.bestPartSet.empty()) {
    res << "set " << wk.bestPartSet.size();
    for (auto& p : wk.bestPartSet) res << " " << p.x << " " << p.y;
    res << "\n";
  }
  res << "done\n";
  writeAtomic(partPath(phase, b, ".res"), res.str(), false);
}

int main(int argc, char** argv) {
  if (argc < 6) {
    fprintf(stderr, "usage: p352 N T0 full|hybrid|compact threads outdir [stop-on-find]\n");
    return 1;
  }
  N = atoi(argv[1]);
  int T0 = atoi(argv[2]);
  string m = argv[3];
  mode = m == "full" ? Mode::Full : m == "hybrid" ? Mode::Hybrid : Mode::Compact;
  int threads = max(1, atoi(argv[4]));
  outDir = argv[5];
  stopOnFind = argc > 6 && string(argv[6]) == "stop-on-find";
  twoN = 2LL * N;
  globalT = max(1, T0);
  mkdir(outDir.c_str(), 0755);
  mkdir((outDir + "/parts").c_str(), 0755);
  auto w0 = chrono::steady_clock::now();

  vector<Pt> Bs;
  for (int bx = 1; bx < N; bx++)
    for (int by = 0; by <= bx; by++)
      if ((i64)bx * bx + (i64)by * by < (i64)N * N) Bs.push_back({bx, by});

  for (char phase : {'L', 'H'})
    for (auto& b : Bs) {
      PartStats st;
      if (readRes(partPath(phase, b, ".res"), st) && fileExists(partPath(phase, b, ".zst")) && !st.set.empty())
        offerSet(st.set);
    }

  for (char phase : {'L', 'H'}) {
    vector<Pt> todo;
    for (auto& b : Bs) {
      PartStats st;
      if (readRes(partPath(phase, b, ".res"), st) && fileExists(partPath(phase, b, ".zst"))) continue;
      todo.push_back(b);
    }
    stable_sort(todo.begin(), todo.end(), [&](Pt a, Pt b) {
      i64 da = dist2({0, 0}, a), db = dist2({0, 0}, b);
      return phase == 'L' ? da < db : da > db;
    });
    atomic<size_t> next{0};
    vector<thread> pool;
    for (int t = 0; t < threads; t++)
      pool.emplace_back([&]() {
        Worker wk;
        while (!abortAll.load()) {
          size_t i = next++;
          if (i >= todo.size()) break;
          processPart(wk, phase, todo[i]);
        }
      });
    for (auto& th : pool) th.join();
    if (abortAll.load()) break;
  }

  double wall = chrono::duration<double>(chrono::steady_clock::now() - w0).count();
  if (abortAll.load()) {
    lock_guard<mutex> g(bestLock);
    printf("N=%d FOUND size=%zu set", N, bestSet.size());
    for (auto& p : bestSet) printf(" %d %d", p.x, p.y);
    printf("\n");
    return 3;
  }

  PartStats total;
  int maxT = 1;
  i64 zbytes = 0;
  double cpu = 0;
  for (char phase : {'L', 'H'})
    for (auto& b : Bs) {
      PartStats st;
      if (!readRes(partPath(phase, b, ".res"), st)) {
        fprintf(stderr, "missing part %c %d %d\n", phase, b.x, b.y);
        return 2;
      }
      maxT = max(maxT, st.maxT);
      total.branches += st.branches;
      total.nodes += st.nodes;
      total.deepNodes += st.deepNodes;
      total.discarded += st.discarded;
      total.raw += st.raw;
      total.explicitBytes += st.explicitBytes;
      cpu += st.cpu;
      zbytes += fileSize(partPath(phase, b, ".zst"));
    }
  int upper = Bs.empty() ? 1 : maxT - 1;
  vector<Pt> w;
  {
    lock_guard<mutex> g(bestLock);
    w = bestSet;
  }
  bool exact = (int)w.size() == upper;
  ostringstream out;
  out << "N " << N << "\nstatus " << (exact ? "EXACT" : "NO_WITNESS") << "\nf " << upper << "\nwitness " << w.size();
  for (auto& p : w) out << " " << p.x << " " << p.y;
  out << "\nmode " << m << "\nbvectors " << Bs.size() << "\nbranches " << total.branches << "\nnodes " << total.nodes
      << "\ndeep_nodes " << total.deepNodes << "\ndiscarded_search_nodes " << total.discarded << "\nraw_bytes " << total.raw << "\nexplicit_bytes " << total.explicitBytes
      << "\nzst_bytes " << zbytes << "\ncpu_seconds " << cpu << "\nwall_seconds_last_session " << wall << "\nthreads "
      << threads << "\n";
  writeAtomic(outDir + "/result.txt", out.str(), true);
  printf("%s", out.str().c_str());
  return exact ? 0 : 4;
}
