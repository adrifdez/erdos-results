#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct RowEntry {
    int n = 0;
    int value = 0;
    vector<int> witness;
    string line;
};

static vector<int> primeFactorsOf(int a) {
    vector<int> result;
    for (int d = 2; d * d <= a; ++d) {
        if (a % d == 0) {
            result.push_back(d);
            while (a % d == 0) a /= d;
        }
    }
    if (a > 1) result.push_back(a);
    return result;
}

static bool isPrime(int p) {
    if (p < 2) return false;
    for (int d = 2; d * d <= p; ++d)
        if (p % d == 0) return false;
    return true;
}

class DollSearch {
public:
    DollSearch(int n, int r, const vector<int>& dollValues, bool useDominance)
        : n_(n), r_(r), useDominance_(useDominance), doll_(dollValues) {
        build();
    }

    bool run(int target) {
        target_ = target;
        doll_.resize(n_ + 1);
        doll_[n_] = target;
        found_ = false;
        nodes_ = 0;
        dfs(n_, 0);
        return found_;
    }

    const vector<int>& witness() const { return witness_; }
    long long nodes() const { return nodes_; }

private:
    int n_, r_;
    bool useDominance_;
    vector<int> doll_;
    int smallCount_ = 0, largeCount_ = 0, smallSubsets_ = 0, histWidth_ = 0;
    vector<int> smallMaskOf_, largeIndexOf_, classOf_, partnerOf_, pairOf_;
    vector<char> isFree_;
    vector<int> base_, columnWeight_, hist_, classCount_, classExcluded_;
    vector<vector<int>> strictSupers_, strictSubs_;
    static constexpr char kUndecided = 0, kIn = 1, kOut = 2;
    vector<char> state_, tie_;
    vector<vector<int>> classMembers_;
    vector<int> commitStack_, exclusionStack_;
    int outBelow_ = 0;
    vector<int> witness_;
    int target_ = 0;
    bool found_ = false;
    long long nodes_ = 0;

    void build() {
        vector<int> smallPrimes, largePrimes;
        for (int p = 2; p <= n_; ++p) {
            if (!isPrime(p)) continue;
            if (p * p <= n_) smallPrimes.push_back(p);
            else largePrimes.push_back(p);
        }
        smallCount_ = static_cast<int>(smallPrimes.size());
        largeCount_ = static_cast<int>(largePrimes.size());
        smallSubsets_ = 1 << smallCount_;
        histWidth_ = r_ + 2;
        smallMaskOf_.assign(n_ + 1, 0);
        largeIndexOf_.assign(n_ + 1, -1);
        classOf_.assign(n_ + 1, -1);
        partnerOf_.assign(n_ + 1, 0);
        pairOf_.assign(n_ + 1, -1);
        isFree_.assign(n_ + 1, 0);
        vector<pair<int, int>> classKeys;
        for (int e = 1; e <= n_; ++e) {
            int mask = 0, large = -1;
            for (int p : primeFactorsOf(e)) {
                auto it = find(smallPrimes.begin(), smallPrimes.end(), p);
                if (it != smallPrimes.end()) mask |= 1 << (it - smallPrimes.begin());
                else large = static_cast<int>(find(largePrimes.begin(), largePrimes.end(), p) - largePrimes.begin());
            }
            smallMaskOf_[e] = mask;
            largeIndexOf_[e] = large;
            int support = __builtin_popcount(mask) + (large >= 0 ? 1 : 0);
            isFree_[e] = support > r_;
            pair<int, int> key{mask, large};
            auto it = find(classKeys.begin(), classKeys.end(), key);
            if (it == classKeys.end()) {
                classKeys.push_back(key);
                classOf_[e] = static_cast<int>(classKeys.size()) - 1;
            } else {
                classOf_[e] = static_cast<int>(it - classKeys.begin());
            }
            if (large >= 0 && large + 1 < largeCount_) {
                int q = largePrimes[large], qNext = largePrimes[large + 1];
                if (n_ / q == n_ / qNext) {
                    partnerOf_[e] = (e / q) * qNext;
                    pairOf_[e] = large;
                }
            }
        }
        base_.assign(smallSubsets_, 0);
        columnWeight_.assign(static_cast<size_t>(largeCount_) * smallSubsets_, 0);
        hist_.assign(static_cast<size_t>(smallSubsets_) * histWidth_, 0);
        for (int P = 0; P < smallSubsets_; ++P) hist_[static_cast<size_t>(P) * histWidth_] = largeCount_;
        classCount_.assign(classKeys.size(), 0);
        classExcluded_.assign(classKeys.size(), 0);
        strictSupers_.assign(classKeys.size(), {});
        strictSubs_.assign(classKeys.size(), {});
        for (size_t a = 0; a < classKeys.size(); ++a) {
            for (size_t b = 0; b < classKeys.size(); ++b) {
                if (a == b) continue;
                bool smallInside = (classKeys[a].first & ~classKeys[b].first) == 0;
                bool largeInside = classKeys[a].second < 0 || classKeys[a].second == classKeys[b].second;
                if (smallInside && largeInside) {
                    strictSupers_[a].push_back(static_cast<int>(b));
                    strictSubs_[b].push_back(static_cast<int>(a));
                }
            }
        }
        state_.assign(n_ + 1, kUndecided);
        classMembers_.assign(classKeys.size(), {});
        for (int e = 1; e <= n_; ++e) {
            if (isFree_[e]) state_[e] = kIn;
            else classMembers_[classOf_[e]].push_back(e);
        }
        tie_.assign(max(largeCount_, 1), 1);
    }

