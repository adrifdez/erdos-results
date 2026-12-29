#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

int n;
vector<ll> X, Y;
mt19937_64 rng;

inline int orient(int a, int b, int c) {
  __int128 d = (__int128)(X[b] - X[a]) * (Y[c] - Y[a]) - (__int128)(Y[b] - Y[a]) * (X[c] - X[a]);
  return d > 0 ? 1 : (d < 0 ? -1 : 0);
}

uint32_t Q[16][16][16];
int8_t S3[16][16][16];

bool buildSigns() {
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) {
    int o = orient(a, b, c);
    if (o == 0) return false;
    S3[a][b][c] = o; S3[b][c][a] = o; S3[c][a][b] = o; S3[b][a][c] = -o; S3[a][c][b] = -o; S3[c][b][a] = -o;
  }
  return true;
}

void buildQ() {
  memset(Q, 0, sizeof Q);
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) for (int d = c + 1; d < n; d++) {
    int t = S3[b][c][d] - S3[a][c][d] + S3[a][b][d] - S3[a][b][c];
    if (t != 0) continue;
    int v[4] = {a, b, c, d};
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) for (int k = 0; k < 4; k++) if (i != j && j != k && i != k) Q[v[i]][v[j]][v[k]] |= 1u << v[6 - i - j - k];
  }
}

ll cnt;
void rec(int* S, int sz, uint32_t cand) {
  cnt++;
  uint32_t c = cand;
  while (c) {
    int e = __builtin_ctz(c); c &= c - 1;
    uint32_t nc = cand & ~((2u << e) - 1);
    for (int i = 0; i < sz && nc; i++) for (int j = i + 1; j < sz && nc; j++) nc &= Q[S[i]][S[j]][e];
    S[sz] = e;
    rec(S, sz + 1, nc);
  }
}

ll conv() {
  if (!buildSigns()) return LLONG_MAX;
  buildQ();
  cnt = 0;
  int S[16];
  rec(S, 0, (1u << n) - 1);
  return cnt;
}

int main(int argc, char** argv) {
  string fn = argv[1];
  double seconds = atof(argv[2]);
  rng.seed(atoll(argv[3]));
  string outfn = argv[4];
  ifstream in(fn);
  ll x, y;
  while (in >> x >> y) { X.push_back(x); Y.push_back(y); }
  n = X.size();
  vector<ll> bX = X, bY = Y;
  ll cur = conv(), best = cur;
  printf("start conv=%lld\n", cur); fflush(stdout);
  auto t0 = chrono::steady_clock::now();
  normal_distribution<double> gauss(0, 1);
  uniform_real_distribution<double> unif(0, 1);
  ll iters = 0, restarts = 0;
  double tau = 1.5;
  vector<ll> cX = X, cY = Y;
  while (true) {
    iters++;
    if ((iters & 1023) == 0) {
      double el = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
      if (el > seconds) break;
    }
    if (iters % 400000 == 0) {
      restarts++;
      if (restarts % 3 == 0) { X = bX; Y = bY; cur = best; }
      tau = 0.5 + 2.0 * unif(rng);
    }
    int i = rng() % n;
    ll ox = X[i], oy = Y[i];
    double r = unif(rng);
    if (r < 0.75) {
      double sigma = pow(10.0, 0.0 + 5.5 * unif(rng));
      X[i] += llround(gauss(rng) * sigma); Y[i] += llround(gauss(rng) * sigma);
    } else {
      int j = rng() % n, k = rng() % n;
      if (j == i || k == i || j == k) continue;
      double t = unif(rng);
      double sigma = pow(10.0, 1.0 + 4.0 * unif(rng));
      X[i] = llround(X[j] + t * (X[k] - X[j]) + gauss(rng) * sigma);
      Y[i] = llround(Y[j] + t * (Y[k] - Y[j]) + gauss(rng) * sigma);
    }
    if (llabs(X[i]) > 4000000 || llabs(Y[i]) > 4000000) { X[i] = ox; Y[i] = oy; continue; }
    ll nv = conv();
    if (nv == LLONG_MAX) { X[i] = ox; Y[i] = oy; continue; }
    ll d = nv - cur;
    if (d <= 0 || unif(rng) < exp(-d / tau)) {
      cur = nv;
      if (cur < best) {
        best = cur; bX = X; bY = Y;
        printf("iter=%lld best=%lld\n", iters, best); fflush(stdout);
        FILE* f = fopen(outfn.c_str(), "w");
        for (int a = 0; a < n; a++) fprintf(f, "%lld %lld\n", bX[a], bY[a]);
        fclose(f);
      }
    } else { X[i] = ox; Y[i] = oy; }
  }
  printf("done iters=%lld best=%lld\n", iters, best);
  return 0;
}
