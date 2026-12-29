#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <numeric>
#include <string>
#include <thread>
#include <vector>

using namespace std;
using ll = long long;
using Mask = uint32_t;

constexpr int MAX_POINTS = 16;
constexpr int KEY_WORDS = 9;
constexpr int MAX_ROWS = 32;
constexpr int MIN_WEIGHTED_SIZE = 4;
constexpr int MAX_WEIGHTED_SIZE = 8;

using Key = array<uint64_t, KEY_WORDS>;

struct KeyHash {
    size_t operator()(const Key &key) const {
        uint64_t h = 1469598103934665603ull;
        for (uint64_t word : key) {
            h ^= word + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
            h *= 1099511628211ull;
        }
        return h;
    }
};

struct Pattern {
    int size = 0;
    Mask left[MAX_POINTS][MAX_POINTS] = {};
};

inline bool positive(const Pattern &p, int a, int b, int c) { return (p.left[a][b] >> c) & 1u; }
inline int sign(const Pattern &p, int a, int b, int c) { return positive(p, a, b, c) ? 1 : -1; }

void orient(Pattern &p, int a, int b, int c, bool isPositive) {
    if (!isPositive) swap(b, c);
    p.left[a][b] |= 1u << c;
    p.left[b][c] |= 1u << a;
    p.left[c][a] |= 1u << b;
    p.left[b][a] &= ~(1u << c);
    p.left[c][b] &= ~(1u << a);
    p.left[a][c] &= ~(1u << b);
}

ll binomial(int n, int k) {
    if (k < 0 || k > n) return 0;
    ll r = 1;
    for (int i = 1; i <= k; i++) r = r * (n - k + i) / i;
    return r;
}

inline void setKeyBit(Key &key, int index) { key[index >> 6] |= 1ull << (63 - (index & 63)); }
inline bool keyBit(const Key &key, int index) { return (key[index >> 6] >> (63 - (index & 63))) & 1ull; }

Pattern decode(const Key &key, int size) {
    Pattern p;
    p.size = size;
    int index = 0;
    for (int a = 0; a < size; a++)
        for (int b = a + 1; b < size; b++)
            for (int c = b + 1; c < size; c++) orient(p, a, b, c, keyBit(key, index++));
    return p;
}

Key encodeRelabelled(const Pattern &p, const int *label, bool mirrored) {
    Key key{};
    int index = 0;
    int n = p.size;
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            for (int c = b + 1; c < n; c++, index++)
                if (positive(p, label[a], label[b], label[c]) != mirrored) setKeyBit(key, index);
    return key;
}

Key canonicalKey(const Pattern &p) {
    int n = p.size;
    Mask everyone = (1u << n) - 1;
    Key best;
    best.fill(~0ull);
    bool found = false;
    for (int hub = 0; hub < n; hub++) {
        Mask others = everyone & ~(1u << hub);
        bool hasAllLeft = false, hasAllRight = false;
        for (int a = 0; a < n; a++) {
            if (a == hub) continue;
            Mask rest = others & ~(1u << a);
            Mask l = p.left[hub][a] & rest;
            if (l == rest) hasAllLeft = true;
            if (l == 0) hasAllRight = true;
        }
        if (!hasAllLeft) continue;
        if (!hasAllRight) abort();
        for (int mirrored = 0; mirrored < 2; mirrored++) {
            int label[MAX_POINTS];
            int used = 0;
            label[0] = hub;
            for (int a = 0; a < n; a++) {
                if (a == hub) continue;
                int after = __builtin_popcount(p.left[hub][a] & others);
                int position = mirrored ? 1 + after : n - 1 - after;
                if (position < 1 || position > n - 1 || ((used >> position) & 1)) abort();
                used |= 1 << position;
                label[position] = a;
            }
            Key key = encodeRelabelled(p, label, mirrored);
            if (key < best) best = key;
            found = true;
        }
    }
    if (!found) abort();
    return best;
}

inline bool convexQuad(int abc, int abd, int acd, int bcd) { return bcd - acd + abd - abc == 0; }
inline bool acyclicQuad(int abc, int abd, int acd, int bcd) {
    int r = bcd - acd + abd - abc;
    return r != 4 && r != -4;
}

bool convexFour(const Pattern &p, int a, int b, int c, int d) {
    return convexQuad(sign(p, a, b, c), sign(p, a, b, d), sign(p, a, c, d), sign(p, b, c, d));
}

inline bool plueckerHolds(const Pattern &p, int pivot, int w, int x, int y, int z) {
    int t1 = sign(p, pivot, w, x) * sign(p, pivot, y, z);
    int t2 = -sign(p, pivot, w, y) * sign(p, pivot, x, z);
    int t3 = sign(p, pivot, w, z) * sign(p, pivot, x, y);
    return !(t1 == t2 && t2 == t3);
}