    int topSum(int P, int k, int excludedWeight) const {
        if (k <= 0) return 0;
        const int* h = &hist_[static_cast<size_t>(P) * histWidth_];
        int sum = 0;
        for (int v = histWidth_ - 1; v >= 1 && k > 0; --v) {
            int count = h[v] - (v == excludedWeight ? 1 : 0);
            if (count <= 0) continue;
            int take = min(count, k);
            sum += take * v;
            k -= take;
        }
        return sum;
    }

    bool canAdd(int e) const {
        int S = smallMaskOf_[e], q = largeIndexOf_[e];
        int full = smallSubsets_ - 1;
        for (int P = S;; P = (P + 1) | S) {
            int size = __builtin_popcount(P) + (q >= 0 ? 1 : 0);
            if (size <= r_) {
                int covered = base_[P];
                int ownWeight = 0;
                if (q >= 0) {
                    ownWeight = columnWeight_[static_cast<size_t>(q) * smallSubsets_ + P];
                    covered += ownWeight;
                }
                covered += topSum(P, r_ - size, ownWeight);
                if (covered >= r_) return false;
            }
            if (P == full) break;
        }
        return true;
    }

    void update(int e, int delta) {
        int S = smallMaskOf_[e], q = largeIndexOf_[e];
        int full = smallSubsets_ - 1;
        for (int P = S;; P = (P + 1) | S) {
            if (q < 0) {
                base_[P] += delta;
            } else {
                int& weight = columnWeight_[static_cast<size_t>(q) * smallSubsets_ + P];
                if (__builtin_popcount(P) <= r_ - 1) {
                    int* h = &hist_[static_cast<size_t>(P) * histWidth_];
                    h[weight]--;
                    h[weight + delta]++;
                }
                weight += delta;
            }
            if (P == full) break;
        }
    }

    bool noneExcludedAbove(int cls) const {
        for (int super : strictSupers_[cls])
            if (classExcluded_[super] > 0) return false;
        return true;
    }

    void recordWitness() {
        witness_.clear();
        for (int e = 1; e <= n_; ++e)
            if (state_[e] == kIn) witness_.push_back(e);
    }

    bool tryCommit(int f) {
        if (!canAdd(f)) return false;
        update(f, +1);
        state_[f] = kIn;
        classCount_[classOf_[f]]++;
        commitStack_.push_back(f);
        return true;
    }

