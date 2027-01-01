#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <numeric>
#include <string>
#include <unordered_map>
#include <vector>

#ifndef BROKEN
#define BROKEN 0
#endif

using std::vector;

constexpr int brokenVariant = BROKEN;
constexpr int maxModuli = 64;
constexpr int maxModulus = 128;

struct Options {
    int prefixLength = 13;
    double timeLimit = 0;
    size_t cacheMax = 0;
    bool splitLevels = true;
    bool splitAll = false;
    bool polychromaticLast = true;
    vector<int> splitPrimes;
    bool countAll = false;
};

struct SearchResult {
    bool covers = false;
    bool aborted = false;
    vector<long long> levelNodes;
    vector<long long> levelSolves;
    long long prefixLeaves = 0;
    long long prefixNodes = 0;
    double seconds = 0;
    long long coveringCount = 0;
    vector<int> residues;
};

static double nowSeconds() {
    using clock = std::chrono::steady_clock;
    return std::chrono::duration<double>(clock::now().time_since_epoch()).count();
}

static long long lcmOf(const vector<int>& moduli) {
    long long value = 1;
    for (int m : moduli) value = std::lcm(value, (long long)m);
    return value;
}

static vector<int> primesWithExponentOne(int L) {
    vector<int> primes;
    int rest = L;
    for (int p = 2; p <= rest; p++) {
        if (rest % p) continue;
        int e = 0;
        while (rest % p == 0) {
            rest /= p;
            e++;
        }
        if (e == 1) primes.push_back(p);
    }
    return primes;
}

using AffineMap = std::pair<uint16_t, uint16_t>;

struct Candidate {
    int index;
    int residue;
    int gain;
};

struct Level {
    int N = 1;
    int Nin = 1;
    int q = 1;
    bool last = true;
    int absorb = 0;
    vector<uint8_t> compatible;
    vector<int> moduli;
    int K = 0;
    vector<uint8_t> residueTable;
    uint8_t allowed[maxModuli][maxModulus];
    int hist[maxModuli][maxModulus];
    int residue[maxModuli];
    vector<vector<uint16_t>> buffers;
    vector<uint16_t> committed;
    std::unordered_map<std::string, bool> cache;

    void prepare() {
        K = (int)moduli.size();
        residueTable.assign((size_t)N * std::max(K, 1), 0);
        for (int x = 0; x < N; x++)
            for (int i = 0; i < K; i++) residueTable[(size_t)x * K + i] = (uint8_t)(x % moduli[i]);
        buffers.assign(K + N + 3, vector<uint16_t>());
        resetAssignment();
    }

    void resetAssignment() {
        for (int i = 0; i < K; i++) {
            std::memset(allowed[i], 1, sizeof(allowed[i]));
            residue[i] = -1;
        }
        committed.clear();
    }

    uint16_t* buffer(int depth) {
        if ((int)buffers[depth].size() < N + 1) buffers[depth].resize(N + 1);
        return buffers[depth].data();
    }
};

class CoverSearch {
public:
    CoverSearch(const vector<int>& moduliIn, const Options& options) : options_(options) {
        moduli_ = moduliIn;
        std::sort(moduli_.begin(), moduli_.end());
        L_ = (int)lcmOf(moduli_);
        vector<int> primes = options_.splitLevels ? primesWithExponentOne(L_) : vector<int>();
        if (!options_.splitPrimes.empty()) {
            vector<int> chosen;
            for (int p : primes)
                if (std::find(options_.splitPrimes.begin(), options_.splitPrimes.end(), p) != options_.splitPrimes.end()) chosen.push_back(p);
            primes = chosen;
        } else if (!options_.splitAll && primes.size() > 1) {
            primes = {primes.back()};
        }
        int B = 1;
        for (int p : primes) B *= p;
        int N = L_ / B;
        levels_.emplace_back();
        levels_[0].N = N;
        levels_[0].Nin = N;
        levels_[0].q = 1;
        for (size_t j = 0; j < primes.size(); j++) {
            levels_.emplace_back();
            Level& lv = levels_.back();
            lv.Nin = N;
            lv.q = primes[j];
            N *= primes[j];
            lv.N = N;
        }
        for (int m : moduli_) {
            size_t level = 0;
            for (size_t j = 0; j < primes.size(); j++)
                if (m % primes[j] == 0) level = j + 1;
            levels_[level].moduli.push_back(m);
        }
        for (size_t j = 0; j < levels_.size(); j++) {
            levels_[j].last = j + 1 == levels_.size();
            levels_[j].prepare();
        }
        for (size_t j = levels_.size() - 1; j-- > 0;) levels_[j].absorb = maxFullyReachable(levels_[j + 1]) + levels_[j + 1].absorb;
        if (levels_.size() >= 2 && options_.polychromaticLast) {
            Level& before = levels_[levels_.size() - 2];
            const Level& last = levels_.back();
            before.compatible.assign(before.N, 0);
            for (int d = 0; d < before.N; d++) {
                int shared = 0;
                for (int m : last.moduli)
                    if (d % (m / last.q) == 0) shared++;
                before.compatible[d] = shared >= 2 * last.q - last.K && last.K >= last.q;
            }
        }
    }

