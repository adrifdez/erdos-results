#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;
using ll = long long;
using i128 = __int128;

struct Triple {
    int a, b, c, s;
};

struct Problem {
    int n;
    vector<Triple> triples;
    vector<vector<int>> byPoint;
};

Problem parse(int n, const string &bits) {
    Problem pr;
    pr.n = n;
    pr.byPoint.assign(n, {});
    size_t index = 0;
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            for (int c = b + 1; c < n; c++) {
                if (index >= bits.size()) {
                    fprintf(stderr, "short bit string\n");
                    exit(2);
                }
                int s = bits[index++] == '1' ? 1 : -1;
                int id = (int)pr.triples.size();
                pr.triples.push_back({a, b, c, s});
                pr.byPoint[a].push_back(id);
                pr.byPoint[b].push_back(id);
                pr.byPoint[c].push_back(id);
            }
    if (index != bits.size()) {
        fprintf(stderr, "bit string length mismatch\n");
        exit(2);
    }
    return pr;
}

inline double det(const vector<double> &x, const vector<double> &y, int a, int b, int c) {
    return (x[b] - x[a]) * (y[c] - y[a]) - (y[b] - y[a]) * (x[c] - x[a]);
}

bool exactCheck(const Problem &pr, const vector<ll> &X, const vector<ll> &Y) {
    for (const Triple &t : pr.triples) {
        i128 d = (i128)(X[t.b] - X[t.a]) * (Y[t.c] - Y[t.a]) - (i128)(Y[t.b] - Y[t.a]) * (X[t.c] - X[t.a]);
        if (d == 0) return false;
        if ((d > 0 ? 1 : -1) != t.s) return false;
    }
    return true;
}

int violations(const Problem &pr, const vector<double> &x, const vector<double> &y, double margin) {
    int bad = 0;
    for (const Triple &t : pr.triples)
        if (t.s * det(x, y, t.a, t.b, t.c) <= margin) bad++;
    return bad;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: realize n bits seconds [seed]\n");
        return 2;
    }
    int n = atoi(argv[1]);
    string bits = argv[2];
    double seconds = atof(argv[3]);
    unsigned seed = argc > 4 ? (unsigned)atoi(argv[4]) : 1u;
    Problem pr = parse(n, bits);
    mt19937_64 rng(seed);
    uniform_real_distribution<double> unit(0.0, 1.0);
    normal_distribution<double> gauss(0.0, 1.0);
    clock_t start = clock();
    ll restarts = 0;
    while ((double)(clock() - start) / CLOCKS_PER_SEC < seconds) {
        restarts++;
        vector<double> x(n), y(n);
        for (int i = 0; i < n; i++) x[i] = unit(rng), y[i] = unit(rng);
        int bad = violations(pr, x, y, 0.0);
        double temperature = 0.6;
        for (ll it = 0; it < 4000000 && bad > 0; it++) {
            int p = (int)(rng() % n);
            double step = pow(10.0, -4.0 * unit(rng));
            double nx = x[p] + step * gauss(rng), ny = y[p] + step * gauss(rng);
            int before = 0, after = 0;
            double ox = x[p], oy = y[p];
            for (int id : pr.byPoint[p]) {
                const Triple &t = pr.triples[id];
                if (t.s * det(x, y, t.a, t.b, t.c) <= 0) before++;
            }
            x[p] = nx, y[p] = ny;
            for (int id : pr.byPoint[p]) {
                const Triple &t = pr.triples[id];
                if (t.s * det(x, y, t.a, t.b, t.c) <= 0) after++;
            }
            int delta = after - before;
            if (delta <= 0 || unit(rng) < exp(-delta / temperature)) {
                bad += delta;
            } else {
                x[p] = ox, y[p] = oy;
            }
            if ((it & 4095) == 0) temperature = max(0.05, temperature * 0.995);
        }
        if (bad > 0) continue;
        double minX = *min_element(x.begin(), x.end()), maxX = *max_element(x.begin(), x.end());
        double minY = *min_element(y.begin(), y.end()), maxY = *max_element(y.begin(), y.end());
        double span = max(maxX - minX, maxY - minY);
        for (double scale = 1e3; scale <= 1e15; scale *= 10) {
            vector<ll> X(n), Y(n);
            for (int i = 0; i < n; i++) {
                X[i] = llround((x[i] - minX) / span * scale);
                Y[i] = llround((y[i] - minY) / span * scale);
            }
            if (exactCheck(pr, X, Y)) {
                printf("REALIZED restarts=%lld scale=%.0e\n", restarts, scale);
                for (int i = 0; i < n; i++) printf("%lld %lld\n", X[i], Y[i]);
                return 0;
            }
        }
    }
    printf("NOT_REALIZED restarts=%lld\n", restarts);
    return 1;
}
