#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <numeric>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>
#include <omp.h>

using Val = int32_t;
static const Val INF = 1 << 29;
static const int MAXN = 6;

struct Settings {
    int dimension = 4;
    int maxSide = 12;
    int pinwheelLimit = 0;
    int cyclicLimit = 0;
    int threads = 8;
    std::string outDir = "out";
};

struct ChildBox {
    std::array<int, MAXN> offset{};
    std::array<int, MAXN> sides{};
};

struct Choice {
    bool isCube = false;
    int kind = 0;
    std::vector<ChildBox> children;
    std::vector<int> residues;
};

struct Cube {
    std::array<int64_t, MAXN> corner{};
    int64_t side = 0;
};

template <int N>
class Solver {
public:
    static constexpr int MS = 1 << N;
    static constexpr int M = MS - 1;

    explicit Solver(const Settings& s) : cfg(s) {}

    void run();

private:
    Settings cfg;
    std::vector<std::vector<uint64_t>> binomTable;
    uint64_t boxCount = 0;
    std::vector<Val> table;
    std::vector<Val> minimumOf;
    std::vector<std::array<uint8_t, N>> sidesByRank;
    std::vector<std::vector<uint64_t>> ranksBySum;
    std::unordered_map<uint64_t, Choice> memo;
    std::map<std::string, long> patternUse;

    uint64_t binom(int a, int b) const {
        if (b < 0 || a < b) return 0;
        return binomTable[a][b];
    }

    uint64_t rankSorted(const int* a) const {
        uint64_t r = 0;
        for (int i = 0; i < N; i++) r += binom(a[i] - 1 + i, i + 1);
        return r;
    }

    uint64_t rankAny(const int* raw) const {
        int a[N];
        for (int i = 0; i < N; i++) a[i] = raw[i];
        std::sort(a, a + N);
        return rankSorted(a);
    }

    const Val* values(uint64_t r) const { return table.data() + r * MS; }

    static void convInto(Val* __restrict out, const Val* x, const Val* y) {
        alignas(64) Val doubled[3 * MS];
        for (int j = 0; j < 2 * MS; j++) doubled[j] = y[j % M];
        int finiteX = 0, finiteY = 0;
        for (int i = 0; i < M; i++) {
            finiteX += x[i] < INF;
            finiteY += y[i] < INF;
        }
        if (finiteX == 0 || finiteY == 0) return;
        for (int i = 0; i < M; i++) {
            const Val xi = x[i];
            if (xi >= INF) continue;
            const Val* src = doubled + M - i;
            for (int k = 0; k < MS; k++) {
                const Val s = xi + src[k];
                out[k] = s < out[k] ? s : out[k];
            }
        }
    }

    static void clampInf(Val* v) {
        for (int k = 0; k < MS; k++) v[k] = v[k] < INF ? v[k] : INF;
        v[M] = v[0];
    }

    static void fillInf(Val* v) {
        for (int k = 0; k < MS; k++) v[k] = INF;
    }

    void buildBoxes();
    void computeBox(uint64_t r, Val* out);
    void guillotine(const int* a, Val* out);
    void fiveWay(const std::array<ChildBox, 5>& kids, Val* out);
    void pinwheel(const int* a, Val* out);
    void cyclic(const int* a, Val* out);

    template <typename Visit>
    void forEachPinwheel(const int* a, bool allAxes, Visit visit) const;
    template <typename Visit>
    void forEachCyclic(const int* a, bool allAxes, Visit visit) const;

    bool matchChildren(const std::vector<ChildBox>& kids, int residue, Val target, std::vector<int>& residues) const;
    const Choice& choose(const int* a, int residue);
    void emit(const int* a, int residue, const std::array<int64_t, MAXN>& origin, const std::array<int, MAXN>& perm,
              std::vector<Cube>& out);
    std::vector<Cube> dissectCube(int side, int residue);
};