    SearchResult run() {
        result_ = SearchResult();
        result_.levelNodes.assign(levels_.size(), 0);
        result_.levelSolves.assign(levels_.size(), 0);
        startTime_ = nowSeconds();
        Level& top = levels_[0];
        prefixCount_ = std::min(std::max(options_.prefixLength, 0), top.K);
        if ((long long)eulerPhi(top.N) * top.N > maxGroupSize) prefixCount_ = 0;
        vector<uint8_t> uncovered(top.N, 1);
        vector<AffineMap> group = prefixCount_ > 0 ? affineGroup(top.N) : vector<AffineMap>();
        prefixResidues_.assign(std::max(prefixCount_, 1), 0);
        enumeratePrefix(0, group, uncovered);
        result_.seconds = nowSeconds() - startTime_;
        if (result_.covers) assembleResidues();
        return result_;
    }

    const vector<int>& sortedModuli() const { return moduli_; }
    int modulusLcm() const { return L_; }
    std::string absorbBounds() const {
        std::string s;
        for (size_t j = 0; j + 1 < levels_.size(); j++) {
            if (j) s += "/";
            s += std::to_string(levels_[j].absorb);
        }
        return s.empty() ? "-" : s;
    }
    std::string levelShape() const {
        std::string s = std::to_string(levels_[0].N);
        for (size_t j = 1; j < levels_.size(); j++) s += "x" + std::to_string(levels_[j].q);
        return s;
    }

private:
    Options options_;
    vector<int> moduli_;
    int L_ = 1;
    vector<Level> levels_;
    SearchResult result_;
    double startTime_ = 0;
    bool stop_ = false;
    long long ticks_ = 0;
    int prefixCount_ = 0;
    static constexpr long long maxGroupSize = 30000000LL;
    vector<int> prefixResidues_;

    static int maxFullyReachable(const Level& lv) {
        vector<int> reduced;
        long long product = 1;
        long long spread = 0;
        for (int m : lv.moduli) {
            reduced.push_back(m / lv.q);
            product *= m / lv.q;
            spread += lv.Nin / (m / lv.q);
            if (product > 200000000LL) product = 200000001LL;
        }
        if (product > 200000000LL) return (int)std::min<long long>(lv.Nin, spread / lv.q);
        vector<int> count(lv.Nin, 0);
        int full = 0;
        int best = 0;
        fullyReachableSearch(lv, reduced, 0, count, full, best);
        return best;
    }

    static void fullyReachableSearch(const Level& lv, const vector<int>& reduced, size_t i, vector<int>& count, int& full, int& best) {
        if (i == reduced.size()) {
            best = std::max(best, full);
            return;
        }
        int mp = reduced[i];
        int classes = i == 0 ? 1 : mp;
        for (int r = 0; r < classes; r++) {
            for (int x = r; x < lv.Nin; x += mp)
                if (++count[x] == lv.q) full++;
            fullyReachableSearch(lv, reduced, i + 1, count, full, best);
            for (int x = r; x < lv.Nin; x += mp)
                if (count[x]-- == lv.q) full--;
        }
    }

    bool checkTime() {
        if ((++ticks_ & 0x3FFF) != 0) return false;
        if (options_.timeLimit > 0 && nowSeconds() - startTime_ > options_.timeLimit) {
            result_.aborted = true;
            stop_ = true;
            return true;
        }
        return false;
    }

    static int eulerPhi(int n) {
        int count = 0;
        for (int u = 1; u <= n; u++)
            if (std::gcd(u % n, n) == 1) count++;
        return count;
    }

