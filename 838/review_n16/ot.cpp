#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
typedef unsigned long long u64;
typedef long long ll;

const int MX = 16;
const int WORDS = 9;
typedef array<u64, WORDS> Key;

static int colexIdx[MX][MX][MX];
static ll binomTab[40][40];

ll binom(int n, int k) { if (k < 0 || n < 0 || k > n) return 0; return binomTab[n][k]; }

void initTables() {
  for (int n = 0; n < 40; n++) { binomTab[n][0] = 1; for (int k = 1; k <= n; k++) binomTab[n][k] = binomTab[n - 1][k - 1] + (k <= n - 1 ? binomTab[n - 1][k] : 0); }
  for (int c = 0; c < MX; c++) for (int b = 0; b < c; b++) for (int a = 0; a < b; a++) colexIdx[a][b][c] = (int)(binom(c, 3) + binom(b, 2) + a);
}

struct Chi {
  int n;
  int8_t s[MX][MX][MX];
  void clear(int nn) { n = nn; memset(s, 0, sizeof s); }
  void set(int a, int b, int c, int v) { s[a][b][c] = v; s[b][c][a] = v; s[c][a][b] = v; s[b][a][c] = -v; s[a][c][b] = -v; s[c][b][a] = -v; }
};

int sizeFromLen(size_t len) { for (int n = 3; n <= MX; n++) if ((size_t)binom(n, 3) == len) return n; return -1; }

bool parseLex(const string& str, Chi& X) {
  int n = sizeFromLen(str.size());
  if (n < 0) return false;
  X.clear(n);
  size_t i = 0;
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) {
    char ch = str[i++];
    if (ch != '0' && ch != '1') return false;
    X.set(a, b, c, ch == '1' ? 1 : -1);
  }
  return true;
}

string toLex(const Chi& X) {
  string r;
  for (int a = 0; a < X.n; a++) for (int b = a + 1; b < X.n; b++) for (int c = b + 1; c < X.n; c++) r.push_back(X.s[a][b][c] > 0 ? '1' : '0');
  return r;
}

Key keyOf(const Chi& X) {
  Key k{};
  for (int c = 0; c < X.n; c++) for (int b = 0; b < c; b++) for (int a = 0; a < b; a++) if (X.s[a][b][c] > 0) { int i = colexIdx[a][b][c]; k[i >> 6] |= 1ULL << (i & 63); }
  return k;
}

void fromKey(const Key& k, int n, Chi& X) {
  X.clear(n);
  for (int c = 0; c < n; c++) for (int b = 0; b < c; b++) for (int a = 0; a < b; a++) { int i = colexIdx[a][b][c]; X.set(a, b, c, (k[i >> 6] >> (i & 63) & 1) ? 1 : -1); }
}

inline int circuitSum(const Chi& X, int a, int b, int c, int d) { return X.s[b][c][d] - X.s[a][c][d] + X.s[a][b][d] - X.s[a][b][c]; }
inline bool convex4(const Chi& X, int a, int b, int c, int d) { return circuitSum(X, a, b, c, d) == 0; }

bool validChi(const Chi& X) {
  int n = X.n;
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) if (X.s[a][b][c] == 0) return false;
  for (int x = 0; x < n; x++)
    for (int a = 0; a < n; a++) if (a != x)
      for (int b = a + 1; b < n; b++) if (b != x)
        for (int c = b + 1; c < n; c++) if (c != x)
          for (int d = c + 1; d < n; d++) if (d != x) {
            int t1 = X.s[x][a][b] * X.s[x][c][d], t2 = -X.s[x][a][c] * X.s[x][b][d], t3 = X.s[x][a][d] * X.s[x][b][c];
            if (t1 == t2 && t2 == t3) return false;
          }
  return true;
}

bool acyclic(const Chi& X) {
  int n = X.n;
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) for (int d = c + 1; d < n; d++) if (abs(circuitSum(X, a, b, c, d)) == 4) return false;
  return true;
}

struct QTab { uint32_t q[MX + 1][MX + 1][MX + 1]; };