    bool commitClosure(int e) {
        int cls = classOf_[e];
        if (!tryCommit(e)) return false;
        for (int f : classMembers_[cls]) {
            if (f >= e || state_[f] == kIn) continue;
            if (state_[f] == kOut || !tryCommit(f)) return false;
        }
        if (!useDominance_) return true;
        for (int super : strictSupers_[cls])
            for (int f : classMembers_[super]) {
                if (state_[f] == kIn) continue;
                if (state_[f] == kOut || !tryCommit(f)) return false;
            }
        return true;
    }

    void undoCommits(size_t mark) {
        while (commitStack_.size() > mark) {
            int f = commitStack_.back();
            commitStack_.pop_back();
            classCount_[classOf_[f]]--;
            state_[f] = kUndecided;
            update(f, -1);
        }
    }

    int excludeClosure(int e) {
        state_[e] = kOut;
        classExcluded_[classOf_[e]]++;
        exclusionStack_.push_back(e);
        int eager = 0;
        if (!useDominance_) return eager;
        for (int sub : strictSubs_[classOf_[e]])
            for (int f : classMembers_[sub])
                if (state_[f] == kUndecided) {
                    state_[f] = kOut;
                    classExcluded_[sub]++;
                    exclusionStack_.push_back(f);
                    ++eager;
                }
        outBelow_ += eager;
        return eager;
    }

    void undoExclusions(size_t mark, int eager) {
        outBelow_ -= eager;
        while (exclusionStack_.size() > mark) {
            int f = exclusionStack_.back();
            exclusionStack_.pop_back();
            classExcluded_[classOf_[f]]--;
            state_[f] = kUndecided;
        }
    }

    void dfs(int e, int chosenAbove) {
        if (found_) return;
        if (chosenAbove + doll_[e] < target_) return;
        if (chosenAbove + e - outBelow_ < target_) return;
        if (e == 0) {
            found_ = true;
            recordWitness();
            return;
        }
        ++nodes_;
        int partner = partnerOf_[e];
        bool lexActive = partner > 0 && tie_[pairOf_[e]];
        int partnerBit = lexActive ? (state_[partner] == kIn) : 0;
        if (state_[e] == kIn) {
            bool breaksTie = lexActive && partnerBit == 0;
            if (breaksTie) tie_[pairOf_[e]] = 0;
            dfs(e - 1, chosenAbove + 1);
            if (breaksTie) tie_[pairOf_[e]] = 1;
            return;
        }
        if (state_[e] == kOut) {
            if (lexActive && partnerBit == 1) return;
            --outBelow_;
            dfs(e - 1, chosenAbove);
            ++outBelow_;
            return;
        }
        int cls = classOf_[e];
        if (!useDominance_ || noneExcludedAbove(cls)) {
            size_t mark = commitStack_.size();
            if (commitClosure(e)) {
                bool breaksTie = lexActive && partnerBit == 0;
                if (breaksTie) tie_[pairOf_[e]] = 0;
                dfs(e - 1, chosenAbove + 1);
                if (breaksTie) tie_[pairOf_[e]] = 1;
            }
            undoCommits(mark);
            if (found_) return;
        }
        if (lexActive && partnerBit == 1) return;
        size_t mark = exclusionStack_.size();
        int eager = excludeClosure(e);
        dfs(e - 1, chosenAbove);
        undoExclusions(mark, eager);
    }
};