    static vector<AffineMap> affineGroup(int n) {
        vector<AffineMap> group;
        for (int u = 1; u <= n; u++) {
            if (std::gcd(u % n, n) != 1) continue;
            for (int c = 0; c < n; c++) group.push_back({(uint16_t)(u % n), (uint16_t)c});
        }
        return group;
    }

    vector<int> canonicalResidues(int m, const vector<AffineMap>& stab) const {
        vector<uint8_t> seen((size_t)m * m, 0);
        vector<std::pair<int, int>> maps;
        for (const auto& g : stab) {
            int u = g.first % m, c = g.second % m;
            size_t key = (size_t)u * m + c;
            if (!seen[key]) {
                seen[key] = 1;
                maps.push_back({u, c});
            }
        }
        vector<int> reps;
        for (int b = 0; b < m; b++) {
            bool isMin = true;
            for (const auto& mc : maps) {
                if ((mc.first * b + mc.second) % m < b) {
                    isMin = false;
                    break;
                }
            }
            if (isMin) reps.push_back(b);
        }
        if constexpr (brokenVariant == 3) {
            if (reps.size() > 1) reps.pop_back();
        }
        return reps;
    }

    bool prefixCapacityAllows(int level, const vector<uint8_t>& uncovered) {
        Level& top = levels_[0];
        int n = 0;
        for (int y = 0; y < top.N; y++) n += uncovered[y];
        int capacity = top.last ? 0 : top.absorb;
        for (int i = level; i < top.K; i++) {
            int m = top.moduli[i];
            int best = 0;
            for (int r = 0; r < m; r++) {
                int c = 0;
                for (int y = r; y < top.N; y += m) c += uncovered[y];
                best = std::max(best, c);
            }
            capacity += best;
        }
        return capacity >= n;
    }

    void enumeratePrefix(int level, const vector<AffineMap>& stab, const vector<uint8_t>& uncovered) {
        if (stop_) return;
        Level& top = levels_[0];
        result_.prefixNodes++;
        if (!prefixCapacityAllows(level, uncovered)) return;
        if (level >= prefixCount_) {
            result_.prefixLeaves++;
            top.resetAssignment();
            vector<uint16_t> targets;
            for (int y = 0; y < top.N; y++)
                if (uncovered[y]) targets.push_back((uint16_t)y);
            uint64_t unassigned = 0;
            for (int i = level; i < top.K; i++) unassigned |= 1ULL << i;
            result_.levelSolves[0]++;
            if (dfs(0, 0, targets.data(), (int)targets.size(), unassigned, true)) {
                for (int i = 0; i < level; i++) top.residue[i] = prefixResidues_[i];
                result_.covers = true;
                stop_ = true;
            }
            return;
        }
        int m = top.moduli[level];
        for (int b : canonicalResidues(m, stab)) {
            vector<AffineMap> nextStab;
            for (const auto& g : stab)
                if (((long long)g.first * b + g.second) % m == b) nextStab.push_back(g);
            vector<uint8_t> next = uncovered;
            for (int y = b; y < top.N; y += m) next[y] = 0;
            prefixResidues_[level] = b;
            enumeratePrefix(level + 1, nextStab, next);
            if (stop_) return;
        }
    }

    void storeLevel(Level& lv, std::string&& key, bool ok) {
        if (options_.cacheMax && lv.cache.size() >= options_.cacheMax) lv.cache.clear();
        lv.cache.emplace(std::move(key), ok);
    }

    bool solveLevel(int j, const vector<uint16_t>& input, bool capture) {
        Level& lv = levels_[j];
        if (input.empty()) {
            for (size_t h = j; h < levels_.size(); h++) levels_[h].resetAssignment();
            return true;
        }
        std::string key;
        if (!capture) {
            key.assign((lv.Nin + 7) / 8, '\0');
            for (uint16_t p : input) key[p >> 3] |= (char)(1 << (p & 7));
            auto it = lv.cache.find(key);
            if (it != lv.cache.end()) return it->second;
        }
        result_.levelSolves[j]++;
        lv.resetAssignment();
        if (lv.last && j > 0 && options_.polychromaticLast) {
            bool ok = solvePolychromatic(j, input);
            if (stop_) return false;
            if (!capture) storeLevel(lv, std::move(key), ok);
            return ok;
        }
        uint16_t* targets = lv.buffer(0);
        int n = 0;
        for (uint16_t p : input)
            for (int k = 0; k < lv.q; k++) targets[n++] = (uint16_t)(p + k * lv.Nin);
        uint64_t unassigned = lv.K == 64 ? ~0ULL : ((1ULL << lv.K) - 1);
        bool ok = dfs(j, 0, targets, n, unassigned, capture);
        if (stop_) return false;
        if (!capture) storeLevel(lv, std::move(key), ok);
        return ok;
    }