template <int N>
void Solver<N>::buildBoxes() {
    const int top = cfg.maxSide + N + 2;
    binomTable.assign(top + 1, std::vector<uint64_t>(N + 2, 0));
    for (int a = 0; a <= top; a++) {
        binomTable[a][0] = 1;
        for (int b = 1; b <= std::min(a, N + 1); b++)
            binomTable[a][b] = binomTable[a - 1][b - 1] + (b <= a - 1 ? binomTable[a - 1][b] : 0);
    }
    boxCount = binom(cfg.maxSide + N - 1, N);
    sidesByRank.assign(boxCount, {});
    ranksBySum.assign(N * cfg.maxSide + 1, {});
    int a[N];
    for (int i = 0; i < N; i++) a[i] = 1;
    while (true) {
        const uint64_t r = rankSorted(a);
        int sum = 0;
        for (int i = 0; i < N; i++) {
            sidesByRank[r][i] = static_cast<uint8_t>(a[i]);
            sum += a[i];
        }
        ranksBySum[sum].push_back(r);
        int i = N - 1;
        while (i >= 0 && a[i] == cfg.maxSide) i--;
        if (i < 0) break;
        a[i]++;
        for (int j = i + 1; j < N; j++) a[j] = a[i];
    }
    table.assign(boxCount * MS, INF);
    minimumOf.assign(boxCount, INF);
}

template <int N>
void Solver<N>::guillotine(const int* a, Val* out) {
    int b[N], c[N];
    for (int j = 0; j < N; j++) {
        if (j > 0 && a[j] == a[j - 1]) continue;
        for (int p = 1; p <= a[j] / 2; p++) {
            for (int i = 0; i < N; i++) b[i] = c[i] = a[i];
            b[j] = p;
            c[j] = a[j] - p;
            convInto(out, values(rankAny(b)), values(rankAny(c)));
        }
    }
}

template <int N>
template <typename Visit>
void Solver<N>::forEachPinwheel(const int* a, bool allAxes, Visit visit) const {
    for (int j = 0; j < N; j++) {
        if (!allAxes && j > 0 && a[j] == a[j - 1]) continue;
        for (int k = j + 1; k < N; k++) {
            if (!allAxes && k > j + 1 && a[k] == a[k - 1]) continue;
            const int A = a[j], B = a[k];
            if (A < 3 || B < 3) continue;
            for (int x1 = 1; x1 < A; x1++)
                for (int x2 = x1 + 1; x2 < A; x2++) {
                    if (!allAxes && x1 + x2 > A) continue;
                    for (int y1 = 1; y1 < B; y1++)
                        for (int y2 = y1 + 1; y2 < B; y2++) {
                            std::array<ChildBox, 5> kids;
                            for (auto& kid : kids)
                                for (int i = 0; i < N; i++) kid.sides[i] = a[i];
                            kids[0].sides[j] = x2;
                            kids[0].sides[k] = y1;
                            kids[1].offset[j] = x2;
                            kids[1].sides[j] = A - x2;
                            kids[1].sides[k] = y2;
                            kids[2].offset[j] = x1;
                            kids[2].offset[k] = y2;
                            kids[2].sides[j] = A - x1;
                            kids[2].sides[k] = B - y2;
                            kids[3].offset[k] = y1;
                            kids[3].sides[j] = x1;
                            kids[3].sides[k] = B - y1;
                            kids[4].offset[j] = x1;
                            kids[4].offset[k] = y1;
                            kids[4].sides[j] = x2 - x1;
                            kids[4].sides[k] = y2 - y1;
                            visit(kids);
                        }
                }
        }
    }
}

template <int N>
template <typename Visit>
void Solver<N>::forEachCyclic(const int* a, bool allAxes, Visit visit) const {
    for (int j = 0; j < N; j++) {
        if (!allAxes && j > 0 && a[j] == a[j - 1]) continue;
        for (int k = j + 1; k < N; k++) {
            if (!allAxes && k > j + 1 && a[k] == a[k - 1]) continue;
            for (int l = k + 1; l < N; l++) {
                if (!allAxes && l > k + 1 && a[l] == a[l - 1]) continue;
                const int A = a[j], B = a[k], C = a[l];
                if (A < 2 || B < 2 || C < 2) continue;
                for (int chirality = 0; chirality < 2; chirality++) {
                    const int u = chirality == 0 ? k : l;
                    const int w = chirality == 0 ? l : k;
                    const int U = a[u], W = a[w];
                    for (int p = 1; p < A; p++)
                        for (int q = 1; q < U; q++)
                            for (int t = 1; t < W; t++) {
                                std::array<ChildBox, 5> kids;
                                for (auto& kid : kids)
                                    for (int i = 0; i < N; i++) kid.sides[i] = a[i];
                                kids[0].sides[j] = p;
                                kids[0].sides[u] = q;
                                kids[0].sides[w] = t;
                                kids[1].offset[j] = p;
                                kids[1].sides[j] = A - p;
                                kids[1].sides[u] = q;
                                kids[2].offset[u] = q;
                                kids[2].sides[u] = U - q;
                                kids[2].sides[w] = t;
                                kids[3].offset[w] = t;
                                kids[3].sides[j] = p;
                                kids[3].sides[w] = W - t;
                                kids[4].offset[j] = p;
                                kids[4].offset[u] = q;
                                kids[4].offset[w] = t;
                                kids[4].sides[j] = A - p;
                                kids[4].sides[u] = U - q;
                                kids[4].sides[w] = W - t;
                                visit(kids);
                            }
                }
            }
        }
    }
}