void buildQ(const Chi& X, QTab& Q) {
  int n = X.n;
  for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) for (int c = 0; c < n; c++) Q.q[a][b][c] = 0;
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) for (int d = c + 1; d < n; d++) if (convex4(X, a, b, c, d)) {
    int v[4] = {a, b, c, d};
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) for (int k = 0; k < 4; k++) if (i != j && j != k && i != k) { int l = 6 - i - j - k; Q.q[v[i]][v[j]][v[k]] |= 1u << v[l]; }
  }
}

void countRec(const QTab& Q, int* S, int sz, uint32_t cand, int maxk, ll* cnt) {
  cnt[sz]++;
  if (sz == maxk) return;
  uint32_t c = cand;
  while (c) {
    int e = __builtin_ctz(c); c &= c - 1;
    uint32_t nc = cand & ~((2u << e) - 1);
    for (int i = 0; i < sz && nc; i++) for (int j = i + 1; j < sz && nc; j++) nc &= Q.q[S[i]][S[j]][e];
    S[sz] = e;
    countRec(Q, S, sz + 1, nc, maxk, cnt);
  }
}

void convexCounts(const Chi& X, const QTab& Q, int maxk, ll* cnt) {
  for (int k = 0; k <= MX; k++) cnt[k] = 0;
  int S[MX];
  countRec(Q, S, 0, (X.n == 32 ? 0xffffffffu : ((1u << X.n) - 1)), maxk, cnt);
}

vector<int> hullVertices(const Chi& X) {
  int n = X.n;
  vector<char> interior(n, 0);
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) for (int d = c + 1; d < n; d++) {
    int C[4] = {X.s[b][c][d], -X.s[a][c][d], X.s[a][b][d], -X.s[a][b][c]};
    int sum = C[0] + C[1] + C[2] + C[3];
    if (sum == 2 || sum == -2) {
      int odd = sum > 0 ? -1 : 1;
      int v[4] = {a, b, c, d};
      for (int i = 0; i < 4; i++) if (C[i] == odd) interior[v[i]] = 1;
    }
  }
  vector<int> h;
  for (int a = 0; a < n; a++) if (!interior[a]) h.push_back(a);
  return h;
}

bool canonKey(const Chi& X, Key& best) {
  int n = X.n;
  vector<int> hull = hullVertices(X);
  bool have = false;
  int inv[MX], pos[MX];
  for (int a : hull) for (int sg = 1; sg >= -1; sg -= 2) {
    for (int b = 0; b < n; b++) if (b != a) { int p = 0; for (int c = 0; c < n; c++) if (c != a && c != b && sg * X.s[a][c][b] > 0) p++; pos[b] = p; }
    for (int i = 0; i < n; i++) inv[i] = -1;
    inv[0] = a;
    bool ok = true;
    for (int b = 0; b < n; b++) if (b != a) { if (inv[1 + pos[b]] != -1) { ok = false; break; } inv[1 + pos[b]] = b; }
    if (!ok) return false;
    Key k{};
    int cmp = have ? 0 : -1;
    int word = 0;
    bool abort = false;
    for (int c = 0; c < n && !abort; c++) for (int b = 0; b < c && !abort; b++) for (int a2 = 0; a2 < b; a2++) {
      int i = colexIdx[a2][b][c];
      if (sg * X.s[inv[a2]][inv[b]][inv[c]] > 0) k[i >> 6] |= 1ULL << (i & 63);
      if ((i & 63) == 63 && cmp == 0) {
        word = i >> 6;
        if (k[word] > best[word]) { abort = true; break; }
        if (k[word] < best[word]) cmp = -1;
      }
    }
    if (abort) continue;
    if (cmp == 0) {
      for (int w = 0; w < WORDS; w++) { if (k[w] < best[w]) { cmp = -1; break; } if (k[w] > best[w]) { cmp = 1; break; } }
    }
    if (cmp < 0) { best = k; have = true; }
  }
  return have;
}

struct Weights {
  int N, mp;
  ll D, w[MX + 1], Xs;
};