    struct ClassOption {
        int residue;
        int size;
        vector<uint64_t> mask;
    };

    struct PolychromaticState {
        int q = 1;
        int P = 0;
        int W = 0;
        int K = 0;
        vector<vector<ClassOption>> options;
        vector<int> suffixCapacity;
        vector<int> count;
        vector<int> choice;
        vector<int> color;
        long long nodes = 0;
    };

    bool solvePolychromatic(int j, const vector<uint16_t>& input) {
        Level& lv = levels_[j];
        PolychromaticState st;
        st.q = lv.q;
        st.P = (int)input.size();
        st.W = (st.P + 63) / 64;
        st.K = lv.K;
        st.options.assign(st.K, {});
        for (int i = 0; i < st.K; i++) {
            int mp = lv.moduli[i] / lv.q;
            for (int r = 0; r < mp; r++) {
                ClassOption option{r, 0, vector<uint64_t>(st.W, 0)};
                for (int k = 0; k < st.P; k++)
                    if (input[k] % mp == r) {
                        option.mask[k >> 6] |= 1ULL << (k & 63);
                        option.size++;
                    }
                if (option.size == 0) continue;
                bool duplicate = false;
                for (const ClassOption& other : st.options[i])
                    if (other.mask == option.mask) duplicate = true;
                if (!duplicate) st.options[i].push_back(option);
            }
            std::sort(st.options[i].begin(), st.options[i].end(), [](const ClassOption& a, const ClassOption& b) {
                if (a.size != b.size) return a.size > b.size;
                return a.residue < b.residue;
            });
        }
        st.suffixCapacity.assign(st.K + 1, 0);
        for (int i = st.K - 1; i >= 0; i--) {
            int mx = 0;
            for (const ClassOption& o : st.options[i]) mx = std::max(mx, o.size);
            st.suffixCapacity[i] = st.suffixCapacity[i + 1] + mx;
        }
        st.count.assign(st.P, 0);
        st.choice.assign(st.K, -1);
        st.color.assign(st.K, -1);
        bool ok = chooseClasses(lv, st, 0);
        if (ok) {
            for (int i = 0; i < st.K; i++) {
                if (st.choice[i] < 0) {
                    lv.residue[i] = 0;
                    continue;
                }
                int mp = lv.moduli[i] / lv.q;
                int r = st.options[i][st.choice[i]].residue;
                int c = st.color[i];
                int a = r;
                while (a % lv.q != c) a += mp;
                lv.residue[i] = a;
            }
        }
        result_.levelNodes[j] += st.nodes;
        return ok;
    }

    bool chooseClasses(Level& lv, PolychromaticState& st, int i) {
        st.nodes++;
        if (checkTime()) return false;
        int remaining = st.K - i;
        int deficit = 0;
        for (int k = 0; k < st.P; k++) {
            int need = st.q - st.count[k];
            if (need > remaining) return false;
            if (need > 0) deficit += need;
        }
        if constexpr (brokenVariant == 5) {
            if (deficit >= st.suffixCapacity[i] && deficit > 0) return false;
        } else {
            if (deficit > st.suffixCapacity[i]) return false;
        }
        if (i == st.K) return colorClasses(lv, st);
        for (size_t o = 0; o < st.options[i].size(); o++) {
            const ClassOption& option = st.options[i][o];
            for (int k = 0; k < st.P; k++)
                if ((option.mask[k >> 6] >> (k & 63)) & 1) st.count[k]++;
            st.choice[i] = (int)o;
            bool ok = chooseClasses(lv, st, i + 1);
            for (int k = 0; k < st.P; k++)
                if ((option.mask[k >> 6] >> (k & 63)) & 1) st.count[k]--;
            if (ok) return true;
            if (stop_) return false;
        }
        st.choice[i] = -1;
        return chooseClasses(lv, st, i + 1);
    }

