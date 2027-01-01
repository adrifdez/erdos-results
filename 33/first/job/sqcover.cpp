#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

using u64 = uint64_t;

constexpr int WORDS = 6;
constexpr int MAXP = WORDS * 64;
constexpr int MAXC = 20;
constexpr u64 SCALE = u64(1) << 20;

struct Bits {
  u64 w[WORDS];
};

static inline void bitsClear(Bits& b) {
  for (int i = 0; i < WORDS; i++) b.w[i] = 0;
}
static inline void bitsSet(Bits& b, int x) { b.w[x >> 6] |= u64(1) << (x & 63); }
static inline bool bitsTest(const Bits& b, int x) { return (b.w[x >> 6] >> (x & 63)) & 1; }
static inline bool bitsEmpty(const Bits& b) {
  u64 acc = 0;
  for (int i = 0; i < WORDS; i++) acc |= b.w[i];
  return acc == 0;
}
static inline int bitsAndCount(const Bits& a, const Bits& b) {
  int c = 0;
  for (int i = 0; i < WORDS; i++) c += __builtin_popcountll(a.w[i] & b.w[i]);
  return c;
}
static inline Bits bitsAnd(const Bits& a, const Bits& b) {
  Bits r;
  for (int i = 0; i < WORDS; i++) r.w[i] = a.w[i] & b.w[i];
  return r;
}
static inline Bits bitsAndNot(const Bits& a, const Bits& b) {
  Bits r;
  for (int i = 0; i < WORDS; i++) r.w[i] = a.w[i] & ~b.w[i];
  return r;
}
static inline bool bitsSubset(const Bits& a, const Bits& b) {
  u64 acc = 0;
  for (int i = 0; i < WORDS; i++) acc |= a.w[i] & ~b.w[i];
  return acc == 0;
}
static inline int bitsHighest(const Bits& b) {
  for (int i = WORDS - 1; i >= 0; i--)
    if (b.w[i]) return i * 64 + 63 - __builtin_clzll(b.w[i]);
  return -1;
}

struct Problem {
  int n = 0;
  int k = 0;
  Bits full;
  Bits cov[MAXP];
  int candCount[MAXP];
  int cands[MAXP][MAXC];
};

static Problem P;
static u64 inverse[MAXC + 2];

static void setupProblem(int n, int k) {
  if (n < 0 || n >= MAXP) {
    fprintf(stderr, "N out of range 0..%d\n", MAXP - 1);
    exit(2);
  }
  P.n = n;
  P.k = k;
  bitsClear(P.full);
  for (int x = 0; x <= n; x++) bitsSet(P.full, x);
  for (int d = 0; d <= n; d++) {
    bitsClear(P.cov[d]);
    for (int j = 0; d + j * j <= n; j++) bitsSet(P.cov[d], d + j * j);
  }
  for (int x = 0; x <= n; x++) {
    int c = 0;
    for (int m = 0; m * m <= x; m++) P.cands[x][c++] = x - m * m;
    P.candCount[x] = c;
  }
  inverse[0] = 0;
  for (int x = 1; x <= MAXC + 1; x++) inverse[x] = (u64(1) << 32) / u64(x);
}

static bool checkCover(const std::vector<int>& d, int n, int k, std::string& why) {
  if ((int)d.size() > k) {
    why = "too many elements";
    return false;
  }
  std::vector<char> seen(n + 1, 0), covered(n + 1, 0);
  for (int x : d) {
    if (x < 0 || x > n) {
      why = "element outside [0,N]";
      return false;
    }
    if (seen[x]) {
      why = "repeated element";
      return false;
    }
    seen[x] = 1;
    for (int j = 0; x + j * j <= n; j++) covered[x + j * j] = 1;
  }
  for (int x = 0; x <= n; x++)
    if (!covered[x]) {
      why = "point " + std::to_string(x) + " uncovered";
      return false;
    }
  return true;
}

