#include <bits/stdc++.h>
using namespace std;

int n;
int8_t chi[16][16][16];
vector<double> X, Y;
mt19937_64 rng;

inline int sgn(double v) { return v > 0 ? 1 : (v < 0 ? -1 : 0); }
inline int orient(int a, int b, int c) { return sgn((X[b] - X[a]) * (Y[c] - Y[a]) - (Y[b] - Y[a]) * (X[c] - X[a])); }

int violationsOf(int i) {
  int v = 0;
  for (int a = 0; a < n; a++) if (a != i) for (int b = a + 1; b < n; b++) if (b != i) if (orient(i, a, b) != chi[i][a][b]) v++;
  return v;
}

int totalViolations() {
  int v = 0;
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) if (orient(a, b, c) != chi[a][b][c]) v++;
  return v;
}

int main(int argc, char** argv) {
  string line = argv[1];
  double seconds = atof(argv[2]);
  rng.seed(atoll(argv[3]));
  n = 3; while ((size_t)(n * (n - 1) * (n - 2) / 6) < line.size()) n++;
  size_t idx = 0;
  for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) for (int c = b + 1; c < n; c++) {
    int v = line[idx++] == '1' ? 1 : -1;
    chi[a][b][c] = v; chi[b][c][a] = v; chi[c][a][b] = v; chi[b][a][c] = -v; chi[a][c][b] = -v; chi[c][b][a] = -v;
  }
  normal_distribution<double> g(0, 1);
  uniform_real_distribution<double> u(0, 1);
  auto t0 = chrono::steady_clock::now();
  int bestEver = INT_MAX;
  long long restarts = 0;
  while (chrono::duration<double>(chrono::steady_clock::now() - t0).count() < seconds) {
    restarts++;
    X.assign(n, 0); Y.assign(n, 0);
    for (int i = 0; i < n; i++) { X[i] = g(rng); Y[i] = g(rng); }
    int cur = totalViolations();
    double tau = 0.6;
    for (long long it = 0; it < 3000000 && cur > 0; it++) {
      int i = rng() % n;
      double ox = X[i], oy = Y[i];
      int before = violationsOf(i);
      double s = pow(10.0, -4.0 + 4.0 * u(rng));
      X[i] += g(rng) * s; Y[i] += g(rng) * s;
      int after = violationsOf(i);
      int d = after - before;
      if (d <= 0 || u(rng) < exp(-d / tau)) cur += d; else { X[i] = ox; Y[i] = oy; }
      if ((it & 65535) == 0) tau = max(0.05, tau * 0.97);
    }
    bestEver = min(bestEver, cur);
    if (cur == 0) {
      for (double scale = 1e6; scale <= 1e15; scale *= 10) {
        vector<long long> IX(n), IY(n);
        double mx = 0; for (int i = 0; i < n; i++) mx = max(mx, max(fabs(X[i]), fabs(Y[i])));
        for (int i = 0; i < n; i++) { IX[i] = llround(X[i] / mx * scale); IY[i] = llround(Y[i] / mx * scale); }
        bool ok = true;
        for (int a = 0; a < n && ok; a++) for (int b = a + 1; b < n && ok; b++) for (int c = b + 1; c < n && ok; c++) {
          __int128 d = (__int128)(IX[b] - IX[a]) * (IY[c] - IY[a]) - (__int128)(IY[b] - IY[a]) * (IX[c] - IX[a]);
          int o = d > 0 ? 1 : (d < 0 ? -1 : 0);
          if (o != chi[a][b][c]) ok = false;
        }
        if (ok) {
          printf("REALIZED restarts=%lld\n", restarts);
          for (int i = 0; i < n; i++) printf("%lld %lld\n", IX[i], IY[i]);
          return 0;
        }
      }
    }
  }
  printf("NOT_REALIZED_HEURISTIC restarts=%lld bestViolations=%d\n", restarts, bestEver);
  return 0;
}