    bool colorClasses(Level& lv, PolychromaticState& st) {
        vector<int> used;
        for (int i = 0; i < st.K; i++)
            if (st.choice[i] >= 0) used.push_back(i);
        vector<uint64_t> seen(st.P, 0);
        vector<int> left(st.P, 0);
        for (int i : used) {
            const ClassOption& option = st.options[i][st.choice[i]];
            for (int k = 0; k < st.P; k++)
                if ((option.mask[k >> 6] >> (k & 63)) & 1) left[k]++;
        }
        return colorNext(lv, st, used, 0, -1, seen, left);
    }

    bool colorNext(Level& lv, PolychromaticState& st, const vector<int>& used, size_t u, int maxColor, vector<uint64_t>& seen, vector<int>& left) {
        st.nodes++;
        if (checkTime()) return false;
        uint64_t full = st.q == 64 ? ~0ULL : ((1ULL << st.q) - 1);
        if (u == used.size()) {
            for (int k = 0; k < st.P; k++)
                if (seen[k] != full) return false;
            return true;
        }
        int i = used[u];
        const ClassOption& option = st.options[i][st.choice[i]];
        int top = std::min(st.q - 1, maxColor + 1);
        if constexpr (brokenVariant == 6) top = std::min(top, st.q - 2);
        for (int c = 0; c <= top; c++) {
            bool feasible = true;
            vector<int> touched;
            for (int k = 0; k < st.P; k++) {
                if (!((option.mask[k >> 6] >> (k & 63)) & 1)) continue;
                touched.push_back(k);
            }
            vector<uint64_t> savedSeen(touched.size());
            for (size_t t = 0; t < touched.size(); t++) {
                int k = touched[t];
                savedSeen[t] = seen[k];
                seen[k] |= 1ULL << c;
                left[k]--;
                if (__builtin_popcountll(seen[k]) + left[k] < st.q) feasible = false;
            }
            if (feasible) {
                st.color[i] = c;
                if (colorNext(lv, st, used, u + 1, std::max(maxColor, c), seen, left)) return true;
            }
            for (size_t t = 0; t < touched.size(); t++) {
                int k = touched[t];
                seen[k] = savedSeen[t];
                left[k]++;
            }
            if (stop_) return false;
        }
        return false;
    }

    bool solveNext(int j, bool capture) {
        vector<uint16_t> input = levels_[j].committed;
        return solveLevel(j + 1, input, capture);
    }