enum Status { BRANCH, SOLVED, NOCAND, CAPACITY, LPBOUND, BUDGET };

struct Eval {
  int status;
  int point;
  int nkeep;
  int ndom;
  int keep[MAXC];
  int dom[MAXC];
};

constexpr int MWU_ROUNDS = 8;
constexpr int MWU_MAX_LOAD = 56;

struct Searcher {
  u64 nodes = 0;
  int stack[MAXP];
  bool aborted = false;
  std::vector<int> solution;
  const std::atomic<bool>* stop = nullptr;
  int cnt[MAXP];
  int maxcov[MAXP];
  u64 slack[MAXP];
  int rem[MAXP];
  int order[MAXP];
  int pts[MAXP];
  int npts;
  int bestPoint;
  int rowLen[MAXP];
  int rowPt[MAXP][MAXC + 2];
  int ptRow[MAXP][MAXC];
  int ptDeg[MAXP];
  int load[MAXP];
  long loadSlack[MAXP];
  u64 price[MAXP];
  u64 hits[MAXP];
  u64 certW[MAXP];
  u64 certScale;

  int scanPoints(const Bits& U, const Bits& F, int hi, Eval& e) {
    for (int d = 0; d <= hi; d++) cnt[d] = bitsTest(F, d) ? 0 : bitsAndCount(P.cov[d], U);
    npts = 0;
    bestPoint = -1;
    long bestKey = 0;
    for (int wi = 0; wi < WORDS; wi++) {
      u64 word = U.w[wi];
      while (word) {
        int x = wi * 64 + __builtin_ctzll(word);
        word &= word - 1;
        pts[npts++] = x;
        int c = 0, mx = 0;
        const int* cl = P.cands[x];
        for (int j = 0, m = P.candCount[x]; j < m; j++) {
          int v = cnt[cl[j]];
          if (v) {
            c++;
            if (v > mx) mx = v;
          }
        }
        if (c == 0) {
          e.status = NOCAND;
          e.point = x;
          return 0;
        }
        maxcov[x] = mx;
        long key = (long)c * 1000000L + (long)(MAXC - mx) * 1000L + (999 - x);
        if (bestPoint < 0 || key < bestKey) {
          bestKey = key;
          bestPoint = x;
        }
      }
    }
    return 1;
  }

  bool capacityTooSmall(int hi, int r) {
    int hist[MAXC + 2];
    for (int c = 0; c <= MAXC + 1; c++) hist[c] = 0;
    for (int d = 0; d <= hi; d++) hist[cnt[d]]++;
    long capacity = 0;
    int left = r;
    for (int c = MAXC; c >= 1 && left > 0; c--) {
      int t = hist[c] < left ? hist[c] : left;
      capacity += (long)t * c;
      left -= t;
    }
    return capacity < npts;
  }

  bool greedyDualExceeds(int hi, int r) {
    int bucketStart[MAXC + 2];
    for (int c = 0; c <= MAXC + 1; c++) bucketStart[c] = 0;
    for (int i = 0; i < npts; i++) bucketStart[maxcov[pts[i]] + 1]++;
    for (int c = 1; c <= MAXC + 1; c++) bucketStart[c] += bucketStart[c - 1];
    for (int i = 0; i < npts; i++) order[bucketStart[maxcov[pts[i]]]++] = pts[i];
    for (int d = 0; d <= hi; d++) {
      slack[d] = SCALE;
      rem[d] = cnt[d];
    }
    u64 ysum = 0;
    for (int i = 0; i < npts; i++) {
      int x = order[i];
      const int* cl = P.cands[x];
      int m = P.candCount[x];
      u64 y = SCALE;
      for (int j = 0; j < m; j++) {
        int d = cl[j];
        if (cnt[d]) {
          u64 v = (slack[d] * inverse[rem[d]]) >> 32;
          if (v < y) y = v;
        }
      }
      certW[x] = y;
      ysum += y;
      for (int j = 0; j < m; j++) {
        int d = cl[j];
        if (cnt[d]) {
          slack[d] -= y;
          rem[d]--;
        }
      }
    }
    for (int i = 0; i < npts; i++) {
      int x = order[i];
      const int* cl = P.cands[x];
      int m = P.candCount[x];
      u64 y = SCALE;
      for (int j = 0; j < m; j++) {
        int d = cl[j];
        if (cnt[d] && slack[d] < y) y = slack[d];
      }
      if (!y) continue;
      certW[x] += y;
      ysum += y;
      for (int j = 0; j < m; j++) {
        int d = cl[j];
        if (cnt[d]) slack[d] -= y;
      }
    }
    certScale = SCALE;
    return ysum > (u64)r * SCALE;
  }

