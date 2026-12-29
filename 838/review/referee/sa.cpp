#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

static int N;
static ll X[16], Y[16];
static int8_t chi[16][16][16];
static uint16_t quad[16][16][16];

static inline ll orient(int a, int b, int c) {
    return (X[b] - X[a]) * (Y[c] - Y[a]) - (Y[b] - Y[a]) * (X[c] - X[a]);
}

static bool buildChi() {
    for (int a = 0; a < N; a++)
        for (int b = a + 1; b < N; b++)
            for (int c = b + 1; c < N; c++) {
                ll d = orient(a, b, c);
                if (d == 0) return false;
                int s = d > 0 ? 1 : -1;
                chi[a][b][c] = s; chi[b][c][a] = s; chi[c][a][b] = s;
                chi[b][a][c] = -s; chi[a][c][b] = -s; chi[c][b][a] = -s;
            }
    return true;
}

static bool inTri(int d, int a, int b, int c) {
    int s1 = chi[a][b][d], s2 = chi[b][c][d], s3 = chi[c][a][d];
    return s1 == s2 && s2 == s3;
}

static void buildQuad() {
    memset(quad, 0, sizeof quad);
    for (int a = 0; a < N; a++)
        for (int b = a + 1; b < N; b++)
            for (int c = b + 1; c < N; c++)
                for (int d = c + 1; d < N; d++) {
                    bool convex = !inTri(d, a, b, c) && !inTri(c, a, b, d) && !inTri(b, a, c, d) && !inTri(a, b, c, d);
                    if (!convex) continue;
                    int v[4] = {a, b, c, d};
                    for (int i = 0; i < 4; i++) {
                        int o[3], k = 0;
                        for (int j = 0; j < 4; j++)
                            if (j != i) o[k++] = v[j];
                        int perm[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
                        for (auto& p : perm) quad[o[p[0]]][o[p[1]]][o[p[2]]] |= (uint16_t)(1u << v[i]);
                    }
                }
}

static void dfs(int* S, int sz, uint32_t cand, ll* cnt) {
    while (cand) {
        int j = __builtin_ctz(cand);
        cand &= cand - 1;
        uint32_t nc = cand;
        for (int x = 0; x < sz && nc; x++)
            for (int y = x + 1; y < sz && nc; y++) nc &= quad[S[x]][S[y]][j];
        cnt[sz + 1]++;
        S[sz] = j;
        dfs(S, sz + 1, nc, cnt);
    }
}

static ll conv(ll* cnt) {
    if (!buildChi()) return LLONG_MAX;
    buildQuad();
    for (int i = 0; i <= 16; i++) cnt[i] = 0;
    cnt[0] = 1;
    int S[16];
    dfs(S, 0, (1u << N) - 1, cnt);
    ll t = 0;
    for (int i = 0; i <= 16; i++) t += cnt[i];
    return t;
}

int main(int argc, char** argv) {
    string init = argv[1];
    ll iters = atoll(argv[2]);
    unsigned seed = atoi(argv[3]);
    double T0 = atof(argv[4]);
    ll recordBelow = atoll(argv[5]);
    string outPath = argv[6];
    mt19937_64 rng(seed);
    const ll R = 1000000;
    if (init == "random") {
        N = atoi(argv[7]);
        for (int i = 0; i < N; i++) { X[i] = rng() % R; Y[i] = rng() % R; }
    } else {
        ifstream in(init);
        N = 0;
        while (in >> X[N] >> Y[N]) N++;
    }
    ll cnt[17];
    ll cur = conv(cnt);
    while (cur == LLONG_MAX) {
        for (int i = 0; i < N; i++) { X[i] = rng() % R; Y[i] = rng() % R; }
        cur = conv(cnt);
    }
    ll best = cur;
    FILE* out = fopen(outPath.c_str(), "w");
    set<vector<ll>> recorded;
    uniform_real_distribution<double> U(0, 1);
    normal_distribution<double> G(0, 1);
    ll recCount = 0;
    for (ll it = 0; it < iters; it++) {
        double T = T0 * (1.0 - (double)it / iters);
        int i = rng() % N;
        ll ox = X[i], oy = Y[i];
        double scale = pow(10.0, 1.0 + 4.5 * U(rng));
        X[i] = llround(ox + G(rng) * scale);
        Y[i] = llround(oy + G(rng) * scale);
        if (X[i] < 0 || X[i] > R || Y[i] < 0 || Y[i] > R) { X[i] = ox; Y[i] = oy; continue; }
        ll c = conv(cnt);
        bool accept = c != LLONG_MAX && (c <= cur || (T > 0 && U(rng) < exp(-(double)(c - cur) / T)));
        if (!accept) { X[i] = ox; Y[i] = oy; continue; }
        cur = c;
        if (c < best) {
            best = c;
            fprintf(stderr, "it %lld best %lld c4..c7 %lld %lld %lld %lld\n", it, best, cnt[4], cnt[5], cnt[6], cnt[7]);
        }
        if (c <= recordBelow && recCount < 200000) {
            vector<ll> key;
            for (int k = 0; k < N; k++) { key.push_back(X[k]); key.push_back(Y[k]); }
            if (recorded.insert(key).second) {
                fprintf(out, "%d", N);
                for (int k = 0; k < N; k++) fprintf(out, " %lld %lld", X[k], Y[k]);
                fprintf(out, " conv %lld\n", c);
                recCount++;
            }
        }
    }
    fclose(out);
    printf("final best %lld recorded %lld\n", best, recCount);
    return 0;
}