    bool forcedCommitsFeasible(int j, const uint16_t* U, int n, const int* idx, int ku, int slack, int F, uint64_t eligible) {
        Level& lv = levels_[j];
        vector<int> order(n);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            int fa = U[a] % F, fb = U[b] % F;
            if (fa != fb) return fa < fb;
            return a < b;
        });
        bool checkCompatibility = !lv.last && levels_[j + 1].last && !lv.compatible.empty();
        vector<vector<uint16_t>> forcedCandidates;
        int deficit = 0;
        int start = 0;
        while (start < n) {
            int fiber = U[order[start]] % F;
            int end = start;
            while (end < n && U[order[end]] % F == fiber) end++;
            int points = end - start;
            vector<uint64_t> adjacency(points, 0);
            for (int s = 0; s < points; s++) {
                const uint8_t* r = &lv.residueTable[(size_t)U[order[start + s]] * lv.K];
                for (int jj = 0; jj < ku; jj++)
                    if (((eligible >> idx[jj]) & 1) && lv.allowed[idx[jj]][r[idx[jj]]]) adjacency[s] |= 1ULL << jj;
            }
            vector<int> matchOfModulus(ku, -1);
            int fiberDeficit = 0;
            for (int s = 0; s < points; s++) {
                vector<char> visited(ku, 0);
                if (!augment(s, adjacency, matchOfModulus, visited)) fiberDeficit++;
            }
            deficit += fiberDeficit;
            if (deficit > slack) return false;
            if (fiberDeficit > 0 && checkCompatibility) {
                vector<uint16_t> candidates;
                for (int s = 0; s < points; s++) {
                    int x = U[order[start + s]];
                    bool ok = true;
                    for (uint16_t c : lv.committed)
                        if (!lv.compatible[(x - c + lv.N) % lv.N]) {
                            ok = false;
                            break;
                        }
                    if (ok) candidates.push_back((uint16_t)x);
                }
                if ((int)candidates.size() < fiberDeficit) return false;
                forcedCandidates.push_back(std::move(candidates));
            }
            start = end;
        }
        for (size_t a = 0; a < forcedCandidates.size(); a++)
            for (size_t b = a + 1; b < forcedCandidates.size(); b++) {
                bool any = false;
                for (uint16_t x : forcedCandidates[a]) {
                    for (uint16_t y : forcedCandidates[b])
                        if (lv.compatible[(x - y + lv.N) % lv.N]) {
                            any = true;
                            break;
                        }
                    if (any) break;
                }
                if (!any) return false;
            }
        return true;
    }

    static bool augment(int s, const vector<uint64_t>& adjacency, vector<int>& matchOfModulus, vector<char>& visited) {
        uint64_t options = adjacency[s];
        while (options) {
            int jj = __builtin_ctzll(options);
            options &= options - 1;
            if (visited[jj]) continue;
            visited[jj] = 1;
            if (matchOfModulus[jj] < 0 || augment(matchOfModulus[jj], adjacency, matchOfModulus, visited)) {
                matchOfModulus[jj] = s;
                return true;
            }
        }
        return false;
    }

    bool dfs(int j, int depth, const uint16_t* U, int n, uint64_t unassigned, bool capture) {
        if (stop_) return false;
        Level& lv = levels_[j];
        result_.levelNodes[j]++;
        if (checkTime()) return false;
        if (n == 0) {
            if (options_.countAll) {
                long long extensions = 1;
                for (int i = 0; i < lv.K; i++) {
                    if (!((unassigned >> i) & 1)) continue;
                    int free = 0;
                    for (int a = 0; a < lv.moduli[i]; a++) free += lv.allowed[i][a];
                    extensions *= free;
                }
                result_.coveringCount += extensions;
                return false;
            }
            return lv.last ? true : solveNext(j, capture);
        }
        int idx[maxModuli];
        int ku = 0;
        for (int i = 0; i < lv.K; i++)
            if ((unassigned >> i) & 1) idx[ku++] = i;
        for (int jj = 0; jj < ku; jj++) std::memset(lv.hist[idx[jj]], 0, sizeof(int) * lv.moduli[idx[jj]]);
        int bestOptions = 1 << 30;
        int targetPos = -1;
        int zeroOptionCount = 0;
        uint16_t* child = lv.buffer(depth + 1);
        for (int p = 0; p < n; p++) {
            const uint8_t* r = &lv.residueTable[(size_t)U[p] * lv.K];
            int options = 0;
            for (int jj = 0; jj < ku; jj++) {
                int i = idx[jj];
                int a = r[i];
                lv.hist[i][a]++;
                options += lv.allowed[i][a];
            }
            if (options == 0) {
                if (lv.last) return false;
                zeroOptionCount++;
                continue;
            }
            if (options < bestOptions) {
                bestOptions = options;
                targetPos = p;
            }
        }
        if (zeroOptionCount > 0) {
            size_t before = lv.committed.size();
            int m = 0;
            for (int p = 0; p < n; p++) {
                const uint8_t* r = &lv.residueTable[(size_t)U[p] * lv.K];
                int options = 0;
                for (int jj = 0; jj < ku; jj++) options += lv.allowed[idx[jj]][r[idx[jj]]];
                if (options == 0)
                    lv.committed.push_back(U[p]);
                else
                    child[m++] = U[p];
            }
            bool found = false;
            if (solveNext(j, false)) found = dfs(j, depth + 1, child, m, unassigned, capture);
            if (!found) lv.committed.resize(before);
            return found;
        }
        int best[maxModuli];
        int capacity = 0;
        for (int jj = 0; jj < ku; jj++) {
            int i = idx[jj];
            int mx = 0;
            for (int a = 0; a < lv.moduli[i]; a++)
                if (lv.allowed[i][a] && lv.hist[i][a] > mx) mx = lv.hist[i][a];
            best[i] = mx;
            capacity += mx;
        }
        int slack = lv.last ? 0 : lv.absorb - (int)lv.committed.size();
        if (slack < 0) return false;
        if constexpr (brokenVariant == 1) {
            if (capacity + slack <= n) return false;
        } else {
            if (capacity + slack < n) return false;
        }
        if (j > 0 && !forcedCommitsFeasible(j, U, n, idx, ku, slack, lv.Nin, unassigned)) return false;
        int t = U[targetPos];
        Candidate cands[maxModuli];
        int nc = 0;
        for (int jj = 0; jj < ku; jj++) {
            int i = idx[jj];
            int a = t % lv.moduli[i];
            if (!lv.allowed[i][a]) continue;
            int gain = lv.hist[i][a];
            if (capacity - best[i] + gain + slack < n) continue;
            cands[nc++] = {i, a, gain};
        }
        std::sort(cands, cands + nc, [](const Candidate& a, const Candidate& b) {
            if (a.gain != b.gain) return a.gain > b.gain;
            return a.index < b.index;
        });
        if constexpr (brokenVariant == 2) {
            if (nc > 1) nc--;
        }
        int excluded[maxModuli];
        int ne = 0;
        bool found = false;
        for (int c = 0; c < nc; c++) {
            int i = cands[c].index;
            int a = cands[c].residue;
            int m = 0;
            for (int p = 0; p < n; p++)
                if (lv.residueTable[(size_t)U[p] * lv.K + i] != a) child[m++] = U[p];
            lv.residue[i] = a;
            if (dfs(j, depth + 1, child, m, unassigned & ~(1ULL << i), capture)) {
                found = true;
                break;
            }
            lv.residue[i] = -1;
            if (stop_) break;
            lv.allowed[i][a] = 0;
            excluded[ne++] = c;
        }
        if (!found && !stop_ && !lv.last) {
            lv.committed.push_back((uint16_t)t);
            if (solveNext(j, false)) {
                int m = 0;
                for (int p = 0; p < n; p++)
                    if (U[p] != t) child[m++] = U[p];
                found = dfs(j, depth + 1, child, m, unassigned, capture);
            }
            if (!found) lv.committed.pop_back();
        }
        if (!found)
            for (int e = 0; e < ne; e++) lv.allowed[cands[excluded[e]].index][cands[excluded[e]].residue] = 1;
        return found;
    }

    void assembleResidues() {
        result_.residues.assign(moduli_.size(), 0);
        for (size_t t = 0; t < moduli_.size(); t++) {
            for (const Level& lv : levels_) {
                auto it = std::find(lv.moduli.begin(), lv.moduli.end(), moduli_[t]);
                if (it == lv.moduli.end()) continue;
                int r = lv.residue[it - lv.moduli.begin()];
                result_.residues[t] = r < 0 ? 0 : r;
            }
        }
    }
};