  bool weightsDualExceeds(int hi, int r) {
    int m = npts;
    for (int d = 0; d <= hi; d++) {
      rowLen[d] = 0;
      load[d] = 0;
    }
    for (int i = 0; i < m; i++) {
      int x = pts[i];
      int c = 0;
      for (int j = 0; j < P.candCount[x]; j++) {
        int d = P.cands[x][j];
        if (cnt[d]) {
          ptRow[i][c++] = d;
          rowPt[d][rowLen[d]++] = i;
        }
      }
      ptDeg[i] = c;
      price[i] = (u64)c;
      hits[i] = 0;
    }
    int maxLoad = 0;
    u64 total = 0;
    int done = 0;
    for (int stage = 0; stage < 31 && (m << stage) <= MWU_ROUNDS * m; stage++) {
      int target = m << stage;
      for (; done < target && maxLoad < MWU_MAX_LOAD; done++) {
        int bp = 0;
        u64 bv = price[0];
        for (int i = 1; i < m; i++)
          if (price[i] < bv) {
            bv = price[i];
            bp = i;
          }
        hits[bp]++;
        total++;
        for (int j = 0; j < ptDeg[bp]; j++) {
          int d = ptRow[bp][j];
          u64 delta = u64(1) << load[d];
          load[d]++;
          if (load[d] > maxLoad) maxLoad = load[d];
          for (int q = 0; q < rowLen[d]; q++) price[rowPt[d][q]] += delta;
        }
      }
      u64 weight = total;
      for (int d = 0; d <= hi; d++) loadSlack[d] = maxLoad - load[d];
      for (int i = 0; i < m; i++) {
        long v = maxLoad;
        for (int j = 0; j < ptDeg[i]; j++) {
          long s = loadSlack[ptRow[i][j]];
          if (s < v) v = s;
        }
        certW[pts[i]] = hits[i] + (u64)v;
        if (v > 0) {
          weight += (u64)v;
          for (int j = 0; j < ptDeg[i]; j++) loadSlack[ptRow[i][j]] -= v;
        }
      }
      certScale = (u64)maxLoad;
      if (weight > (u64)r * (u64)maxLoad) return true;
      if (maxLoad >= MWU_MAX_LOAD) break;
    }
    return false;
  }

  void branchCandidates(const Bits& U, Eval& e) {
    int x = bestPoint;
    e.point = x;
    int cd[MAXC];
    Bits cu[MAXC];
    int m = 0;
    for (int j = 0; j < P.candCount[x]; j++) {
      int d = P.cands[x][j];
      if (cnt[d]) {
        cd[m] = d;
        cu[m] = bitsAnd(P.cov[d], U);
        m++;
      }
    }
    e.nkeep = 0;
    e.ndom = 0;
    for (int i = 0; i < m; i++) {
      bool dominated = false;
      for (int j = 0; j < m && !dominated; j++) {
        if (j == i) continue;
        if (!bitsSubset(cu[i], cu[j])) continue;
        if (cnt[cd[j]] > cnt[cd[i]] || (cnt[cd[j]] == cnt[cd[i]] && cd[j] < cd[i])) dominated = true;
      }
      if (dominated)
        e.dom[e.ndom++] = cd[i];
      else
        e.keep[e.nkeep++] = cd[i];
    }
    const int* cc = cnt;
    std::sort(e.keep, e.keep + e.nkeep, [cc](int a, int b) {
      if (cc[a] != cc[b]) return cc[a] > cc[b];
      return a < b;
    });
  }