template <int N>
void Solver<N>::fiveWay(const std::array<ChildBox, 5>& kids, Val* out) {
    uint64_t ranks[5];
    int64_t lowerBound = 0;
    for (int i = 0; i < 5; i++) {
        ranks[i] = rankAny(kids[i].sides.data());
        lowerBound += minimumOf[ranks[i]];
    }
    Val worstCurrent = 0;
    for (int k = 0; k < M; k++) worstCurrent = std::max(worstCurrent, out[k]);
    if (lowerBound >= worstCurrent) return;
    alignas(64) Val first[MS], second[MS], third[MS];
    fillInf(first);
    convInto(first, values(ranks[0]), values(ranks[1]));
    clampInf(first);
    fillInf(second);
    convInto(second, first, values(ranks[2]));
    clampInf(second);
    fillInf(third);
    convInto(third, second, values(ranks[3]));
    clampInf(third);
    convInto(out, third, values(ranks[4]));
    clampInf(out);
}

template <int N>
void Solver<N>::pinwheel(const int* a, Val* out) {
    forEachPinwheel(a, false, [&](const std::array<ChildBox, 5>& kids) { fiveWay(kids, out); });
}

template <int N>
void Solver<N>::cyclic(const int* a, Val* out) {
    forEachCyclic(a, false, [&](const std::array<ChildBox, 5>& kids) { fiveWay(kids, out); });
}

template <int N>
void Solver<N>::computeBox(uint64_t r, Val* out) {
    int a[N];
    for (int i = 0; i < N; i++) a[i] = sidesByRank[r][i];
    fillInf(out);
    if (a[0] == a[N - 1]) out[1 % M] = 1;
    guillotine(a, out);
    clampInf(out);
    if (cfg.pinwheelLimit > 0 && a[N - 1] <= cfg.pinwheelLimit) pinwheel(a, out);
    if (cfg.cyclicLimit > 0 && a[N - 1] <= cfg.cyclicLimit) cyclic(a, out);
    clampInf(out);
}

template <int N>
bool Solver<N>::matchChildren(const std::vector<ChildBox>& kids, int residue, Val target,
                              std::vector<int>& residues) const {
    const size_t m = kids.size();
    std::vector<std::array<Val, MS>> prefix(m);
    std::vector<const Val*> vecs(m);
    for (size_t i = 0; i < m; i++) vecs[i] = values(rankAny(kids[i].sides.data()));
    for (int k = 0; k < MS; k++) prefix[0][k] = vecs[0][k];
    for (size_t i = 1; i < m; i++) {
        fillInf(prefix[i].data());
        convInto(prefix[i].data(), prefix[i - 1].data(), vecs[i]);
        clampInf(prefix[i].data());
    }
    if (prefix[m - 1][residue] != target) return false;
    residues.assign(m, 0);
    int cur = residue;
    Val curVal = target;
    for (size_t i = m - 1; i >= 1; i--) {
        bool found = false;
        for (int ri = 0; ri < M && !found; ri++) {
            const int rest = ((cur - ri) % M + M) % M;
            if (vecs[i][ri] < INF && prefix[i - 1][rest] < INF && vecs[i][ri] + prefix[i - 1][rest] == curVal) {
                residues[i] = ri;
                cur = rest;
                curVal = prefix[i - 1][rest];
                found = true;
            }
        }
        if (!found) return false;
    }
    if (vecs[0][cur] != curVal) return false;
    residues[0] = cur;
    return true;
}