Weights makeWeights(int N, int mp, ll X) {
  Weights W; W.N = N; W.mp = mp; W.D = 1;
  for (int k = 4; k <= min(8, mp); k++) { ll c = binom(mp, k); W.D = W.D / __gcd(W.D, c) * c; }
  for (int k = 0; k <= MX; k++) W.w[k] = 0;
  for (int k = 4; k <= min(8, mp); k++) W.w[k] = binom(N, k) * (W.D / binom(mp, k));
  W.Xs = X * W.D;
  return W;
}

ll scaledW(const Weights& W, const ll* c) { ll s = 0; for (int k = 4; k <= min(8, W.mp); k++) s += W.w[k] * c[k]; return s; }

struct Patterns { int m; uint32_t pat[MX][2 * MX]; int np[MX]; };

bool buildPatterns(const Chi& X, Patterns& P) {
  int m = X.n; P.m = m;
  for (int a = 0; a < m; a++) {
    vector<int> others;
    for (int b = 0; b < m; b++) if (b != a) others.push_back(b);
    int b0 = others[0];
    int eps[MX];
    eps[b0] = 1;
    for (int b : others) if (b != b0) eps[b] = X.s[a][b0][b] > 0 ? 1 : -1;
    vector<int> order(m - 1, -1);
    for (int b : others) {
      int p = 0;
      for (int c : others) if (c != b && eps[c] * eps[b] * X.s[a][c][b] > 0) p++;
      if (order[p] != -1) return false;
      order[p] = b;
    }
    int L = 2 * (m - 1), H = m - 1;
    P.np[a] = L;
    for (int g = 0; g < L; g++) {
      uint32_t mask = 0;
      for (int j = 0; j < H; j++) {
        bool plus = ((g - j + L) % L) < H;
        int b = order[j];
        int val = plus ? eps[b] : -eps[b];
        if (val > 0) mask |= 1u << b;
      }
      P.pat[a][g] = mask;
    }
  }
  return true;
}

struct ExtState {
  const Chi* X;
  const Patterns* P;
  int m;
  uint32_t chosen[MX];
  uint32_t qp[MX][MX];
  const QTab* Qm;
  ll w4, w5, budget, acc;
  function<void(ExtState&)> leaf;
  ll nodes;
  uint32_t A[MX][MX][2];
  uint32_t alive[MX + 1][MX];
};

void extRec(ExtState& E, int depth, uint32_t assigned) {
  E.nodes++;
  if (depth == E.m) { E.leaf(E); return; }
  const Chi& X = *E.X;
  uint32_t full = (1u << E.m) - 1;
  uint32_t un = full & ~assigned;
  int a = -1, bestc = 1000;
  for (uint32_t u = un; u; u &= u - 1) { int c = __builtin_ctz(u); int pc = __builtin_popcount(E.alive[depth][c]); if (pc < bestc) { bestc = pc; a = c; } }
  uint32_t rest = un & ~(1u << a);
  uint32_t gs = E.alive[depth][a];
  while (gs) {
    int g = __builtin_ctz(gs); gs &= gs - 1;
    uint32_t pt = E.P->pat[a][g];
    bool dead = false;
    for (uint32_t u = rest; u; u &= u - 1) { int c = __builtin_ctz(u); uint32_t al = E.alive[depth][c] & E.A[c][a][(pt >> c & 1) ^ 1]; if (!al) { dead = true; break; } E.alive[depth + 1][c] = al; }
    if (dead) continue;
    E.chosen[a] = pt;
    int added = 0; bool bad = false;
    for (uint32_t ux = assigned; ux && !bad; ux &= ux - 1) {
      int x = __builtin_ctz(ux);
      int sxa = (E.chosen[x] >> a & 1) ? 1 : -1;
      for (uint32_t uz = rest; uz; uz &= uz - 1) {
        int z = __builtin_ctz(uz);
        int saz = (pt >> z & 1) ? 1 : -1;
        int sxz = (E.chosen[x] >> z & 1) ? 1 : -1;
        int t = saz - sxz + sxa - X.s[x][a][z];
        if (t == 4 || t == -4) { bad = true; break; }
        uint32_t bz = 1u << z, ba = 1u << a, bx = 1u << x;
        if (t == 0) {
          added++;
          E.qp[x][a] |= bz; E.qp[a][x] |= bz;
          E.qp[x][z] |= ba; E.qp[z][x] |= ba;
          E.qp[a][z] |= bx; E.qp[z][a] |= bx;
        } else {
          E.qp[x][a] &= ~bz; E.qp[a][x] &= ~bz;
          E.qp[x][z] &= ~ba; E.qp[z][x] &= ~ba;
          E.qp[a][z] &= ~bx; E.qp[z][a] &= ~bx;
        }
      }
    }
    if (bad) continue;
    ll added5 = 0;
    if (E.w5) {
      for (uint32_t ux = assigned; ux; ux &= ux - 1) {
        int x = __builtin_ctz(ux);
        for (uint32_t uy = assigned & ~((2u << x) - 1); uy; uy &= uy - 1) {
          int y = __builtin_ctz(uy);
          if (E.qp[x][y] >> a & 1) added5 += __builtin_popcount(E.Qm->q[x][y][a] & E.qp[x][y] & E.qp[x][a] & E.qp[y][a] & rest);
        }
      }
    }
    ll inc = E.w4 * added + E.w5 * added5;
    if (E.acc + inc > E.budget) continue;
    E.acc += inc;
    extRec(E, depth + 1, assigned | (1u << a));
    E.acc -= inc;
  }
}