  void evaluate(const Bits& U, const Bits& F, int used, Eval& e) {
    if (bitsEmpty(U)) {
      e.status = SOLVED;
      return;
    }
    int r = P.k - used;
    if (r <= 0) {
      e.status = BUDGET;
      return;
    }
    int hi = bitsHighest(U);
    if (!scanPoints(U, F, hi, e)) return;
    if (capacityTooSmall(hi, r)) {
      e.status = CAPACITY;
      return;
    }
    if (greedyDualExceeds(hi, r) || weightsDualExceeds(hi, r)) {
      e.status = LPBOUND;
      return;
    }
    branchCandidates(U, e);
    e.status = BRANCH;
  }

  bool dfs(const Bits& U, const Bits& F, int used) {
    nodes++;
    if ((nodes & 0xFFFFF) == 0 && stop && stop->load(std::memory_order_relaxed)) aborted = true;
    if (aborted) return false;
    Eval e;
    evaluate(U, F, used, e);
    if (e.status == SOLVED) {
      solution.assign(stack, stack + used);
      return true;
    }
    if (e.status != BRANCH) return false;
    Bits F2 = F;
    for (int i = 0; i < e.ndom; i++) bitsSet(F2, e.dom[i]);
    for (int i = 0; i < e.nkeep; i++) {
      int d = e.keep[i];
      stack[used] = d;
      Bits U2 = bitsAndNot(U, P.cov[d]);
      if (dfs(U2, F2, used + 1)) return true;
      if (aborted) return false;
      bitsSet(F2, d);
    }
    return false;
  }

  bool runFrom(const std::vector<int>& D, const std::vector<int>& Fl) {
    Bits U = P.full, F;
    bitsClear(F);
    for (size_t i = 0; i < D.size(); i++) {
      stack[i] = D[i];
      U = bitsAndNot(U, P.cov[D[i]]);
    }
    for (int f : Fl) bitsSet(F, f);
    return dfs(U, F, (int)D.size());
  }
};

static std::string listString(const std::vector<int>& v) {
  if (v.empty()) return "-";
  std::string s;
  for (size_t i = 0; i < v.size(); i++) {
    if (i) s += ",";
    s += std::to_string(v[i]);
  }
  return s;
}

static std::vector<int> parseList(const std::string& s) {
  std::vector<int> v;
  if (s == "-" || s.empty()) return v;
  size_t i = 0;
  while (i < s.size()) {
    size_t j = s.find(',', i);
    if (j == std::string::npos) j = s.size();
    v.push_back(atoi(s.substr(i, j - i).c_str()));
    i = j + 1;
  }
  return v;
}

static std::vector<int> bitsList(const Bits& b, int n) {
  std::vector<int> v;
  for (int x = 0; x <= n; x++)
    if (bitsTest(b, x)) v.push_back(x);
  return v;
}

static double nowSeconds() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static int cmdCheck(int argc, char** argv) {
  if (argc < 5) return 2;
  int n = atoi(argv[2]), k = atoi(argv[3]);
  std::vector<int> d = parseList(argv[4]);
  std::string why;
  if (checkCover(d, n, k, why)) {
    printf("CHECK OK k=%d N=%d size=%zu\n", k, n, d.size());
    return 0;
  }
  printf("CHECK FAIL k=%d N=%d %s\n", k, n, why.c_str());
  return 1;
}

