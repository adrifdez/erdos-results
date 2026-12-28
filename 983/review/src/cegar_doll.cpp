#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <vector>

#include "cadical.hpp"

using namespace std;

struct Encoder {
    CaDiCaL::Solver* solver;
    int nextVar;

    int fresh() { return ++nextVar; }

    void clause(initializer_list<int> literals) {
        for (int lit : literals) solver->add(lit);
        solver->add(0);
    }

    vector<int> countUpTo(const vector<int>& inputs, size_t from, size_t to, int cap) {
        if (to - from == 1) return {inputs[from]};
        size_t middle = (from + to) / 2;
        vector<int> left = countUpTo(inputs, from, middle, cap);
        vector<int> right = countUpTo(inputs, middle, to, cap);
        int width = min<int>(static_cast<int>(left.size() + right.size()), cap);
        vector<int> out(width);
        for (int& v : out) v = fresh();
        for (int i = 0; i <= static_cast<int>(left.size()); ++i) {
            for (int j = 0; j <= static_cast<int>(right.size()); ++j) {
                if (i + j == 0) continue;
                int target = min(i + j, width) - 1;
                if (i > 0) solver->add(-left[i - 1]);
                if (j > 0) solver->add(-right[j - 1]);
                solver->add(out[target]);
                solver->add(0);
            }
        }
        return out;
    }

    void atMost(const vector<int>& literals, int bound) {
        if (static_cast<int>(literals.size()) <= bound) return;
        if (bound < 0) { solver->add(0); return; }
        vector<int> sums = countUpTo(literals, 0, literals.size(), bound + 1);
        clause({-sums[bound]});
    }
};

static uint64_t nextSameWeight(uint64_t x) {
    uint64_t smallest = x & (~x + 1);
    uint64_t ripple = x + smallest;
    uint64_t ones = (x ^ ripple) >> 2;
    return ripple | (ones / smallest);
}

int main(int argc, char** argv) {
    int n = atoi(argv[1]);
    int r = atoi(argv[2]);
    int target = atoi(argv[3]);
    int perRound = 8;
    map<int, int> prefixBound;
    {
        ifstream in(argv[4]);
        int rowN, rowR, rowM;
        while (in >> rowN >> rowR >> rowM)
            if (rowR == r && rowN < n) prefixBound[rowN] = rowM;
    }

    vector<int> primes;
    for (int p = 2; p <= n; ++p) {
        bool prime = true;
        for (int d = 2; d * d <= p; ++d)
            if (p % d == 0) prime = false;
        if (prime) primes.push_back(p);
    }
    int count = static_cast<int>(primes.size());
    int choose = min(r, count);
    vector<uint64_t> mask(n + 1, 0);
    for (int a = 1; a <= n; ++a)
        for (int i = 0; i < count; ++i)
            if (a % primes[i] == 0) mask[a] |= uint64_t(1) << i;
    CaDiCaL::Solver solver;
    Encoder encoder{&solver, n};
    vector<int> negated;
    for (int a = 1; a <= n; ++a) negated.push_back(-a);
    encoder.atMost(negated, n - target);
    vector<vector<int>> prefix(n + 1, vector<int>(target + 1, 0));
    for (int j = 1; j <= n; ++j) {
        for (int k = 1; k <= target; ++k) {
            prefix[j][k] = encoder.fresh();
            if (j > 1 && prefix[j - 1][k]) encoder.clause({-prefix[j - 1][k], prefix[j][k]});
            if (k == 1) encoder.clause({-j, prefix[j][k]});
            else if (j > 1) encoder.clause({-j, -prefix[j - 1][k - 1], prefix[j][k]});
        }
        if (j < n && prefixBound.count(j) && prefixBound[j] + 1 <= target) encoder.clause({-prefix[j][prefixBound[j] + 1]});
    }
    auto start = chrono::steady_clock::now();
    int rounds = 0, cuts = 0;
    vector<uint64_t> added;
    while (true) {
        int status = solver.solve();
        ++rounds;
        if (status == 20) {
            double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
            printf("n=%d r=%d T=%d UNSAT rounds=%d cuts=%d time=%.2f\n", n, r, target, rounds, cuts, seconds);
            return 0;
        }
        if (status != 10) { printf("n=%d r=%d T=%d ERROR status=%d\n", n, r, target, status); return 2; }
        vector<int> chosen;
        for (int a = 1; a <= n; ++a)
            if (solver.val(a) > 0) chosen.push_back(a);
        vector<pair<int, uint64_t>> violated;
        vector<int> relevant;
        for (int i = 0; i < count; ++i)
            for (int a : chosen)
                if (__builtin_popcountll(mask[a]) <= r && (mask[a] >> i & 1)) { relevant.push_back(i); break; }
        int relevantCount = static_cast<int>(relevant.size());
        int pick = min(r, relevantCount);
        vector<uint64_t> localMask;
        for (int a : chosen) {
            uint64_t local = 0;
            bool inside = true;
            for (int i = 0; i < count; ++i)
                if (mask[a] >> i & 1) {
                    auto it = find(relevant.begin(), relevant.end(), i);
                    if (it == relevant.end()) inside = false;
                    else local |= uint64_t(1) << (it - relevant.begin());
                }
            localMask.push_back(inside ? local : ~uint64_t(0));
        }
        uint64_t limit = uint64_t(1) << relevantCount;
        uint64_t local = pick == 0 ? 0 : (uint64_t(1) << pick) - 1;
        while (true) {
            int covered = 0;
            for (uint64_t m : localMask)
                if ((m & ~local) == 0) ++covered;
            if (covered > r) {
                uint64_t set = 0;
                for (int i = 0; i < relevantCount; ++i)
                    if (local >> i & 1) set |= uint64_t(1) << relevant[i];
                violated.push_back({covered, set});
            }
            if (pick == 0) break;
            local = nextSameWeight(local);
            if (local >= limit) break;
        }
        if (violated.empty()) {
            double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
            printf("n=%d r=%d T=%d SAT size=%zu rounds=%d cuts=%d time=%.2f witness", n, r, target, chosen.size(), rounds, cuts, seconds);
            for (int a : chosen) printf(" %d", a);
            printf("\n");
            return 0;
        }
        sort(violated.begin(), violated.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
        vector<int> usedElements;
        int taken = 0;
        for (const auto& [covered, primeSet] : violated) {
            if (taken >= perRound) break;
            bool overlaps = false;
            for (int a : usedElements)
                if ((mask[a] & ~primeSet) == 0) overlaps = true;
            if (taken > 0 && overlaps) continue;
            if (find(added.begin(), added.end(), primeSet) != added.end()) {
                printf("n=%d r=%d T=%d ERROR repeated cut\n", n, r, target);
                return 2;
            }
            added.push_back(primeSet);
            vector<int> coveredLiterals;
            for (int a = 1; a <= n; ++a)
                if ((mask[a] & ~primeSet) == 0) coveredLiterals.push_back(a);
            encoder.atMost(coveredLiterals, r);
            for (int a : chosen)
                if ((mask[a] & ~primeSet) == 0) usedElements.push_back(a);
            ++taken;
            ++cuts;
        }
    }
}