void enumerateExtensions(const Chi& X, const Patterns& P, const QTab* Qm, ll w4, ll w5, ll budget, function<void(ExtState&)> leaf, ll* nodes = nullptr) {
  ExtState E;
  E.X = &X; E.P = &P; E.m = X.n; E.Qm = Qm; E.w4 = w4; E.w5 = w5; E.budget = budget; E.acc = 0; E.leaf = leaf; E.nodes = 0;
  memset(E.qp, 0, sizeof E.qp);
  for (int c = 0; c < E.m; c++) {
    E.alive[0][c] = P.np[c] >= 32 ? 0xffffffffu : ((1u << P.np[c]) - 1);
    for (int b = 0; b < E.m; b++) {
      E.A[c][b][0] = E.A[c][b][1] = 0;
      for (int g = 0; g < P.np[c]; g++) E.A[c][b][(P.pat[c][g] >> b) & 1] |= 1u << g;
    }
  }
  extRec(E, 0, 0);
  if (nodes) *nodes += E.nodes;
}

void buildExtended(const Chi& X, const ExtState& E, Chi& Y) {
  int m = X.n;
  Y = X; Y.n = m + 1;
  for (int a = 0; a < m; a++) for (int b = a + 1; b < m; b++) Y.set(a, b, m, (E.chosen[a] >> b & 1) ? 1 : -1);
}

struct NewCounter {
  const QTab* Q;
  const uint32_t (*qp)[MX];
  ll cnt[MX + 2];
  int maxk;
  const ll* w;
  ll budget;
  ll acc;
  bool over;
};

void newRec(NewCounter& C, int* T, int sz, uint32_t cand) {
  if (C.over) return;
  C.cnt[sz + 1]++;
  C.acc += C.w[sz + 1];
  if (C.acc > C.budget) { C.over = true; return; }
  if (sz + 1 == C.maxk) return;
  uint32_t c = cand;
  while (c) {
    int e = __builtin_ctz(c); c &= c - 1;
    uint32_t nc = cand & ~((2u << e) - 1);
    for (int i = 0; i < sz && nc; i++) nc &= C.qp[T[i]][e];
    for (int i = 0; i < sz && nc; i++) for (int j = i + 1; j < sz && nc; j++) nc &= C.Q->q[T[i]][T[j]][e];
    T[sz] = e;
    newRec(C, T, sz + 1, nc);
    if (C.over) return;
  }
}

static ll unitW[MX + 2];

struct LevelStats { ll parents = 0, extensions = 0, survivors = 0, nodes = 0; ll minConv = LLONG_MAX; };

void sortUnique(vector<Key>& v) { sort(v.begin(), v.end()); v.erase(unique(v.begin(), v.end()), v.end()); }