static int solveOne(int n, int k, u64& nodes, std::vector<int>& cover) {
  setupProblem(n, k);
  Searcher* s = new Searcher();
  bool ok = s->runFrom({}, {});
  nodes = s->nodes;
  cover = s->solution;
  delete s;
  if (ok) {
    std::string why;
    if (!checkCover(cover, n, k, why)) {
      fprintf(stderr, "internal error: reported cover fails check: %s\n", why.c_str());
      exit(3);
    }
  }
  return ok ? 1 : 0;
}

static int cmdSolve(int argc, char** argv) {
  if (argc < 4) return 2;
  int n = atoi(argv[2]), k = atoi(argv[3]);
  u64 nodes;
  std::vector<int> cover;
  double t0 = nowSeconds();
  int ok = solveOne(n, k, nodes, cover);
  double t = nowSeconds() - t0;
  if (ok)
    printf("RESULT k=%d N=%d COVERS %s nodes=%llu seconds=%.3f\n", k, n, listString(cover).c_str(),
           (unsigned long long)nodes, t);
  else
    printf("RESULT k=%d N=%d INFEASIBLE nodes=%llu seconds=%.3f\n", k, n, (unsigned long long)nodes, t);
  return 0;
}

static int cmdQtable(int argc, char** argv) {
  if (argc < 3) return 2;
  int nmax = atoi(argv[2]);
  int k = 1;
  for (int n = 0; n <= nmax; n++) {
    while (true) {
      u64 nodes;
      std::vector<int> cover;
      if (solveOne(n, k, nodes, cover)) {
        printf("q %d %d %s\n", n, k, listString(cover).c_str());
        fflush(stdout);
        break;
      }
      k++;
    }
  }
  return 0;
}

struct Splitter {
  int depth;
  FILE* out;
  Searcher* s;
  u64 topnodes = 0;
  u64 records = 0;
  int pieces = 0;
  bool found = false;

  void emit(const std::string& line) {
    fputs(line.c_str(), out);
    fputc('\n', out);
    records++;
  }

  void rec(const Bits& U, const Bits& F, std::vector<int>& D, const std::string& path) {
    if (found) return;
    std::string base = "path=" + path + " D=" + listString(D) + " F=" + listString(bitsList(F, P.n));
    if ((int)D.size() >= depth) {
      emit("PIECE id=" + std::to_string(pieces) + " " + base);
      pieces++;
      return;
    }
    topnodes++;
    Eval e;
    s->evaluate(U, F, (int)D.size(), e);
    if (e.status == SOLVED) {
      std::string why;
      if (!checkCover(D, P.n, P.k, why)) {
        fprintf(stderr, "internal error: top-level cover fails check: %s\n", why.c_str());
        exit(3);
      }
      emit("COVER " + base);
      found = true;
      return;
    }
    if (e.status == BUDGET) {
      emit("CLOSED " + base + " reason=budget");
      return;
    }
    if (e.status == NOCAND) {
      emit("CLOSED " + base + " reason=nocand point=" + std::to_string(e.point));
      return;
    }
    if (e.status == CAPACITY) {
      emit("CLOSED " + base + " reason=capacity");
      return;
    }
    if (e.status == LPBOUND) {
      std::string w;
      for (int x = 0; x <= P.n; x++)
        if (bitsTest(U, x) && s->certW[x]) {
          if (!w.empty()) w += ",";
          w += std::to_string(x) + ":" + std::to_string(s->certW[x]);
        }
      if (w.empty()) w = "-";
      emit("CLOSED " + base + " reason=lp scale=" + std::to_string(s->certScale) + " weights=" + w);
      return;
    }
    std::vector<int> keep(e.keep, e.keep + e.nkeep), dom(e.dom, e.dom + e.ndom);
    emit("INTERNAL " + base + " point=" + std::to_string(e.point) + " keep=" + listString(keep) +
         " dom=" + listString(dom));
    Bits F2 = F;
    for (int d : dom) bitsSet(F2, d);
    for (size_t i = 0; i < keep.size(); i++) {
      int d = keep[i];
      D.push_back(d);
      rec(bitsAndNot(U, P.cov[d]), F2, D, path + "." + std::to_string(i));
      D.pop_back();
      if (found) return;
      bitsSet(F2, d);
    }
  }
};