template <int N>
const Choice& Solver<N>::choose(const int* a, int residue) {
    const uint64_t key = rankSorted(a) * MS + residue;
    auto found = memo.find(key);
    if (found != memo.end()) return found->second;
    const Val target = values(rankSorted(a))[residue];
    if (target >= INF) {
        std::fprintf(stderr, "unreachable residue requested\n");
        std::exit(3);
    }
    Choice choice;
    if (a[0] == a[N - 1] && residue == 1 % M && target == 1) {
        choice.isCube = true;
        choice.kind = 0;
        return memo.emplace(key, choice).first->second;
    }
    bool done = false;
    for (int j = 0; j < N && !done; j++)
        for (int p = 1; p < a[j] && !done; p++) {
            std::vector<ChildBox> kids(2);
            for (int i = 0; i < N; i++) kids[0].sides[i] = kids[1].sides[i] = a[i];
            kids[0].sides[j] = p;
            kids[1].sides[j] = a[j] - p;
            kids[1].offset[j] = p;
            std::vector<int> res;
            if (matchChildren(kids, residue, target, res)) {
                choice.children = kids;
                choice.residues = res;
                choice.kind = 1;
                done = true;
            }
        }
    int patternKind = 0;
    auto tryPattern = [&](const std::array<ChildBox, 5>& arr) {
        if (done) return;
        std::vector<ChildBox> kids(arr.begin(), arr.end());
        std::vector<int> res;
        if (matchChildren(kids, residue, target, res)) {
            choice.children = kids;
            choice.residues = res;
            choice.kind = patternKind;
            done = true;
        }
    };
    patternKind = 2;
    if (!done && cfg.pinwheelLimit > 0 && a[N - 1] <= cfg.pinwheelLimit) forEachPinwheel(a, true, tryPattern);
    patternKind = 3;
    if (!done && cfg.cyclicLimit > 0 && a[N - 1] <= cfg.cyclicLimit) forEachCyclic(a, true, tryPattern);
    if (!done) {
        std::fprintf(stderr, "reconstruction failed\n");
        std::exit(4);
    }
    return memo.emplace(key, choice).first->second;
}

template <int N>
void Solver<N>::emit(const int* a, int residue, const std::array<int64_t, MAXN>& origin,
                     const std::array<int, MAXN>& perm, std::vector<Cube>& out) {
    const Choice choice = choose(a, residue);
    if (choice.isCube) {
        Cube c;
        c.corner = origin;
        c.side = a[0];
        out.push_back(c);
        return;
    }
    if (choice.kind >= 2) {
        std::string label = choice.kind == 2 ? "pinwheel" : "cyclic";
        label += " box";
        for (int i = 0; i < N; i++) label += " " + std::to_string(a[i]);
        label += " ->";
        for (const auto& kid : choice.children) {
            label += " (";
            for (int i = 0; i < N; i++) label += (i ? "x" : "") + std::to_string(kid.sides[i]);
            label += ")";
        }
        patternUse[label]++;
    }
    for (size_t i = 0; i < choice.children.size(); i++) {
        const ChildBox& kid = choice.children[i];
        std::array<int64_t, MAXN> childOrigin = origin;
        for (int c = 0; c < N; c++) childOrigin[perm[c]] += kid.offset[c];
        std::array<int, MAXN> order{};
        std::iota(order.begin(), order.begin() + N, 0);
        std::stable_sort(order.begin(), order.begin() + N, [&](int x, int y) { return kid.sides[x] < kid.sides[y]; });
        std::array<int, MAXN> childPerm{};
        int childSides[N];
        for (int q = 0; q < N; q++) {
            childPerm[q] = perm[order[q]];
            childSides[q] = kid.sides[order[q]];
        }
        emit(childSides, choice.residues[i], childOrigin, childPerm, out);
    }
}

template <int N>
std::vector<Cube> Solver<N>::dissectCube(int side, int residue) {
    int a[N];
    for (int i = 0; i < N; i++) a[i] = side;
    std::array<int64_t, MAXN> origin{};
    std::array<int, MAXN> perm{};
    std::iota(perm.begin(), perm.begin() + N, 0);
    std::vector<Cube> out;
    emit(a, residue, origin, perm, out);
    return out;
}

static int64_t gcd64(int64_t a, int64_t b) { return b == 0 ? a : gcd64(b, a % b); }