vector<Key> stepLevel(const vector<Key>& parents, int m, int N, ll T, bool noPrune, int threads, LevelStats& st, vector<pair<ll, Key>>* finals) {
  int mp = m + 1;
  ll Xval = T - (1 + N + binom(N, 2) + binom(N, 3));
  Weights Wp = makeWeights(N, mp, Xval);
  bool last = (mp == N);
  vector<vector<Key>> out(threads);
  vector<LevelStats> ls(threads);
  vector<vector<pair<ll, Key>>> fin(threads);
  bool failed = false;
#pragma omp parallel for schedule(dynamic, 16) num_threads(threads)
  for (size_t pi = 0; pi < parents.size(); pi++) {
    int tid = omp_get_thread_num();
    Chi X; fromKey(parents[pi], m, X);
    QTab* Q = new QTab; buildQ(X, *Q);
    ll cM[MX + 1];
    convexCounts(X, *Q, last ? MX : 8, cM);
    ll convM = 0; for (int k = 0; k <= MX; k++) convM += cM[k];
    Patterns P;
    if (!buildPatterns(X, P)) {
#pragma omp critical
      failed = true;
      delete Q; continue;
    }
    ll cMp[MX + 1]; for (int k = 0; k <= MX; k++) cMp[k] = cM[k];
    ll base = scaledW(Wp, cMp);
    ll bw4, bw5, bud;
    if (last) { bw4 = 1; bw5 = 1; bud = T - convM - 1 - m - binom(m, 2); }
    else { bw4 = Wp.w[4]; bw5 = Wp.w[5]; bud = Wp.Xs - base; }
    if (noPrune) bud = LLONG_MAX / 4;
    ls[tid].parents++;
    if (bud < 0) { delete Q; continue; }
    auto leaf = [&](ExtState& E) {
      ls[tid].extensions++;
      NewCounter C;
      C.Q = Q; C.qp = E.qp; for (int k = 0; k <= MX + 1; k++) C.cnt[k] = 0;
      if (last) {
        C.maxk = MX + 1; C.w = unitW; C.budget = noPrune ? LLONG_MAX : T - convM; C.acc = 0; C.over = false;
      } else {
        C.maxk = min(8, mp); C.w = Wp.w; C.budget = noPrune ? LLONG_MAX : Wp.Xs - base; C.acc = 0; C.over = false;
      }
      int Tbuf[MX];
      newRec(C, Tbuf, 0, (1u << m) - 1);
      if (C.over) return;
      Chi Y; buildExtended(X, E, Y);
      Key k;
      if (!canonKey(Y, k)) {
#pragma omp critical
        failed = true;
        return;
      }
      ls[tid].survivors++;
      if (last) {
        ll conv = convM + C.acc;
        ls[tid].minConv = min(ls[tid].minConv, conv);
        if (finals) fin[tid].push_back({conv, k});
      }
      out[tid].push_back(k);
      if (out[tid].size() > 3000000) sortUnique(out[tid]);
    };
    ll nodes = 0;
    enumerateExtensions(X, P, Q, bw4, bw5, bud, leaf, &nodes);
    ls[tid].nodes += nodes;
    delete Q;
  }
  if (failed) { fprintf(stderr, "internal failure (pattern/canon)\n"); exit(2); }
  vector<Key> all;
  for (int t = 0; t < threads; t++) { sortUnique(out[t]); all.insert(all.end(), out[t].begin(), out[t].end()); vector<Key>().swap(out[t]); }
  sortUnique(all);
  for (int t = 0; t < threads; t++) { st.parents += ls[t].parents; st.extensions += ls[t].extensions; st.survivors += ls[t].survivors; st.nodes += ls[t].nodes; st.minConv = min(st.minConv, ls[t].minConv); }
  if (finals) { for (int t = 0; t < threads; t++) finals->insert(finals->end(), fin[t].begin(), fin[t].end()); }
  return all;
}

vector<string> readLines(const string& fn) {
  vector<string> v; ifstream in(fn); string s;
  while (getline(in, s)) { while (!s.empty() && (s.back() == '\r' || s.back() == ' ')) s.pop_back(); if (!s.empty()) v.push_back(s); }
  return v;
}