static int cmdSplit(int argc, char** argv) {
  if (argc < 6) return 2;
  int n = atoi(argv[2]), k = atoi(argv[3]), depth = atoi(argv[4]);
  std::string path = argv[5];
  setupProblem(n, k);
  std::string tmp = path + ".tmp";
  FILE* f = fopen(tmp.c_str(), "w");
  if (!f) {
    perror("open manifest");
    return 1;
  }
  Splitter sp;
  sp.depth = depth;
  sp.out = f;
  sp.s = new Searcher();
  fprintf(f, "MANIFEST N=%d K=%d depth=%d\n", n, k, depth);
  std::vector<int> D;
  Bits F;
  bitsClear(F);
  sp.rec(P.full, F, D, "r");
  fprintf(f, "END records=%llu pieces=%d topnodes=%llu cover=%d\n", (unsigned long long)sp.records, sp.pieces,
          (unsigned long long)sp.topnodes, sp.found ? 1 : 0);
  if (fflush(f) || fsync(fileno(f)) || fclose(f)) {
    perror("write manifest");
    return 1;
  }
  if (rename(tmp.c_str(), path.c_str())) {
    perror("rename manifest");
    return 1;
  }
  printf("SPLIT N=%d K=%d depth=%d pieces=%d topnodes=%llu cover=%d\n", n, k, depth, sp.pieces,
         (unsigned long long)sp.topnodes, sp.found ? 1 : 0);
  return 0;
}

struct PieceSpec {
  int id;
  std::string path;
  std::string dstr;
  std::string fstr;
};

static std::string field(const std::string& line, const std::string& key) {
  std::string pat = " " + key + "=";
  size_t p = line.find(pat);
  if (p == std::string::npos) return "";
  p += pat.size();
  size_t q = line.find(' ', p);
  if (q == std::string::npos) q = line.size();
  return line.substr(p, q - p);
}

static bool readManifest(const std::string& path, int& n, int& k, std::vector<PieceSpec>& pieces) {
  FILE* f = fopen(path.c_str(), "r");
  if (!f) return false;
  std::string line;
  bool header = false, end = false;
  int declared = -1;
  char buf[1 << 16];
  while (fgets(buf, sizeof buf, f)) {
    line.assign(buf);
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
    if (line.compare(0, 9, "MANIFEST ") == 0) {
      n = atoi(field(line, "N").c_str());
      k = atoi(field(line, "K").c_str());
      header = true;
    } else if (line.compare(0, 6, "PIECE ") == 0) {
      PieceSpec p;
      p.id = atoi(field(line, "id").c_str());
      p.path = field(line, "path");
      p.dstr = field(line, "D");
      p.fstr = field(line, "F");
      if (p.id != (int)pieces.size()) {
        fclose(f);
        return false;
      }
      pieces.push_back(p);
    } else if (line.compare(0, 4, "END ") == 0) {
      declared = atoi(field(line, "pieces").c_str());
      end = true;
    }
  }
  fclose(f);
  return header && end && declared == (int)pieces.size();
}

static bool pieceFinished(const std::string& p, const PieceSpec& spec) {
  FILE* f = fopen(p.c_str(), "r");
  if (!f) return false;
  char buf[1 << 14];
  std::string line;
  bool ok = fgets(buf, sizeof buf, f) != nullptr;
  fclose(f);
  if (!ok) return false;
  line.assign(buf);
  if (line.empty() || line.back() != '\n') return false;
  line.pop_back();
  std::string status = field(line, "status");
  return line.compare(0, 6, "PIECE ") == 0 && atoi(field(line, "id").c_str()) == spec.id &&
         field(line, "D") == spec.dstr && field(line, "F") == spec.fstr && !field(line, "nodes").empty() &&
         (status == "INFEASIBLE" || status == "COVERS");
}