bool fiveSetValid(const Pattern &p, int a, int b, int c, int d, int e) {
    return plueckerHolds(p, a, b, c, d, e) && plueckerHolds(p, b, a, c, d, e) && plueckerHolds(p, c, a, b, d, e) &&
           plueckerHolds(p, d, a, b, c, e) && plueckerHolds(p, e, a, b, c, d);
}

bool extensionValid(const Pattern &p, int t) {
    for (int a = 0; a < t; a++)
        for (int b = a + 1; b < t; b++)
            for (int c = b + 1; c < t; c++)
                for (int d = c + 1; d < t; d++)
                    if (!plueckerHolds(p, t, a, b, c, d)) return false;
    for (int a = 0; a < t; a++)
        for (int b = a + 1; b < t; b++)
            for (int c = b + 1; c < t; c++)
                for (int d = c + 1; d < t; d++)
                    if (!plueckerHolds(p, a, t, b, c, d) || !plueckerHolds(p, b, t, a, c, d) ||
                        !plueckerHolds(p, c, t, a, b, d) || !plueckerHolds(p, d, t, a, b, c))
                        return false;
    for (int a = 0; a < t; a++)
        for (int b = a + 1; b < t; b++)
            for (int c = b + 1; c < t; c++)
                if (!acyclicQuad(sign(p, a, b, c), sign(p, a, b, t), sign(p, a, c, t), sign(p, b, c, t))) return false;
    return true;
}

struct ConvexTables {
    Mask triple[MAX_POINTS][MAX_POINTS][MAX_POINTS];
};

void buildTripleMasks(const Pattern &p, ConvexTables &tables, int limit) {
    for (int a = 0; a < limit; a++)
        for (int b = a + 1; b < limit; b++)
            for (int c = b + 1; c < limit; c++) {
                Mask m = 0;
                for (int d = c + 1; d < limit; d++)
                    if (convexFour(p, a, b, c, d)) m |= 1u << d;
                tables.triple[a][b][c] = m;
            }
}

void countConvexGrow(const ConvexTables &tables, int *members, int depth, Mask candidates, ll *counts, int maxSize) {
    if (depth >= 4) counts[depth]++;
    if (depth >= maxSize) return;
    for (Mask rest = candidates; rest; rest &= rest - 1) {
        int next = __builtin_ctz(rest);
        Mask grown = candidates & ~((2u << next) - 1);
        for (int i = 0; i < depth; i++)
            for (int j = i + 1; j < depth; j++) grown &= tables.triple[members[i]][members[j]][next];
        members[depth] = next;
        countConvexGrow(tables, members, depth + 1, grown, counts, maxSize);
    }
}

void countAllConvex(const Pattern &p, ll *counts, int maxSize) {
    ConvexTables tables;
    buildTripleMasks(p, tables, p.size);
    int members[MAX_POINTS];
    Mask everyone = (1u << p.size) - 1;
    countConvexGrow(tables, members, 0, everyone, counts, maxSize);
}

ll totalConvexSubsets(const Pattern &p) {
    ll counts[MAX_POINTS + 1] = {};
    countAllConvex(p, counts, p.size);
    int n = p.size;
    ll total = 1 + n + binomial(n, 2) + binomial(n, 3);
    for (int k = 4; k <= n; k++) total += counts[k];
    return total;
}

struct Weights {
    ll w[MAX_WEIGHTED_SIZE + 1] = {};
    ll budget = 0;
};

Weights weightsFor(int size, int target, ll excess) {
    Weights result;
    ll common = 1;
    for (int k = MIN_WEIGHTED_SIZE; k <= MAX_WEIGHTED_SIZE && k <= size; k++) common = lcm(common, binomial(size, k));
    for (int k = MIN_WEIGHTED_SIZE; k <= MAX_WEIGHTED_SIZE; k++)
        result.w[k] = k <= size ? common / binomial(size, k) * binomial(target + 1, k) : 0;
    result.budget = common * excess;
    return result;
}

ll weigh(const Weights &weights, const ll *counts) {
    ll s = 0;
    for (int k = MIN_WEIGHTED_SIZE; k <= MAX_WEIGHTED_SIZE; k++) s += weights.w[k] * counts[k];
    return s;
}

struct RowChoices {
    int count = 0;
    Mask row[MAX_ROWS];
    int quads[MAX_ROWS];
};

struct Stats {
    ll nodes = 0, leaves = 0, invalid = 0, kept = 0, overBudget = 0;
};