static bool witnessIsGood(int n, int r, const vector<int>& witness) {
    for (size_t i = 0; i < witness.size(); ++i) {
        if (witness[i] < 1 || witness[i] > n) return false;
        if (i > 0 && witness[i] <= witness[i - 1]) return false;
    }
    vector<int> primes;
    for (int p = 2; p <= n; ++p) {
        if (!isPrime(p)) continue;
        bool usedByCoverable = false;
        for (int a : witness) {
            int divisors = 0;
            for (int d = 2; d <= a; ++d)
                if (isPrime(d) && a % d == 0) ++divisors;
            if (divisors <= r && a % p == 0) usedByCoverable = true;
        }
        if (usedByCoverable) primes.push_back(p);
    }
    int count = static_cast<int>(primes.size());
    if (count > 62) return false;
    vector<uint64_t> masks;
    for (int a : witness) {
        uint64_t m = 0;
        int divisors = 0;
        for (int d = 2; d <= a; ++d) {
            if (!isPrime(d) || a % d != 0) continue;
            ++divisors;
            auto it = find(primes.begin(), primes.end(), d);
            m |= it == primes.end() ? (uint64_t(1) << 63) : (uint64_t(1) << (it - primes.begin()));
        }
        if (divisors <= r) masks.push_back(m);
    }
    int size = min(r, count);
    if (size == 0) return static_cast<int>(masks.size()) <= r;
    uint64_t limit = uint64_t(1) << count;
    for (uint64_t P = (uint64_t(1) << size) - 1; P < limit;) {
        int covered = 0;
        for (uint64_t m : masks)
            if ((m & ~P) == 0) ++covered;
        if (covered > r) return false;
        uint64_t low = P & (~P + 1);
        uint64_t ripple = P + low;
        P = (((ripple ^ P) >> 2) / low) | ripple;
    }
    return true;
}

static vector<RowEntry> loadRow(const string& path, int r) {
    vector<RowEntry> rows;
    ifstream in(path);
    string line;
    while (getline(in, line)) {
        istringstream ss(line);
        int n, rr, value;
        if (!(ss >> n >> rr >> value)) break;
        if (rr != r || n != static_cast<int>(rows.size()) + 1) break;
        RowEntry entry;
        entry.n = n;
        entry.value = value;
        string token;
        while (ss >> token) {
            if (token == "|") break;
            entry.witness.push_back(stoi(token));
        }
        if (static_cast<int>(entry.witness.size()) != value) break;
        entry.line = line;
        rows.push_back(entry);
    }
    return rows;
}

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: %s r maxN rowfile [plain]\n", argv[0]);
        return 2;
    }
    bool useDominance = !(argc >= 5 && string(argv[4]) == "plain");
    int r = atoi(argv[1]);
    int maxN = atoi(argv[2]);
    string path = argv[3];
    vector<RowEntry> rows = loadRow(path, r);
    {
        ofstream rewrite(path, ios::trunc);
        for (const auto& entry : rows) rewrite << entry.line << '\n';
    }
    FILE* out = fopen(path.c_str(), "a");
    if (!out) return 1;
    for (int n = static_cast<int>(rows.size()) + 1; n <= maxN; ++n) {
        vector<int> dollValues(n, 0);
        for (int j = 1; j < n; ++j) dollValues[j] = rows[j - 1].value;
        int previous = n > 1 ? rows[n - 2].value : 0;
        auto start = chrono::steady_clock::now();
        RowEntry entry;
        entry.n = n;
        vector<int> extended = n > 1 ? rows[n - 2].witness : vector<int>{};
        extended.push_back(n);
        bool grew = witnessIsGood(n, r, extended);
        long long nodes = 0;
        if (grew) {
            entry.witness = extended;
        } else {
            DollSearch search(n, r, dollValues, useDominance);
            grew = search.run(previous + 1);
            nodes = search.nodes();
            if (grew) entry.witness = search.witness();
        }
        double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
        if (grew) {
            entry.value = previous + 1;
        } else {
            entry.value = previous;
            entry.witness = n > 1 ? rows[n - 2].witness : vector<int>{};
        }
        if (static_cast<int>(entry.witness.size()) != entry.value || !witnessIsGood(n, r, entry.witness)) {
            fprintf(stderr, "witness check failed at n=%d r=%d\n", n, r);
            return 3;
        }
        rows.push_back(entry);
        fprintf(out, "%d %d %d", n, r, entry.value);
        for (int a : entry.witness) fprintf(out, " %d", a);
        double checkSeconds = chrono::duration<double>(chrono::steady_clock::now() - start).count() - seconds;
        fprintf(out, " | %.3f s %lld nodes %.3f s check\n", seconds, nodes, checkSeconds);
        fflush(out);
    }
    fclose(out);
    return 0;
}