static bool writeAtomic(const std::string& path, const std::string& content) {
  std::string tmp = path + ".tmp";
  FILE* f = fopen(tmp.c_str(), "w");
  if (!f) return false;
  fputs(content.c_str(), f);
  if (fflush(f) || fclose(f)) return false;
  return rename(tmp.c_str(), path.c_str()) == 0;
}

static int cmdRun(int argc, char** argv) {
  if (argc < 5) return 2;
  std::string manifest = argv[2], outdir = argv[3];
  int threads = atoi(argv[4]);
  int n, k;
  std::vector<PieceSpec> pieces;
  if (!readManifest(manifest, n, k, pieces)) {
    fprintf(stderr, "bad manifest %s\n", manifest.c_str());
    return 1;
  }
  setupProblem(n, k);
  mkdir(outdir.c_str(), 0755);
  std::vector<int> todo;
  for (auto& p : pieces)
    if (!pieceFinished(outdir + "/p" + std::to_string(p.id) + ".txt", p)) todo.push_back(p.id);
  fprintf(stderr, "RUN N=%d K=%d pieces=%zu todo=%zu threads=%d\n", n, k, pieces.size(), todo.size(), threads);
  std::atomic<size_t> next(0);
  std::atomic<bool> stop(false);
  std::atomic<u64> doneNodes(0);
  std::atomic<int> donePieces(0);
  std::atomic<int> failures(0);
  std::mutex io;
  double t0 = nowSeconds();
  auto worker = [&]() {
    Searcher* s = new Searcher();
    s->stop = &stop;
    while (!stop.load()) {
      size_t i = next.fetch_add(1);
      if (i >= todo.size()) break;
      const PieceSpec& p = pieces[todo[i]];
      s->nodes = 0;
      s->aborted = false;
      s->solution.clear();
      double ts = nowSeconds();
      bool ok = s->runFrom(parseList(p.dstr), parseList(p.fstr));
      double te = nowSeconds() - ts;
      if (s->aborted) break;
      std::string line = "PIECE id=" + std::to_string(p.id) + " N=" + std::to_string(n) + " K=" + std::to_string(k) +
                         " path=" + p.path + " D=" + p.dstr + " F=" + p.fstr;
      char tail[128];
      if (ok) {
        std::string why;
        if (!checkCover(s->solution, n, k, why)) {
          std::lock_guard<std::mutex> g(io);
          fprintf(stderr, "internal error: cover from piece %d fails check: %s\n", p.id, why.c_str());
          failures++;
          stop = true;
          break;
        }
        snprintf(tail, sizeof tail, " status=COVERS nodes=%llu seconds=%.3f", (unsigned long long)s->nodes, te);
        line += tail;
        line += " cover=" + listString(s->solution);
        stop = true;
      } else {
        snprintf(tail, sizeof tail, " status=INFEASIBLE nodes=%llu seconds=%.3f", (unsigned long long)s->nodes, te);
        line += tail;
      }
      line += "\n";
      if (!writeAtomic(outdir + "/p" + std::to_string(p.id) + ".txt", line)) {
        std::lock_guard<std::mutex> g(io);
        fprintf(stderr, "cannot write result of piece %d\n", p.id);
        failures++;
        stop = true;
        break;
      }
      doneNodes += s->nodes;
      donePieces++;
    }
    delete s;
  };
  std::atomic<bool> finished(false);
  std::thread monitor([&]() {
    double last = nowSeconds();
    while (!finished.load()) {
      std::this_thread::sleep_for(std::chrono::milliseconds(200));
      double t = nowSeconds();
      if (t - last >= 60) {
        last = t;
        std::lock_guard<std::mutex> g(io);
        fprintf(stderr, "progress %d/%zu pieces nodes=%llu elapsed=%.0fs\n", donePieces.load(), todo.size(),
                (unsigned long long)doneNodes.load(), t - t0);
      }
    }
  });
  std::vector<std::thread> pool;
  for (int t = 0; t < threads; t++) pool.emplace_back(worker);
  for (auto& t : pool) t.join();
  finished = true;
  monitor.join();
  double el = nowSeconds() - t0;
  fprintf(stderr, "RUNDONE pieces=%d nodes=%llu seconds=%.1f rate=%.0f nodes/s\n", donePieces.load(),
          (unsigned long long)doneNodes.load(), el, el > 0 ? doneNodes.load() / el : 0.0);
  return failures.load() ? 1 : 0;
}

