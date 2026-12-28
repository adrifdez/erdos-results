#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace std;

struct Search {
    int n, r;
    vector<int> order;
    vector<vector<int>> setsCovering;
    vector<int> load;
    vector<int> chosen, best;
    long long nodes = 0;

    bool fits(int e) const {
        for (int s : setsCovering[e])
            if (load[s] >= r) return false;
        return true;
    }

    void place(int e, int delta) {
        for (int s : setsCovering[e]) load[s] += delta;
    }

    void dfs(size_t position) {
        ++nodes;
        int remaining = static_cast<int>(order.size() - position);
        if (static_cast<int>(chosen.size()) + remaining <= static_cast<int>(best.size())) return;
        if (position == order.size()) {
            best = chosen;
            return;
        }
        int e = order[position];
        if (fits(e)) {
            place(e, +1);
            chosen.push_back(e);
            dfs(position + 1);
            chosen.pop_back();
            place(e, -1);
        }
        dfs(position + 1);
    }
};

int main(int argc, char** argv) {
    int n = atoi(argv[1]);
    int r = atoi(argv[2]);
    vector<int> primes;
    for (int p = 2; p <= n; ++p) {
        bool prime = true;
        for (int d = 2; d * d <= p; ++d)
            if (p % d == 0) prime = false;
        if (prime) primes.push_back(p);
    }
    int count = static_cast<int>(primes.size());
    int choose = r < count ? r : count;
    vector<uint64_t> elementMask(n + 1, 0);
    for (int a = 1; a <= n; ++a)
        for (int i = 0; i < count; ++i)
            if (a % primes[i] == 0) elementMask[a] |= uint64_t(1) << i;
    Search search;
    search.n = n;
    search.r = r;
    search.setsCovering.assign(n + 1, {});
    vector<int> pick(choose);
    for (int i = 0; i < choose; ++i) pick[i] = i;
    int setIndex = 0;
    while (true) {
        uint64_t mask = 0;
        for (int i : pick) mask |= uint64_t(1) << i;
        for (int a = 1; a <= n; ++a)
            if ((elementMask[a] & ~mask) == 0) search.setsCovering[a].push_back(setIndex);
        ++setIndex;
        int i = choose - 1;
        while (i >= 0 && pick[i] == count - choose + i) --i;
        if (i < 0) break;
        ++pick[i];
        for (int j = i + 1; j < choose; ++j) pick[j] = pick[j - 1] + 1;
    }
    search.load.assign(setIndex, 0);
    for (int a = n; a >= 1; --a) search.order.push_back(a);
    auto start = chrono::steady_clock::now();
    search.dfs(0);
    double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
    printf("n=%d r=%d M=%zu sets=%d nodes=%lld time=%.2f witness", n, r, search.best.size(), setIndex, search.nodes, seconds);
    for (int a : search.best) printf(" %d", a);
    printf("\n");
    return 0;
}