static bool verifyCovering(const vector<int>& moduli, const vector<int>& residues) {
    long long L = lcmOf(moduli);
    vector<char> hit(L, 0);
    for (size_t j = 0; j < moduli.size(); j++)
        for (long long x = ((residues[j] % moduli[j]) + moduli[j]) % moduli[j]; x < L; x += moduli[j]) hit[x] = 1;
    for (long long x = 0; x < L; x++)
        if (!hit[x]) return false;
    return true;
}

static std::string joinModuli(const vector<int>& moduli) {
    std::string s;
    for (size_t j = 0; j < moduli.size(); j++) {
        if (j) s += ",";
        s += std::to_string(moduli[j]);
    }
    return s;
}

static std::string joinCounts(const vector<long long>& counts) {
    std::string s;
    for (size_t j = 0; j < counts.size(); j++) {
        if (j) s += "/";
        s += std::to_string(counts[j]);
    }
    return s;
}

static int solveAndPrint(const vector<int>& moduli, const Options& options, const char* tag) {
    CoverSearch search(moduli, options);
    SearchResult r = search.run();
    const vector<int>& sorted = search.sortedModuli();
    const char* verdict = r.aborted ? "TIMEOUT" : (r.covers ? "COVERS" : "NOT_COVERING");
    long long totalNodes = 0;
    for (long long v : r.levelNodes) totalNodes += v;
    printf("%s moduli=%s lcm=%d levels=%s absorb=%s verdict=%s nodes=%lld level_nodes=%s level_solves=%s prefix_leaves=%lld seconds=%.3f", tag, joinModuli(sorted).c_str(), search.modulusLcm(), search.levelShape().c_str(), search.absorbBounds().c_str(), verdict, totalNodes, joinCounts(r.levelNodes).c_str(), joinCounts(r.levelSolves).c_str(), r.prefixLeaves, r.seconds);
    if (r.covers) {
        if (!verifyCovering(sorted, r.residues)) {
            printf(" verify=FAILED\n");
            fflush(stdout);
            exit(3);
        }
        printf(" residues=");
        for (size_t j = 0; j < sorted.size(); j++) printf("%s%d:%d", j ? "," : "", sorted[j], r.residues[j]);
    }
    printf("\n");
    fflush(stdout);
    if (r.aborted) return 2;
    return r.covers ? 1 : 0;
}