static int cmdSample(int argc, char** argv) {
  if (argc < 7) return 2;
  std::string manifest = argv[2];
  int count = atoi(argv[3]);
  unsigned seed = (unsigned)atoi(argv[4]);
  int threads = atoi(argv[5]);
  double budget = atof(argv[6]);
  int n, k;
  std::vector<PieceSpec> pieces;
  if (!readManifest(manifest, n, k, pieces)) {
    fprintf(stderr, "bad manifest\n");
    return 1;
  }
  setupProblem(n, k);
  std::vector<int> ids(pieces.size());
  for (size_t i = 0; i < ids.size(); i++) ids[i] = (int)i;
  std::mt19937_64 rng(seed);
  std::shuffle(ids.begin(), ids.end(), rng);
  if (count > (int)ids.size()) count = (int)ids.size();
  ids.resize(count);
  std::atomic<size_t> next(0);
  std::atomic<bool> stop(false);
  std::mutex io;
  double t0 = nowSeconds();
  auto worker = [&]() {
    Searcher* s = new Searcher();
    s->stop = &stop;
    while (true) {
      if (nowSeconds() - t0 > budget) stop = true;
      if (stop.load()) break;
      size_t i = next.fetch_add(1);
      if (i >= ids.size()) break;
      const PieceSpec& p = pieces[ids[i]];
      s->nodes = 0;
      s->aborted = false;
      double ts = nowSeconds();
      bool ok = s->runFrom(parseList(p.dstr), parseList(p.fstr));
      double te = nowSeconds() - ts;
      std::lock_guard<std::mutex> g(io);
      printf("SAMPLE id=%d order=%zu nodes=%llu seconds=%.3f status=%s\n", p.id, i, (unsigned long long)s->nodes, te,
             s->aborted ? "ABORTED" : (ok ? "COVERS" : "INFEASIBLE"));
      fflush(stdout);
    }
    delete s;
  };
  std::vector<std::thread> pool;
  for (int t = 0; t < threads; t++) pool.emplace_back(worker);
  for (auto& t : pool) t.join();
  printf("SAMPLEDONE pieces=%zu seconds=%.1f\n", pieces.size(), nowSeconds() - t0);
  return 0;
}

int main(int argc, char** argv) {
  if (argc < 2) {
    fprintf(stderr,
            "usage:\n  sqcover check N K list\n  sqcover solve N K\n  sqcover qtable NMAX\n"
            "  sqcover split N K DEPTH MANIFEST\n  sqcover run MANIFEST OUTDIR THREADS\n"
            "  sqcover sample MANIFEST COUNT SEED THREADS SECONDS\n");
    return 2;
  }
  std::string c = argv[1];
  int rc = 2;
  if (c == "check") rc = cmdCheck(argc, argv);
  else if (c == "solve") rc = cmdSolve(argc, argv);
  else if (c == "qtable") rc = cmdQtable(argc, argv);
  else if (c == "split") rc = cmdSplit(argc, argv);
  else if (c == "run") rc = cmdRun(argc, argv);
  else if (c == "sample") rc = cmdSample(argc, argv);
  if (rc == 2) fprintf(stderr, "bad arguments\n");
  return rc;
}
