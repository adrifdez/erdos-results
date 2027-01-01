#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64;

static long gcdl(long a, long b) { return b ? gcdl(b, a % b) : a; }

static vector<long> mods;
static long L;
static int words;
static vector<vector<vector<u64>>> masks;
static bool found;

static void rec(size_t idx, const vector<u64>& cov) {
    if (found) return;
    if (idx == mods.size()) {
        for (int k = 0; k < words; ++k) {
            u64 full = (k == words - 1 && (L & 63)) ? ((1ULL << (L & 63)) - 1) : ~0ULL;
            if ((cov[k] & full) != full) return;
        }
        found = true;
        return;
    }
    vector<u64> next(words);
    for (long r = 0; r < mods[idx]; ++r) {
        for (int k = 0; k < words; ++k) next[k] = cov[k] | masks[idx][r][k];
        rec(idx + 1, next);
        if (found) return;
    }
}

int main() {
    string line;
    while (getline(cin, line)) {
        if (line.empty() || line[0] == '#') continue;
        istringstream iss(line);
        mods.clear();
        long v;
        while (iss >> v) mods.push_back(v);
        L = 1;
        for (long m : mods) L = L / gcdl(L, m) * m;
        words = (int)((L + 63) / 64);
        masks.assign(mods.size(), {});
        for (size_t i = 0; i < mods.size(); ++i) {
            masks[i].assign(mods[i], vector<u64>(words, 0));
            for (long x = 0; x < L; ++x) masks[i][x % mods[i]][x >> 6] |= 1ULL << (x & 63);
        }
        found = false;
        rec(0, vector<u64>(words, 0));
        printf("%s | %s\n", found ? "COVERS" : "NOCOVER", line.c_str());
        fflush(stdout);
    }
    return 0;
}