struct Extender {
    const Pattern &parent;
    int n;
    const Weights &weights;
    ll spare;
    RowChoices choices[MAX_POINTS];
    Mask compatible[MAX_POINTS][MAX_ROWS][MAX_POINTS];
    ConvexTables oldTables;
    int chosen[MAX_POINTS];
    unsigned char pent[MAX_POINTS][MAX_ROWS][MAX_POINTS][MAX_ROWS];
    vector<Key> &out;
    Stats &stats;

    Extender(const Pattern &p, const Weights &w, ll spareBudget, vector<Key> &sink, Stats &st)
        : parent(p), n(p.size), weights(w), spare(spareBudget), out(sink), stats(st) {}

    bool prepare() {
        Mask everyone = (1u << n) - 1;
        int minimumTotal = 0;
        int minimum[MAX_POINTS];
        for (int i = 0; i < n; i++) {
            Mask others = everyone & ~(1u << i);
            vector<Mask> rows;
            for (int j = 0; j < n; j++) {
                if (j == i) continue;
                Mask rest = others & ~(1u << j);
                Mask l = parent.left[i][j] & rest;
                Mask r = rest & ~l;
                rows.push_back(l);
                rows.push_back(l | (1u << j));
                rows.push_back(r);
                rows.push_back(r | (1u << j));
            }
            sort(rows.begin(), rows.end());
            rows.erase(unique(rows.begin(), rows.end()), rows.end());
            if ((int)rows.size() != 2 * (n - 1)) {
                fprintf(stderr, "unexpected sector count %zu at size %d\n", rows.size(), n);
                exit(3);
            }
            vector<pair<int, Mask>> scored;
            for (Mask x : rows) {
                int inside = 0;
                for (Mask a = x; a; a &= a - 1) inside += __builtin_popcount(parent.left[i][__builtin_ctz(a)] & others & ~x);
                int size = __builtin_popcount(x);
                scored.push_back({size * (size - 1) / 2 - inside, x});
            }
            sort(scored.begin(), scored.end());
            choices[i].count = (int)scored.size();
            for (int q = 0; q < choices[i].count; q++) {
                choices[i].quads[q] = scored[q].first;
                choices[i].row[q] = scored[q].second;
            }
            minimum[i] = scored[0].first;
            minimumTotal += minimum[i];
        }
        if ((ll)minimumTotal * weights.w[4] > spare) return false;
        Mask domain[MAX_POINTS];
        for (int i = 0; i < n; i++) {
            domain[i] = 0;
            for (int q = 0; q < choices[i].count; q++)
                if ((ll)(minimumTotal - minimum[i] + choices[i].quads[q]) * weights.w[4] <= spare) domain[i] |= 1u << q;
        }
        for (int i = 0; i < n; i++)
            for (Mask pa = domain[i]; pa; pa &= pa - 1) {
                int p = __builtin_ctz(pa);
                Mask x = choices[i].row[p];
                for (int j = 0; j < n; j++) {
                    if (j == i) continue;
                    Mask rest = everyone & ~(1u << i) & ~(1u << j);
                    bool ijtPositive = !((x >> j) & 1u);
                    Mask lij = parent.left[i][j] & rest;
                    Mask ok = 0;
                    for (Mask qa = domain[j]; qa; qa &= qa - 1) {
                        int q = __builtin_ctz(qa);
                        Mask y = choices[j].row[q];
                        bool jitPositive = !((y >> i) & 1u);
                        if (ijtPositive == jitPositive) continue;
                        Mask bad = ijtPositive ? (x & ~y & ~lij & rest) : (y & ~x & lij & rest);
                        if (bad) continue;
                        ok |= 1u << q;
                    }
                    compatible[i][p][j] = ok;
                }
            }
        buildTripleMasks(parent, oldTables, n);
        buildPentagons(domain);
        rootDomain.assign(domain, domain + n);
        return true;
    }

    vector<Mask> rootDomain;