static int irreducibility(const vector<int>& moduliIn, const Options& options) {
    vector<int> moduli = moduliIn;
    std::sort(moduli.begin(), moduli.end());
    int full = solveAndPrint(moduli, options, "full");
    if (full == 2) {
        printf("irreducibility moduli=%s result=UNKNOWN\n", joinModuli(moduli).c_str());
        return 2;
    }
    if (full == 0) {
        printf("irreducibility moduli=%s result=NOT_COVERING\n", joinModuli(moduli).c_str());
        return 0;
    }
    bool unknown = false;
    for (size_t j = moduli.size(); j-- > 0;) {
        vector<int> sub;
        for (size_t i = 0; i < moduli.size(); i++)
            if (i != j) sub.push_back(moduli[i]);
        std::string tag = "remove_" + std::to_string(moduli[j]);
        int r = solveAndPrint(sub, options, tag.c_str());
        if (r == 1) {
            printf("irreducibility moduli=%s result=REDUCIBLE covering_subset_without=%d\n", joinModuli(moduli).c_str(), moduli[j]);
            return 1;
        }
        if (r == 2) unknown = true;
    }
    printf("irreducibility moduli=%s result=%s\n", joinModuli(moduli).c_str(), unknown ? "UNKNOWN" : "IRREDUCIBLE");
    return unknown ? 2 : 3;
}

static void usage() {
    fprintf(stderr, "usage: cover [--prefix P] [--time SECONDS] [--cache-max ENTRIES] [--split P | --split-all | --no-split] [--cell-last] solve|irr|count m1 m2 ...\n");
    exit(1);
}

int main(int argc, char** argv) {
    Options options;
    int a = 1;
    while (a < argc && strncmp(argv[a], "--", 2) == 0) {
        if (!strcmp(argv[a], "--prefix") && a + 1 < argc) {
            options.prefixLength = atoi(argv[a + 1]);
            a += 2;
        } else if (!strcmp(argv[a], "--time") && a + 1 < argc) {
            options.timeLimit = atof(argv[a + 1]);
            a += 2;
        } else if (!strcmp(argv[a], "--split") && a + 1 < argc) {
            options.splitPrimes.push_back(atoi(argv[a + 1]));
            a += 2;
        } else if (!strcmp(argv[a], "--cache-max") && a + 1 < argc) {
            options.cacheMax = strtoull(argv[a + 1], nullptr, 10);
            a += 2;
        } else if (!strcmp(argv[a], "--cell-last")) {
            options.polychromaticLast = false;
            a += 1;
        } else if (!strcmp(argv[a], "--split-all")) {
            options.splitAll = true;
            a += 1;
        } else if (!strcmp(argv[a], "--no-split")) {
            options.splitLevels = false;
            a += 1;
        } else {
            usage();
        }
    }
    if (a >= argc) usage();
    std::string mode = argv[a++];
    vector<int> moduli;
    for (; a < argc; a++) {
        int m = atoi(argv[a]);
        if (m < 2 || m >= maxModulus) {
            fprintf(stderr, "modulus out of range: %s\n", argv[a]);
            return 1;
        }
        moduli.push_back(m);
    }
    vector<int> sorted = moduli;
    std::sort(sorted.begin(), sorted.end());
    if (sorted.empty() || (int)sorted.size() > maxModuli || std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end()) {
        fprintf(stderr, "moduli must be distinct, between 1 and %d of them\n", maxModuli);
        return 1;
    }
    if (lcmOf(sorted) > 65535) {
        fprintf(stderr, "lcm too large\n");
        return 1;
    }
    if (mode == "solve") return solveAndPrint(sorted, options, "solve") == 2 ? 2 : 0;
    if (mode == "count") {
        options.countAll = true;
        options.splitLevels = false;
        options.prefixLength = 0;
        CoverSearch search(sorted, options);
        SearchResult r = search.run();
        printf("count moduli=%s coverings=%lld %s\n", joinModuli(sorted).c_str(), r.coveringCount, r.aborted ? "TIMEOUT" : "complete");
        return r.aborted ? 2 : 0;
    }
    if (mode == "irr") return irreducibility(sorted, options) == 2 ? 2 : 0;
    usage();
    return 1;
}
