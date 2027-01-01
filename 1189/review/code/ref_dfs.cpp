#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long u64;

static long gcdl(long a, long b) { return b ? gcdl(b, a % b) : a; }

static vector<long> mods;
static long L;
static vector<char> covered;
static vector<int> cnt;
static vector<char> used;
static u64 nodes;

static bool rec(long uncoveredCount) {
    ++nodes;
    if (uncoveredCount == 0) return true;
    long capacity = 0;
    for (size_t i = 0; i < mods.size(); ++i)
        if (!used[i]) capacity += L / mods[i];
    if (capacity < uncoveredCount) return false;
    long x = 0;
    while (cnt[x] > 0) ++x;
    for (size_t i = 0; i < mods.size(); ++i) {
        if (used[i]) continue;
        used[i] = 1;
        long r = x % mods[i];
        long newly = 0;
        for (long y = r; y < L; y += mods[i])
            if (cnt[y]++ == 0) ++newly;
        bool ok = rec(uncoveredCount - newly);
        for (long y = r; y < L; y += mods[i]) --cnt[y];
        used[i] = 0;
        if (ok) return true;
    }
    return false;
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
        cnt.assign(L, 0);
        used.assign(mods.size(), 0);
        nodes = 0;
        bool ok = rec(L);
        printf("%s nodes=%llu | %s\n", ok ? "COVERS" : "NOCOVER", (unsigned long long)nodes, line.c_str());
        fflush(stdout);
    }
    return 0;
}