    void buildPentagons(const Mask *domain) {
        Mask hasPoint[MAX_POINTS][MAX_POINTS] = {};
        for (int i = 0; i < n; i++)
            for (Mask pa = domain[i]; pa; pa &= pa - 1) {
                int p = __builtin_ctz(pa);
                memset(pent[i][p], 0, sizeof(pent[i][p]));
                for (Mask r = choices[i].row[p]; r; r &= r - 1) hasPoint[i][__builtin_ctz(r)] |= 1u << p;
            }
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++) {
                if (i == j) continue;
                Mask leftOfEdge = parent.left[i][j];
                for (Mask hs = leftOfEdge; hs; hs &= hs - 1) {
                    int h = __builtin_ctz(hs);
                    Mask rowsAtI = hasPoint[i][h] & hasPoint[i][j];
                    if (!rowsAtI) continue;
                    for (Mask ks = leftOfEdge & ~(1u << h); ks; ks &= ks - 1) {
                        int k = __builtin_ctz(ks);
                        if (!positive(parent, j, k, h) || !positive(parent, k, h, i)) continue;
                        if (!convexFour(parent, h, i, j, k)) abort();
                        Mask rowsAtJ = domain[j] & ~hasPoint[j][k];
                        for (Mask pa = rowsAtI; pa; pa &= pa - 1) {
                            int p = __builtin_ctz(pa);
                            for (Mask qa = rowsAtJ & compatible[i][p][j]; qa; qa &= qa - 1) {
                                int q = __builtin_ctz(qa);
                                pent[i][p][j][q]++;
                                pent[j][q][i][p]++;
                            }
                        }
                    }
                }
            }
    }

    void run() {
        Mask domain[MAX_POINTS];
        copy(rootDomain.begin(), rootDomain.end(), domain);
        Mask everyone = (1u << n) - 1;
        search(everyone, domain, 0, 0);
    }

    void search(Mask unassigned, const Mask *domain, int fixedQuads, int fixedPentagons) {
        stats.nodes++;
        if (!unassigned) {
            leaf(fixedQuads, fixedPentagons);
            return;
        }
        int best = -1, bestSize = 99, lowerBound = fixedQuads;
        for (Mask u = unassigned; u; u &= u - 1) {
            int i = __builtin_ctz(u);
            if (!domain[i]) return;
            lowerBound += choices[i].quads[__builtin_ctz(domain[i])];
            int s = __builtin_popcount(domain[i]);
            if (s < bestSize) bestSize = s, best = i;
        }
        ll pentagonCost = (ll)fixedPentagons * weights.w[5];
        if ((ll)lowerBound * weights.w[4] + pentagonCost > spare) return;
        Mask assigned = ((1u << n) - 1) & ~unassigned;
        int others = lowerBound - choices[best].quads[__builtin_ctz(domain[best])];
        Mask rest = unassigned & ~(1u << best);
        for (Mask pa = domain[best]; pa; pa &= pa - 1) {
            int p = __builtin_ctz(pa);
            ll quadCost = (ll)(others + choices[best].quads[p]) * weights.w[4];
            if (quadCost + pentagonCost > spare) break;
            int extra = 0;
            for (Mask a = assigned; a; a &= a - 1) {
                int j = __builtin_ctz(a);
                extra += pent[best][p][j][chosen[j]];
            }
            if (quadCost + (ll)(fixedPentagons + extra) * weights.w[5] > spare) continue;
            Mask next[MAX_POINTS];
            for (int j = 0; j < n; j++) next[j] = domain[j];
            bool dead = false;
            for (Mask r = rest; r; r &= r - 1) {
                int j = __builtin_ctz(r);
                next[j] = domain[j] & compatible[best][p][j];
                if (!next[j]) {
                    dead = true;
                    break;
                }
            }
            if (dead) continue;
            chosen[best] = p;
            search(rest, next, fixedQuads + choices[best].quads[p], fixedPentagons + extra);
        }
    }

    void leaf(int predictedQuads, int predictedPentagons) {
        stats.leaves++;
        Pattern child = parent;
        child.size = n + 1;
        int t = n;
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) {
                bool ijt = !((choices[i].row[chosen[i]] >> j) & 1u);
                orient(child, i, j, t, ijt);
            }
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                if (i != j) {
                    bool itj = (choices[i].row[chosen[i]] >> j) & 1u;
                    if (positive(child, i, t, j) != itj) abort();
                }
        ll counts[MAX_WEIGHTED_SIZE + 1] = {};
        Mask pairMask[MAX_POINTS][MAX_POINTS];
        for (int a = 0; a < n; a++)
            for (int b = a + 1; b < n; b++) {
                Mask m = 0;
                for (int d = b + 1; d < n; d++)
                    if (convexFour(child, a, b, d, t)) m |= 1u << d;
                pairMask[a][b] = m;
            }
        int members[MAX_POINTS];
        countWithNew(pairMask, members, 0, (1u << n) - 1, counts);
        if ((counts[5] != predictedPentagons || counts[4] != predictedQuads) && extensionValid(child, t)) {
            fprintf(stderr, "identity failed: quads %lld vs %d, pentagons %lld vs %d\n", counts[4], predictedQuads, counts[5],
                    predictedPentagons);
            abort();
        }
        if (weigh(weights, counts) > spare) {
            stats.overBudget++;
            return;
        }
        if (!extensionValid(child, t)) {
            stats.invalid++;
            return;
        }
        stats.kept++;
        out.push_back(canonicalKey(child));
    }

    void countWithNew(Mask pairMask[MAX_POINTS][MAX_POINTS], int *members, int depth, Mask candidates, ll *counts) {
        if (depth + 1 >= 4) counts[depth + 1]++;
        if (depth + 1 >= MAX_WEIGHTED_SIZE) return;
        for (Mask rest = candidates; rest; rest &= rest - 1) {
            int next = __builtin_ctz(rest);
            Mask grown = candidates & ~((2u << next) - 1);
            for (int i = 0; i < depth; i++) grown &= pairMask[members[i]][next];
            for (int i = 0; i < depth; i++)
                for (int j = i + 1; j < depth; j++) grown &= oldTables.triple[members[i]][members[j]][next];
            members[depth] = next;
            countWithNew(pairMask, members, depth + 1, grown, counts);
        }
    }
};

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: chain_search N T threads [outprefix]\n");
        return 2;
    }
    int target = atoi(argv[1]);
    ll threshold = atoll(argv[2]);
    int threads = atoi(argv[3]);
    string outPrefix = argc > 4 ? argv[4] : "";
    if (target < 4 || target > MAX_POINTS) return 2;
    ll excess = threshold - (1 + target + binomial(target, 2) + binomial(target, 3));
    vector<Key> current = {Key{}};
    for (int n = 3; n < target; n++) {
        auto start = chrono::steady_clock::now();
        int size = n + 1;
        Weights weights = weightsFor(size, target, excess);
        vector<vector<Key>> found(threads);
        vector<Stats> stats(threads);
        atomic<size_t> cursor{0};
        vector<thread> pool;
        for (int w = 0; w < threads; w++)
            pool.emplace_back([&, w] {
                for (size_t idx; (idx = cursor++) < current.size();) {
                    Pattern parent = decode(current[idx], n);
                    ll counts[MAX_POINTS + 1] = {};
                    countAllConvex(parent, counts, MAX_WEIGHTED_SIZE);
                    ll spare = weights.budget - weigh(weights, counts);
                    if (spare < 0) continue;
                    Extender ex(parent, weights, spare, found[w], stats[w]);
                    if (!ex.prepare()) continue;
                    ex.run();
                }
            });
        for (auto &th : pool) th.join();
        vector<Key> next;
        Stats total;
        for (int w = 0; w < threads; w++) {
            next.insert(next.end(), found[w].begin(), found[w].end());
            vector<Key>().swap(found[w]);
            total.nodes += stats[w].nodes;
            total.leaves += stats[w].leaves;
            total.invalid += stats[w].invalid;
            total.kept += stats[w].kept;
            total.overBudget += stats[w].overBudget;
        }
        sort(next.begin(), next.end());
        next.erase(unique(next.begin(), next.end()), next.end());
        current.swap(next);
        double seconds = chrono::duration<double>(chrono::steady_clock::now() - start).count();
        printf("size=%d patterns=%zu nodes=%lld leaves=%lld over=%lld invalid=%lld kept=%lld time=%.1fs\n", size, current.size(),
               total.nodes, total.leaves, total.overBudget, total.invalid, total.kept, seconds);
        fflush(stdout);
        if (size == target || (!outPrefix.empty() && size >= target - 1)) {
            map<ll, ll> histogram;
            vector<pair<ll, string>> lines;
            for (const Key &key : current) {
                Pattern p = decode(key, size);
                ll tot = totalConvexSubsets(p);
                histogram[tot]++;
                if (!outPrefix.empty()) {
                    string bits;
                    for (int a = 0; a < size; a++)
                        for (int b = a + 1; b < size; b++)
                            for (int c = b + 1; c < size; c++) bits += positive(p, a, b, c) ? '1' : '0';
                    lines.push_back({tot, bits});
                }
            }
            printf("histogram size=%d:", size);
            int shown = 0;
            for (auto &h : histogram) {
                if (shown++ >= 20) break;
                printf(" %lld:%lld", h.first, h.second);
            }
            printf("\n");
            fflush(stdout);
            if (!outPrefix.empty()) {
                string path = outPrefix + "." + to_string(size);
                FILE *f = fopen(path.c_str(), "w");
                if (!f) abort();
                sort(lines.begin(), lines.end());
                for (auto &l : lines) fprintf(f, "%d %lld %s\n", size, l.first, l.second.c_str());
                if (fclose(f)) abort();
            }
        }
        if (current.empty()) break;
    }
    return 0;
}