int main(int argc, char** argv) {
  initTables();
  for (int k = 0; k <= MX + 1; k++) unitW[k] = 1;
  if (argc < 2) { fprintf(stderr, "modes: chain N T maxm threads [noprune] | check file N T | step file N T threads outfile | canon file outfile | brute maxm\n"); return 1; }
  string mode = argv[1];
  if (mode == "chain") {
    int N = atoi(argv[2]); ll T = atoll(argv[3]); int maxm = atoi(argv[4]); int threads = atoi(argv[5]);
    bool noPrune = argc > 6 && string(argv[6]) == "noprune";
    string dumpPrefix = argc > 7 ? argv[7] : "";
    int dumpMin = argc > 8 ? atoi(argv[8]) : 0;
    Chi X; X.clear(3); X.set(0, 1, 2, 1);
    Key k; canonKey(X, k);
    vector<Key> level{k};
    printf("N=%d T=%lld X=%lld noprune=%d\n", N, T, T - (1 + N + binom(N, 2) + binom(N, 3)), (int)noPrune);
    printf("m=3 kept=1\n"); fflush(stdout);
    for (int m = 3; m < maxm; m++) {
      auto t0 = chrono::steady_clock::now();
      LevelStats st;
      level = stepLevel(level, m, N, T, noPrune, threads, st, nullptr);
      double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
      printf("m=%d kept=%zu parents=%lld extensions_reached=%lld survivors=%lld nodes=%lld", m + 1, level.size(), st.parents, st.extensions, st.survivors, st.nodes);
      if (m + 1 == N) printf(" minConvAmongSurvivors=%lld", st.minConv == LLONG_MAX ? -1 : st.minConv);
      printf(" sec=%.1f\n", sec); fflush(stdout);
      if (!dumpPrefix.empty() && m + 1 >= dumpMin) {
        FILE* f = fopen((dumpPrefix + to_string(m + 1) + ".txt").c_str(), "w");
        for (auto& kk : level) { Chi Y; fromKey(kk, m + 1, Y); fprintf(f, "%s\n", toLex(Y).c_str()); }
        fclose(f);
      }
      if (level.empty()) break;
    }
    return 0;
  }
  if (mode == "check") {
    string fn = argv[2]; int N = atoi(argv[3]); ll T = atoll(argv[4]);
    auto lines = readLines(fn);
    ll Xval = T - (1 + N + binom(N, 2) + binom(N, 3));
    ll bad = 0, nonchi = 0, cyc = 0, overW = 0, dupCanon = 0;
    double maxW = 0, minW = 1e18;
    set<Key> seen;
    ll minConv = LLONG_MAX, maxConv = 0;
    for (auto& s : lines) {
      Chi X;
      if (!parseLex(s, X)) { bad++; continue; }
      if (!validChi(X)) nonchi++;
      if (!acyclic(X)) cyc++;
      QTab Q; buildQ(X, Q);
      ll c[MX + 1]; convexCounts(X, Q, MX, c);
      ll conv = 0; for (int k = 0; k <= MX; k++) conv += c[k];
      minConv = min(minConv, conv); maxConv = max(maxConv, conv);
      Weights W = makeWeights(N, X.n, Xval);
      ll sw = scaledW(W, c);
      if (sw > W.Xs) overW++;
      double wv = (double)sw / W.D; maxW = max(maxW, wv); minW = min(minW, wv);
      Key k; canonKey(X, k);
      if (!seen.insert(k).second) dupCanon++;
    }
    printf("lines=%zu parseErrors=%lld notChirotope=%lld notAcyclic=%lld W>X=%lld duplicateClasses=%lld minW=%.4f maxW=%.4f X=%lld minConv=%lld maxConv=%lld\n", lines.size(), bad, nonchi, cyc, overW, dupCanon, minW, maxW, Xval, minConv, maxConv);
    return 0;
  }
  if (mode == "convs") {
    auto lines = readLines(argv[2]);
    for (auto& s : lines) { Chi X; parseLex(s, X); QTab Q; buildQ(X, Q); ll c[MX + 1]; convexCounts(X, Q, MX, c); ll conv = 0; for (int k = 0; k <= MX; k++) conv += c[k]; printf("%lld\n", conv); }
    return 0;
  }
  if (mode == "canon") {
    auto lines = readLines(argv[2]);
    FILE* f = fopen(argv[3], "w");
    for (auto& s : lines) { Chi X; parseLex(s, X); Key k; canonKey(X, k); Chi Y; fromKey(k, X.n, Y); fprintf(f, "%s\n", toLex(Y).c_str()); }
    fclose(f);
    return 0;
  }
  if (mode == "step") {
    string fn = argv[2]; int N = atoi(argv[3]); ll T = atoll(argv[4]); int threads = atoi(argv[5]); string outfn = argv[6];
    bool noPrune = argc > 7 && string(argv[7]) == "noprune";
    auto lines = readLines(fn);
    vector<Key> parents; int m = -1;
    for (auto& s : lines) { Chi X; if (!parseLex(s, X)) { fprintf(stderr, "parse error\n"); return 1; } m = X.n; Key k; canonKey(X, k); parents.push_back(k); }
    size_t raw = parents.size(); sortUnique(parents);
    printf("parents lines=%zu distinctClasses=%zu m=%d\n", raw, parents.size(), m); fflush(stdout);
    auto t0 = chrono::steady_clock::now();
    LevelStats st;
    vector<pair<ll, Key>> finals;
    auto res = stepLevel(parents, m, N, T, noPrune, threads, st, &finals);
    double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    printf("m=%d kept=%zu extensions_reached=%lld survivors=%lld nodes=%lld", m + 1, res.size(), st.extensions, st.survivors, st.nodes);
    if (m + 1 == N) printf(" minConv=%lld", st.minConv == LLONG_MAX ? -1 : st.minConv);
    printf(" sec=%.1f\n", sec);
    FILE* f = fopen(outfn.c_str(), "w");
    for (auto& kk : res) { Chi Y; fromKey(kk, m + 1, Y); fprintf(f, "%s\n", toLex(Y).c_str()); }
    fclose(f);
    if (m + 1 == N) {
      map<ll, set<Key>> byConv;
      for (auto& pr : finals) byConv[pr.first].insert(pr.second);
      int shown = 0;
      for (auto& pr : byConv) { printf("conv=%lld classes=%zu\n", pr.first, pr.second.size()); if (++shown >= 15) break; }
    }
    return 0;
  }
  if (mode == "brute") {
    int maxm = atoi(argv[2]);
    Chi X; X.clear(3); X.set(0, 1, 2, 1);
    Key k; canonKey(X, k);
    vector<Key> level{k};
    for (int m = 3; m <= maxm; m++) {
      ll agree = 0, disagree = 0, invalidFromBT = 0;
      for (auto& kk : level) {
        Chi M; fromKey(kk, m, M);
        Patterns P; buildPatterns(M, P);
        set<vector<int>> bt;
        auto leaf = [&](ExtState& E) {
          Chi Y; buildExtended(M, E, Y);
          if (!validChi(Y) || !acyclic(Y)) invalidFromBT++;
          vector<int> v; for (int a = 0; a < m; a++) for (int b = a + 1; b < m; b++) v.push_back(Y.s[a][b][m]);
          bt.insert(v);
        };
        QTab* QM = new QTab; buildQ(M, *QM);
        enumerateExtensions(M, P, QM, 1, 1, LLONG_MAX / 4, leaf);
        delete QM;
        int np = m * (m - 1) / 2;
        ll bruteCount = 0; ll missing = 0;
        for (ll mask = 0; mask < (1LL << np); mask++) {
          Chi Y = M; Y.n = m + 1;
          int i = 0;
          vector<int> v;
          for (int a = 0; a < m; a++) for (int b = a + 1; b < m; b++) { int val = (mask >> i & 1) ? 1 : -1; i++; Y.set(a, b, m, val); v.push_back(val); }
          if (validChi(Y) && acyclic(Y)) { bruteCount++; if (!bt.count(v)) missing++; }
        }
        if (bruteCount == (ll)bt.size() && missing == 0) agree++; else disagree++;
      }
      printf("m=%d types=%zu bruteVsBacktrack agree=%lld disagree=%lld invalidFromBacktrack=%lld\n", m, level.size(), agree, disagree, invalidFromBT); fflush(stdout);
      LevelStats st;
      level = stepLevel(level, m, 16, 1000000000LL, true, 1, st, nullptr);
    }
    return 0;
  }
  return 1;
}