template <int N>
void Solver<N>::run() {
    const double start = omp_get_wtime();
    buildBoxes();
    omp_set_num_threads(cfg.threads);
    for (size_t sum = 0; sum < ranksBySum.size(); sum++) {
        const auto& bucket = ranksBySum[sum];
        const long count = static_cast<long>(bucket.size());
#pragma omp parallel for schedule(dynamic, 1)
        for (long i = 0; i < count; i++) {
            alignas(64) Val local[MS];
            computeBox(bucket[i], local);
            std::memcpy(table.data() + bucket[i] * MS, local, sizeof(local));
            minimumOf[bucket[i]] = *std::min_element(local, local + M);
        }
    }
    const double dpTime = omp_get_wtime() - start;

    std::vector<Val> direct(M, INF);
    std::vector<int> directSide(M, 0);
    for (int t = 1; t <= cfg.maxSide; t++) {
        int a[N];
        for (int i = 0; i < N; i++) a[i] = t;
        const Val* v = values(rankSorted(a));
        for (int r = 0; r < M; r++)
            if (v[r] < direct[r]) {
                direct[r] = v[r];
                directSide[r] = t;
            }
    }

    std::vector<int64_t> dist(M, INT64_MAX);
    std::vector<int> viaIncrement(M, -1), previous(M, -1);
    std::vector<bool> settled(M, false);
    dist[0] = 0;
    for (int round = 0; round < M; round++) {
        int best = -1;
        for (int x = 0; x < M; x++)
            if (!settled[x] && dist[x] < INT64_MAX && (best < 0 || dist[x] < dist[best])) best = x;
        if (best < 0) break;
        settled[best] = true;
        for (int r = 0; r < M; r++) {
            if (direct[r] >= INF || r == 1 % M) continue;
            const int64_t inc = direct[r] - 1;
            const int y = (best + r - 1 + M) % M;
            if (dist[best] + inc < dist[y]) {
                dist[y] = dist[best] + inc;
                viaIncrement[y] = r;
                previous[y] = best;
            }
        }
    }

    std::string dir = cfg.outDir;
    std::FILE* directFile = std::fopen((dir + "/direct.txt").c_str(), "w");
    std::fprintf(directFile, "# n %d maxSide %d pinwheel %d cyclic %d boxes %llu dpSeconds %.1f\n", N, cfg.maxSide,
                 cfg.pinwheelLimit, cfg.cyclicLimit, static_cast<unsigned long long>(boxCount), dpTime);
    for (int r = 0; r < M; r++) {
        if (direct[r] >= INF)
            std::fprintf(directFile, "%d none\n", r);
        else
            std::fprintf(directFile, "%d %d %d\n", r, direct[r], directSide[r]);
    }
    for (int t = 2; t <= cfg.maxSide; t++) {
        int a[N];
        for (int i = 0; i < N; i++) a[i] = t;
        const Val* v = values(rankSorted(a));
        int argmin = -1;
        for (int r = 0; r < M; r++)
            if (r != 1 % M && v[r] < INF && (argmin < 0 || v[r] < v[argmin])) argmin = r;
        if (argmin >= 0) std::fprintf(directFile, "# cube %d least nontrivial %d residue %d\n", t, v[argmin], argmin);
    }
    std::fclose(directFile);

    std::FILE* summary = std::fopen((dir + "/summary.txt").c_str(), "w");
    std::FILE* plan = std::fopen((dir + "/plan.txt").c_str(), "w");
    int64_t worst = 0;
    int64_t worstPlanned = 0;
    for (int r = 0; r < M; r++)
        if (dist[(r - 1 + M) % M] != INT64_MAX) worstPlanned = std::max(worstPlanned, 1 + dist[(r - 1 + M) % M]);
    for (int r = 0; r < M; r++) {
        const int start = (r - 1 + M) % M;
        if (dist[start] == INT64_MAX) {
            std::fprintf(stderr, "residue %d unreachable\n", r);
            std::exit(5);
        }
        std::vector<int> steps;
        for (int x = start; x != 0; x = previous[x]) steps.push_back(viaIncrement[x]);
        std::stable_sort(steps.begin(), steps.end(),
                         [&](int p, int q) { return directSide[p] > directSide[q]; });
        std::vector<Cube> cubes;
        int64_t gridSide = 1;
        if (steps.empty()) {
            Cube c;
            c.side = 1;
            cubes.push_back(c);
        } else {
            cubes = dissectCube(directSide[steps[0]], steps[0]);
            gridSide = directSide[steps[0]];
            for (size_t s = 1; s < steps.size(); s++) {
                const int t = directSide[steps[s]];
                std::vector<Cube> inner = dissectCube(t, steps[s]);
                size_t host = 0;
                int64_t bestGcd = -1;
                for (size_t i = 0; i < cubes.size(); i++) {
                    const int64_t g = gcd64(cubes[i].side, t);
                    if (g > bestGcd || (g == bestGcd && cubes[i].side < cubes[host].side)) {
                        bestGcd = g;
                        host = i;
                    }
                }
                const int64_t scale = t / bestGcd;
                for (auto& c : cubes) {
                    for (int i = 0; i < N; i++) c.corner[i] *= scale;
                    c.side *= scale;
                }
                gridSide *= scale;
                const Cube hostCube = cubes[host];
                const int64_t factor = hostCube.side / t;
                cubes.erase(cubes.begin() + static_cast<long>(host));
                for (const auto& q : inner) {
                    Cube c;
                    for (int i = 0; i < N; i++) c.corner[i] = hostCube.corner[i] + q.corner[i] * factor;
                    c.side = q.side * factor;
                    cubes.push_back(c);
                }
            }
        }
        const int64_t expected = 1 + dist[start];
        if (static_cast<int64_t>(cubes.size()) != expected) {
            std::fprintf(stderr, "size mismatch for residue %d\n", r);
            std::exit(6);
        }
        worst = std::max(worst, expected);
        std::fprintf(summary, "%d %lld %lld\n", r, static_cast<long long>(expected), static_cast<long long>(gridSide));
        std::fprintf(plan, "%d %lld", r, static_cast<long long>(expected));
        for (int st : steps) std::fprintf(plan, " [%d:%d@%d]", st, direct[st], directSide[st]);
        std::fprintf(plan, "\n");
        if (expected == worstPlanned) {
            std::FILE* pf = std::fopen((dir + "/patterns.txt").c_str(), "w");
            std::fprintf(pf, "patterns used in residue %d\n", r);
            for (const auto& [label, count] : patternUse) std::fprintf(pf, "%ld %s\n", count, label.c_str());
            std::fclose(pf);
        }
        patternUse.clear();
        std::string name = dir + "/r" + std::to_string(r) + ".txt";
        std::FILE* f = std::fopen(name.c_str(), "w");
        std::fprintf(f, "%d %lld %zu\n", N, static_cast<long long>(gridSide), cubes.size());
        for (const auto& c : cubes) {
            for (int i = 0; i < N; i++) std::fprintf(f, "%lld ", static_cast<long long>(c.corner[i]));
            std::fprintf(f, "%lld\n", static_cast<long long>(c.side));
        }
        std::fclose(f);
    }
    std::fclose(summary);
    std::fclose(plan);
    std::printf("n %d maxSide %d pinwheel %d cyclic %d boxes %llu dpSeconds %.1f worst %lld bound %lld totalSeconds %.1f\n",
                N, cfg.maxSide, cfg.pinwheelLimit, cfg.cyclicLimit, static_cast<unsigned long long>(boxCount), dpTime,
                static_cast<long long>(worst), static_cast<long long>(worst - M + 1), omp_get_wtime() - start);
}

int main(int argc, char** argv) {
    Settings cfg;
    if (argc < 4) {
        std::fprintf(stderr, "usage: dp n maxSide outDir [--pinwheel P] [--cyclic C] [--threads T]\n");
        return 2;
    }
    cfg.dimension = std::atoi(argv[1]);
    cfg.maxSide = std::atoi(argv[2]);
    cfg.outDir = argv[3];
    for (int i = 4; i + 1 < argc; i += 2) {
        const std::string flag = argv[i];
        const int value = std::atoi(argv[i + 1]);
        if (flag == "--pinwheel")
            cfg.pinwheelLimit = value;
        else if (flag == "--cyclic")
            cfg.cyclicLimit = value;
        else if (flag == "--threads")
            cfg.threads = value;
        else {
            std::fprintf(stderr, "unknown flag\n");
            return 2;
        }
    }
    if (cfg.maxSide < 1 || cfg.maxSide > 250) return 2;
    switch (cfg.dimension) {
        case 2: Solver<2>(cfg).run(); break;
        case 3: Solver<3>(cfg).run(); break;
        case 4: Solver<4>(cfg).run(); break;
        case 5: Solver<5>(cfg).run(); break;
        case 6: Solver<6>(cfg).run(); break;
        default: return 2;
    }
    return 0;
}
