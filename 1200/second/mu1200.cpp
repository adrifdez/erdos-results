#include <gmp.h>
#include <time.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using u64 = uint64_t;
using u128 = unsigned __int128;

constexpr int MaxN = 126;
constexpr int MaxSmall = 20;
constexpr int MaxLarge = 16;
constexpr int MaxPrimes = 36;
constexpr int MaxDepth = 320;
constexpr int CacheBits = 18;

struct Cost {
  u64 w[3];
};

static inline Cost costZero() { return Cost{{0, 0, 0}}; }
static inline Cost costInfinite() { return Cost{{~0ULL, ~0ULL, ~0ULL}}; }
static inline bool isInfinite(const Cost& a) { return a.w[0] == ~0ULL && a.w[1] == ~0ULL && a.w[2] == ~0ULL; }
static inline int compareCost(const Cost& a, const Cost& b) {
  for (int i = 2; i >= 0; i--)
    if (a.w[i] != b.w[i]) return a.w[i] < b.w[i] ? -1 : 1;
  return 0;
}
static inline Cost addCost(const Cost& a, const Cost& b) {
  Cost r;
  u128 carry = 0;
  for (int i = 0; i < 3; i++) {
    carry += (u128)a.w[i] + b.w[i];
    r.w[i] = (u64)carry;
    carry >>= 64;
  }
  return r;
}
static inline Cost subtractCost(const Cost& a, const Cost& b) {
  Cost r;
  u64 borrow = 0;
  for (int i = 0; i < 3; i++) {
    u128 t = (u128)a.w[i] - b.w[i] - borrow;
    r.w[i] = (u64)t;
    borrow = (u64)(t >> 64) ? 1 : 0;
  }
  return r;
}
static inline Cost maxCost(const Cost& a, const Cost& b) { return compareCost(a, b) >= 0 ? a : b; }

static inline int popcount128(u128 x) { return __builtin_popcountll((u64)x) + __builtin_popcountll((u64)(x >> 64)); }
static inline int lowestBit(u128 x) {
  u64 lo = (u64)x;
  return lo ? __builtin_ctzll(lo) : 64 + __builtin_ctzll((u64)(x >> 64));
}
static inline u128 bit(int n) { return (u128)1 << n; }

static void mpzToCost(Cost& k, const mpz_t z) {
  size_t count = 0;
  k = costZero();
  if (mpz_sgn(z) < 0 || mpz_sizeinbase(z, 2) > 190) {
    fprintf(stderr, "numerator out of range\n");
    exit(2);
  }
  mpz_export(k.w, &count, -1, 8, 0, 0, z);
}
static void costToMpz(mpz_t z, const Cost& k) { mpz_import(z, 3, -1, 8, 0, 0, k.w); }

static std::string costToHex(const Cost& k) {
  char buffer[64];
  snprintf(buffer, sizeof buffer, "%016llx%016llx%016llx", (unsigned long long)k.w[2], (unsigned long long)k.w[1],
           (unsigned long long)k.w[0]);
  return buffer;
}
static bool hexToCost(const char* text, Cost& k) {
  if (strlen(text) != 48) return false;
  for (int i = 0; i < 3; i++) {
    char part[17];
    memcpy(part, text + 16 * i, 16);
    part[16] = 0;
    char* end = nullptr;
    k.w[2 - i] = strtoull(part, &end, 16);
    if (*end) return false;
  }
  return true;
}

static double cpuSeconds() {
  timespec ts;
  clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static bool isPrime(int p) {
  if (p < 2) return false;
  for (int d = 2; d * d <= p; d++)
    if (p % d == 0) return false;
  return true;
}

struct Instance {
  int N = 0, primeCount = 0, smallCount = 0, largeCount = 0;
  int primes[MaxPrimes];
  int small[MaxSmall];
  int large[MaxLarge];
  Cost smallWeight[MaxSmall];
  Cost largeWeight[MaxLarge];
  u128 cls[MaxSmall][64];
  unsigned char residueOf[MaxSmall][MaxN + 2];
  int capacity[MaxSmall];
  u128 full = 0;
  u128 largeOffsets = 0;
  int largeByCost[MaxLarge];
  Cost cheapestLarge[MaxLarge + 1];
  Cost totalLarge;
  mpz_t M;

  void build(int n) {
    N = n;
    primeCount = smallCount = largeCount = 0;
    for (int p = 2; p <= N; p++) {
      if (!isPrime(p)) continue;
      primes[primeCount++] = p;
      if (2 * p <= N)
        small[smallCount++] = p;
      else
        large[largeCount++] = p;
    }
    mpz_init_set_ui(M, 1);
    for (int i = 0; i < primeCount; i++) mpz_mul_ui(M, M, primes[i]);
    mpz_t quotient;
    mpz_init(quotient);
    totalLarge = costZero();
    for (int i = 0; i < smallCount; i++) {
      mpz_divexact_ui(quotient, M, small[i]);
      mpzToCost(smallWeight[i], quotient);
    }
    for (int j = 0; j < largeCount; j++) {
      mpz_divexact_ui(quotient, M, large[j]);
      mpzToCost(largeWeight[j], quotient);
      totalLarge = addCost(totalLarge, largeWeight[j]);
    }
    mpz_clear(quotient);
    full = 0;
    for (int x = 1; x <= N; x++) full |= bit(x);
    for (int i = 0; i < smallCount; i++) {
      for (int a = 0; a < 64; a++) cls[i][a] = 0;
      for (int x = 1; x <= N; x++) cls[i][x % small[i]] |= bit(x);
      for (int x = 0; x <= N + 1; x++) residueOf[i][x] = (unsigned char)(x % small[i]);
      capacity[i] = (N + small[i] - 1) / small[i];
    }
    largeOffsets = 0;
    for (int j = 0; j < largeCount; j++) largeOffsets |= bit(large[j]);
    for (int j = 0; j < largeCount; j++) largeByCost[j] = j;
    std::sort(largeByCost, largeByCost + largeCount, [&](int a, int b) { return large[a] > large[b]; });
    cheapestLarge[0] = costZero();
    for (int k = 0; k < largeCount; k++) cheapestLarge[k + 1] = addCost(cheapestLarge[k], largeWeight[largeByCost[k]]);
  }

  Cost weightOfPrime(int p) const {
    for (int i = 0; i < smallCount; i++)
      if (small[i] == p) return smallWeight[i];
    for (int j = 0; j < largeCount; j++)
      if (large[j] == p) return largeWeight[j];
    fprintf(stderr, "prime %d not available\n", p);
    exit(3);
  }

  int primeIndex(int p) const {
    for (int i = 0; i < primeCount; i++)
      if (primes[i] == p) return i;
    return -1;
  }
};

struct Witness {
  std::vector<std::pair<int, int>> classes;
  Cost cost = costZero();
};

static bool coversInterval(const Instance& I, const std::vector<std::pair<int, int>>& classes, u128* uncovered) {
  u128 covered = 0;
  for (auto& c : classes)
    for (int x = 1; x <= I.N; x++)
      if (((x - c.second) % c.first + c.first) % c.first == 0) covered |= bit(x);
  if (uncovered) *uncovered = I.full & ~covered;
  return (covered & I.full) == I.full;
}

static Witness minimalWitness(const Instance& I, std::vector<std::pair<int, int>> classes) {
  std::sort(classes.begin(), classes.end());
  std::vector<u128> masks(classes.size());
  for (size_t k = 0; k < classes.size(); k++) {
    u128 m = 0;
    int p = classes[k].first, a = ((classes[k].second % p) + p) % p;
    classes[k].second = a;
    for (int x = 1; x <= I.N; x++)
      if (x % p == a) m |= bit(x);
    masks[k] = m;
  }
  std::vector<char> keep(classes.size(), 1);
  for (size_t k = 0; k < classes.size(); k++) {
    u128 rest = 0;
    for (size_t t = 0; t < classes.size(); t++)
      if (t != k && keep[t]) rest |= masks[t];
    if ((rest & I.full) == I.full) keep[k] = 0;
  }
  Witness w;
  for (size_t k = 0; k < classes.size(); k++)
    if (keep[k]) {
      w.classes.push_back(classes[k]);
      w.cost = addCost(w.cost, I.weightOfPrime(classes[k].first));
    }
  return w;
}

struct Node {
  u128 R, X;
  uint32_t un;
  bool symmetric;
  signed char assigned[MaxSmall];
  u64 allowed[MaxSmall];
};

struct Job {
  uint32_t E = 0;
  int next = 0;
  uint32_t smask = 0;
  Cost Ks;
  Cost floor;
  int center = 0;
  std::atomic<int> pending{0};
  std::atomic<bool> found{false};
  std::atomic<bool> restricted{false};
  std::atomic<u64> nodes{0};
  bool priority = false;
};

struct Task {
  int kind = 0;
  uint32_t E = 0;
  int next = 0;
  Job* job = nullptr;
  Node node;
};

enum MapState : unsigned char { Unknown = 0, Bounded = 1, Refuted = 2 };

struct MapEntry {
  unsigned char state = Unknown;
  Cost bound;
};

static inline unsigned char loadState(const MapEntry& e) { return __atomic_load_n(&e.state, __ATOMIC_ACQUIRE); }
static inline void storeState(MapEntry& e, unsigned char s) { __atomic_store_n(&e.state, s, __ATOMIC_RELEASE); }

struct Stats {
  std::atomic<u64> outerNodes{0}, searched{0}, skippedByBound{0}, refuted{0}, capacityPruned{0}, reuseRefuted{0},
      reuseSkipped{0}, innerNodes{0}, donations{0}, phase1Searches{0}, phase1Nodes{0}, refutedEarlier{0}, searchedEarlier{0},
      passes{0}, probePasses{0}, refutedViaSuperset{0};
  Cost lastFailedCap;
  bool haveFailedCap = false;
};

struct Shared {
  std::mutex bestLock;
  bool haveU = false;
  Cost U;
  bool haveGiven = false;
  Cost given;
  Witness best;
  std::string bestSource = "none";
  std::atomic<u64> version{0};

  std::mutex queueLock;
  std::condition_variable queueSignal;
  std::vector<Task> queue;
  std::atomic<int> queued{0};
  std::atomic<int> waiting{0};
  int active = 0;
  bool finished = false;
  bool donationEnabled = false;

  std::vector<MapEntry> currentMap;
  std::vector<MapEntry> previousMap;
  uint32_t previousMask = 0;
  bool havePrevious = false;

  Stats stats;

  bool offer(const Witness& w, const char* source) {
    std::lock_guard<std::mutex> guard(bestLock);
    if (haveU && compareCost(w.cost, U) >= 0) return false;
    haveU = true;
    U = w.cost;
    best = w;
    bestSource = source;
    version.fetch_add(1, std::memory_order_release);
    return true;
  }

  bool readU(Cost& out) {
    std::lock_guard<std::mutex> guard(bestLock);
    out = U;
    return haveU;
  }

  void push(const Task& t) {
    {
      std::lock_guard<std::mutex> guard(queueLock);
      queue.push_back(t);
      queued.fetch_add(1, std::memory_order_relaxed);
    }
    queueSignal.notify_one();
  }

  void pushMany(std::vector<Task>& tasks) {
    if (tasks.empty()) return;
    {
      std::lock_guard<std::mutex> guard(queueLock);
      for (auto it = tasks.rbegin(); it != tasks.rend(); ++it) queue.push_back(*it);
      queued.fetch_add((int)tasks.size(), std::memory_order_relaxed);
    }
    queueSignal.notify_all();
  }

  bool hungry() const {
    return donationEnabled && waiting.load(std::memory_order_relaxed) > 0 && queued.load(std::memory_order_relaxed) == 0;
  }
};

struct CacheEntry {
  u128 key;
  Cost value;
};

struct Frame {
  Node* node;
  bool elementBranch;
  bool symmetricParent;
  int element;
  int prime;
  int count;
  int index;
  bool xPending;
  unsigned char options[64];
};

struct Searcher {
  const Instance& I;
  Shared& G;
  Job* job = nullptr;
  Cost Ks;
  Cost floor;
  Cost beta;
  bool betaInfinite = true;
  int affordable = 0;
  bool restricted = false;
  bool found = false;
  bool stop = false;
  bool aborted = false;
  u64 nodes = 0, limit = 0, nextCheck = 0;
  u64 seenVersion = ~0ULL;
  int center = 0;
  std::vector<CacheEntry> cache;
  Cost lcBest;
  int pathLength = 0, bestLength = 0;
  int pathPrime[2 * MaxN + 4], pathElement[2 * MaxN + 4], bestPrime[2 * MaxN + 4], bestElement[2 * MaxN + 4];
  Frame frames[MaxDepth];
  int frameDepth = 0;
  const char* sourceLabel = "phase2";

  Searcher(const Instance& inst, Shared& g) : I(inst), G(g) { cache.assign((size_t)1 << CacheBits, CacheEntry{1, costZero()}); }

  void coverRecursive(u128 rest, unsigned used, Cost partial, int singles, bool track) {
    if (!rest) {
      int available = I.largeCount - __builtin_popcount(used);
      if (singles > available) return;
      Cost c = partial;
      int taken = 0;
      for (int k = 0; k < I.largeCount && taken < singles; k++) {
        int j = I.largeByCost[k];
        if (!(used >> j & 1)) {
          c = addCost(c, I.largeWeight[j]);
          taken++;
        }
      }
      if (compareCost(c, lcBest) < 0) {
        lcBest = c;
        if (track) {
          bestLength = pathLength;
          for (int k = 0; k < pathLength; k++) {
            bestPrime[k] = pathPrime[k];
            bestElement[k] = pathElement[k];
          }
        }
      }
      return;
    }
    int remaining = popcount128(rest);
    int needed = singles + (remaining + 1) / 2;
    if (__builtin_popcount(used) + needed > I.largeCount) return;
    if (compareCost(addCost(partial, I.cheapestLarge[needed]), lcBest) >= 0) return;
    int x = lowestBit(rest);
    u128 others = rest & (rest - 1);
    for (int j = 0; j < I.largeCount; j++) {
      if (used >> j & 1) continue;
      int y = x + I.large[j];
      if (y > I.N || !((others >> y) & 1)) continue;
      if (track) {
        pathPrime[pathLength] = j;
        pathElement[pathLength] = x;
        pathLength++;
      }
      coverRecursive(others & ~bit(y), used | (1u << j), addCost(partial, I.largeWeight[j]), singles, track);
      if (track) pathLength--;
    }
    if (track) {
      pathPrime[pathLength] = -1;
      pathElement[pathLength] = x;
      pathLength++;
    }
    coverRecursive(others, used, partial, singles + 1, track);
    if (track) pathLength--;
  }

  Cost largeCover(u128 X) {
    if (!X) return costZero();
    if (popcount128(X) > 2 * I.largeCount) return costInfinite();
    u64 h = (u64)X * 0x9E3779B97F4A7C15ULL ^ (u64)(X >> 64) * 0xC2B2AE3D27D4EB4FULL;
    h ^= h >> 29;
    CacheEntry& e = cache[h & (cache.size() - 1)];
    if (e.key == X) return e.value;
    lcBest = costInfinite();
    coverRecursive(X, 0, costZero(), 0, false);
    e.key = X;
    e.value = lcBest;
    return lcBest;
  }

  void largeAssignment(u128 X, std::vector<std::pair<int, int>>& out) {
    if (!X) return;
    lcBest = costInfinite();
    pathLength = 0;
    bestLength = 0;
    coverRecursive(X, 0, costZero(), 0, true);
    if (isInfinite(lcBest)) {
      fprintf(stderr, "internal error: no large assignment\n");
      exit(3);
    }
    unsigned used = 0;
    std::vector<int> singles;
    for (int k = 0; k < bestLength; k++) {
      if (bestPrime[k] >= 0) {
        out.push_back({I.large[bestPrime[k]], bestElement[k] % I.large[bestPrime[k]]});
        used |= 1u << bestPrime[k];
      } else {
        singles.push_back(bestElement[k]);
      }
    }
    size_t taken = 0;
    for (int k = 0; k < I.largeCount && taken < singles.size(); k++) {
      int j = I.largeByCost[k];
      if (used >> j & 1) continue;
      out.push_back({I.large[j], singles[taken] % I.large[j]});
      used |= 1u << j;
      taken++;
    }
  }

  void setAffordable() {
    if (betaInfinite) {
      affordable = I.largeCount;
      return;
    }
    int k = 0;
    while (k < I.largeCount && compareCost(I.cheapestLarge[k + 1], beta) < 0) k++;
    affordable = k;
  }

  bool largeOK(u128 X) {
    if (!X) return true;
    Cost c = largeCover(X);
    if (isInfinite(c)) return false;
    if (betaInfinite) return true;
    return compareCost(c, beta) < 0;
  }

  bool roomForOneMore(u128 X) const { return popcount128(X) + 1 <= affordable; }

  int matchOwner[MaxN + 2];

  bool augment(int x, u128 Y, u128& visited) {
    u128 candidates = (I.largeOffsets << x) & Y & ~visited;
    while (candidates) {
      int y = lowestBit(candidates);
      candidates &= candidates - 1;
      visited |= bit(y);
      if (matchOwner[y] < 0 || augment(matchOwner[y], Y, visited)) {
        matchOwner[y] = x;
        return true;
      }
    }
    return false;
  }

  int maximumPairs(u128 lowSide, u128 Y, int cap) {
    for (u128 t = Y; t; t &= t - 1) matchOwner[lowestBit(t)] = -1;
    int matched = 0;
    for (u128 t = lowSide; t && matched < cap; t &= t - 1) {
      u128 visited = 0;
      if (augment(lowestBit(t), Y, visited)) matched++;
    }
    return matched;
  }

  int largeCapacity(u128 Y) {
    if (affordable == 0) return 0;
    int collisions = 0;
    u128 lowSide = 0, highSide = 0;
    for (int j = 0; j < I.largeCount; j++) {
      int p = I.large[j];
      u128 t = Y & (Y >> p);
      if (t) {
        collisions++;
        lowSide |= t;
        highSide |= t << p;
      }
    }
    int pairs = std::min(std::min(affordable, collisions), std::min(popcount128(lowSide), popcount128(highSide)));
    if (pairs > 0) pairs = maximumPairs(lowSide, Y, pairs);
    return affordable + pairs;
  }

  void refreshBeta(bool force) {
    u64 v = G.version.load(std::memory_order_acquire);
    if (!force && v == seenVersion) return;
    Cost u;
    bool have;
    {
      std::lock_guard<std::mutex> guard(G.bestLock);
      seenVersion = G.version.load();
      have = G.haveU;
      u = G.U;
    }
    if (!have) return;
    if (compareCost(u, floor) <= 0) {
      stop = true;
      restricted = true;
      return;
    }
    Cost nb = subtractCost(u, Ks);
    if (betaInfinite || compareCost(nb, beta) < 0) {
      beta = nb;
      betaInfinite = false;
      setAffordable();
      if (compareCost(beta, I.totalLarge) <= 0) restricted = true;
    }
  }

  void record(const Node& s) {
    std::vector<std::pair<int, int>> classes;
    for (int i = 0; i < I.smallCount; i++)
      if (s.assigned[i] >= 0) classes.push_back({I.small[i], s.assigned[i]});
    largeAssignment(s.X, classes);
    if (!coversInterval(I, classes, nullptr)) {
      fprintf(stderr, "internal error: recorded witness does not cover\n");
      exit(3);
    }
    Witness w = minimalWitness(I, classes);
    if (!coversInterval(I, w.classes, nullptr)) {
      fprintf(stderr, "internal error: reduced witness does not cover\n");
      exit(3);
    }
    found = true;
    G.offer(w, sourceLabel);
    refreshBeta(true);
  }

  void leaf(const Node& s) {
    Cost c = largeCover(s.X);
    if (isInfinite(c)) return;
    if (!betaInfinite && compareCost(c, beta) >= 0) return;
    record(s);
  }

  void assign(Node& s, int i, int a) const {
    s.R &= ~I.cls[i][a];
    s.un &= ~(1u << i);
    s.assigned[i] = (signed char)a;
  }

  bool selfSymmetric(int i, int a) const {
    int p = I.small[i];
    return a == ((center - a) % p + p) % p;
  }

  bool canonical(int i, int a) const {
    int p = I.small[i];
    return a <= ((center - a) % p + p) % p;
  }

  void donate() {
    for (int d = 0; d < frameDepth; d++) {
      Frame& f = frames[d];
      int remaining = f.count - f.index - 1 + (f.xPending ? 1 : 0);
      if (remaining <= 0) continue;
      std::vector<Task> out;
      Node base = *f.node;
      if (f.elementBranch) {
        int n = f.element;
        {
          int i = f.options[f.index];
          base.allowed[i] &= ~(1ULL << I.residueOf[i][n]);
        }
        for (int j = f.index + 1; j < f.count; j++) {
          int i = f.options[j];
          int a = I.residueOf[i][n];
          Task t;
          t.kind = 1;
          t.job = job;
          t.node = base;
          assign(t.node, i, a);
          t.node.symmetric = false;
          out.push_back(t);
          base.allowed[i] &= ~(1ULL << a);
        }
        if (f.xPending) {
          Task t;
          t.kind = 1;
          t.job = job;
          t.node = base;
          t.node.R &= ~bit(n);
          t.node.X |= bit(n);
          t.node.symmetric = false;
          out.push_back(t);
        }
      } else {
        int i = f.prime;
        for (int j = f.index + 1; j < f.count; j++) {
          int a = f.options[j];
          Task t;
          t.kind = 1;
          t.job = job;
          t.node = base;
          assign(t.node, i, a);
          t.node.symmetric = f.symmetricParent && selfSymmetric(i, a);
          out.push_back(t);
        }
      }
      f.count = f.index + 1;
      f.xPending = false;
      job->pending.fetch_add((int)out.size());
      G.stats.donations.fetch_add(out.size(), std::memory_order_relaxed);
      G.pushMany(out);
      return;
    }
  }

  void periodic() {
    nextCheck = nodes + 1024;
    if (limit && nodes >= limit) {
      aborted = true;
      stop = true;
      return;
    }
    refreshBeta(false);
    if (!stop && G.hungry()) donate();
  }

  void symmetricBranch(Node& s, int depth) {
    for (;;) {
      if (!s.un) {
        s.symmetric = false;
        dfs(s, depth);
        return;
      }
      int i = __builtin_ctz(s.un);
      Frame& f = frames[depth];
      f.node = &s;
      f.elementBranch = false;
      f.symmetricParent = true;
      f.prime = i;
      f.count = 0;
      f.index = 0;
      f.xPending = false;
      for (int a = 0; a < I.small[i]; a++)
        if (canonical(i, a) && (I.cls[i][a] & s.R) && (s.allowed[i] >> a & 1)) f.options[f.count++] = (unsigned char)a;
      if (f.count == 0) {
        s.un &= ~(1u << i);
        continue;
      }
      for (f.index = 0; f.index < f.count && !stop; f.index++) {
        int a = f.options[f.index];
        Node c = s;
        assign(c, i, a);
        c.symmetric = selfSymmetric(i, a);
        frameDepth = depth + 1;
        dfs(c, depth + 1);
      }
      return;
    }
  }

  void dfs(Node s, int depth) {
    if (stop) return;
    if (++nodes >= nextCheck) {
      periodic();
      if (stop) return;
    }
    if (depth >= MaxDepth - 1) {
      fprintf(stderr, "depth overflow\n");
      exit(3);
    }
    if (s.symmetric) {
      symmetricBranch(s, depth);
      return;
    }
    for (;;) {
      if (!s.R) {
        leaf(s);
        return;
      }
      u128 cover[MaxSmall];
      int useCount[MaxSmall], best[MaxSmall];
      unsigned char hits[MaxSmall][64];
      int sumBest = 0;
      for (uint32_t t = s.un; t; t &= t - 1) {
        int i = __builtin_ctz(t);
        int m = 0;
        u64 keep = 0;
        for (u64 a2 = s.allowed[i]; a2; a2 &= a2 - 1) {
          int a = __builtin_ctzll(a2);
          int c = popcount128(I.cls[i][a] & s.R);
          hits[i][a] = (unsigned char)c;
          if (c) {
            keep |= 1ULL << a;
            if (c > m) m = c;
          }
        }
        if (!m) {
          s.un &= ~(1u << i);
          continue;
        }
        s.allowed[i] = keep;
        best[i] = m;
        sumBest += m;
      }
      int need = popcount128(s.R) + popcount128(s.X);
      int slack = sumBest + largeCapacity(s.R | s.X) - need;
      if (slack < 0) return;
      int forced = -1, forcedResidue = -1;
      u128 coverAll = 0;
      for (uint32_t t = s.un; t; t &= t - 1) {
        int i = __builtin_ctz(t);
        int threshold = best[i] - slack;
        u64 keep = 0;
        u128 cv = 0;
        int u = 0, last = -1;
        for (u64 a2 = s.allowed[i]; a2; a2 &= a2 - 1) {
          int a = __builtin_ctzll(a2);
          if (hits[i][a] >= threshold) {
            keep |= 1ULL << a;
            cv |= I.cls[i][a];
            u++;
            last = a;
          }
        }
        s.allowed[i] = keep;
        if (u == 1 && forced < 0) {
          forced = i;
          forcedResidue = last;
        }
        cover[i] = cv & s.R;
        useCount[i] = u;
        coverAll |= cover[i];
      }
      if (forced >= 0) {
        assign(s, forced, forcedResidue);
        continue;
      }
      u128 lone = s.R & ~coverAll;
      if (lone) {
        s.X |= lone;
        s.R &= ~lone;
        if (!largeOK(s.X)) return;
        continue;
      }
      u128 b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0;
      int bestPrimeIndex = -1, bestUse = 1 << 30;
      for (uint32_t t = s.un; t; t &= t - 1) {
        int i = __builtin_ctz(t);
        u128 c = cover[i], x;
        x = b0 & c;
        b0 ^= c;
        c = x;
        x = b1 & c;
        b1 ^= c;
        c = x;
        x = b2 & c;
        b2 ^= c;
        c = x;
        x = b3 & c;
        b3 ^= c;
        c = x;
        b4 ^= c;
        if (useCount[i] < bestUse) {
          bestUse = useCount[i];
          bestPrimeIndex = i;
        }
      }
      u128 single = s.R & b0 & ~(b1 | b2 | b3 | b4);
      if (single && !roomForOneMore(s.X)) {
        int forcedPrime = -1, forcedA = -1;
        for (u128 t = single; t; t &= t - 1) {
          int n = lowestBit(t);
          if (largeOK(s.X | bit(n))) continue;
          for (uint32_t q = s.un; q; q &= q - 1) {
            int i = __builtin_ctz(q);
            if ((cover[i] >> n) & 1) {
              forcedPrime = i;
              forcedA = I.residueOf[i][n];
              break;
            }
          }
          break;
        }
        if (forcedPrime >= 0) {
          assign(s, forcedPrime, forcedA);
          continue;
        }
      }
      u128 minimal = s.R;
      int v = 0;
      u128 z;
      z = minimal & ~b4;
      if (z) minimal = z; else v |= 16;
      z = minimal & ~b3;
      if (z) minimal = z; else v |= 8;
      z = minimal & ~b2;
      if (z) minimal = z; else v |= 4;
      z = minimal & ~b1;
      if (z) minimal = z; else v |= 2;
      z = minimal & ~b0;
      if (z) minimal = z; else v |= 1;
      Frame& f = frames[depth];
      f.node = &s;
      f.symmetricParent = false;
      f.index = 0;
      if (bestUse <= v + 1) {
        int i = bestPrimeIndex;
        f.elementBranch = false;
        f.prime = i;
        f.xPending = false;
        int counts[64];
        int na = 0;
        for (u64 a2 = s.allowed[i]; a2; a2 &= a2 - 1) {
          int a = __builtin_ctzll(a2);
          int c = hits[i][a];
          int k = na++;
          while (k > 0 && counts[k - 1] < c) {
            counts[k] = counts[k - 1];
            f.options[k] = f.options[k - 1];
            k--;
          }
          counts[k] = c;
          f.options[k] = (unsigned char)a;
        }
        f.count = na;
        for (f.index = 0; f.index < f.count && !stop; f.index++) {
          Node c = s;
          assign(c, i, f.options[f.index]);
          frameDepth = depth + 1;
          dfs(c, depth + 1);
        }
        return;
      }
      int n = lowestBit(minimal);
      f.elementBranch = true;
      f.element = n;
      int counts[MaxSmall];
      int no = 0;
      for (uint32_t t = s.un; t; t &= t - 1) {
        int i = __builtin_ctz(t);
        if (!((cover[i] >> n) & 1)) continue;
        int c = hits[i][I.residueOf[i][n]];
        int k = no++;
        while (k > 0 && counts[k - 1] < c) {
          counts[k] = counts[k - 1];
          f.options[k] = f.options[k - 1];
          k--;
        }
        counts[k] = c;
        f.options[k] = (unsigned char)i;
      }
      f.count = no;
      f.xPending = true;
      for (f.index = 0; f.index < f.count && !stop; f.index++) {
        int i = f.options[f.index];
        int a = I.residueOf[i][n];
        Node c = s;
        assign(c, i, a);
        frameDepth = depth + 1;
        dfs(c, depth + 1);
        s.allowed[i] &= ~(1ULL << a);
      }
      if (stop || !f.xPending) return;
      f.xPending = false;
      f.count = f.index;
      s.R &= ~bit(n);
      s.X |= bit(n);
      if (!largeOK(s.X)) return;
      frameDepth = depth;
      dfs(s, depth);
      return;
    }
  }

  void begin(Job* j, u64 nodeLimit) {
    job = j;
    Ks = j->Ks;
    floor = j->floor;
    center = j->center;
    limit = nodeLimit;
    nodes = 0;
    nextCheck = 1024;
    found = stop = aborted = false;
    betaInfinite = true;
    restricted = false;
    seenVersion = ~0ULL;
    refreshBeta(true);
    setAffordable();
    if (!stop && !betaInfinite && compareCost(beta, I.totalLarge) <= 0) restricted = true;
    frameDepth = 0;
  }

  void runNode(Job* j, const Node& start, u64 nodeLimit) {
    begin(j, nodeLimit);
    if (stop) return;
    if (!largeOK(start.X)) return;
    dfs(start, 0);
  }
};

static Node rootNode(const Instance& I, uint32_t smask, int& center) {
  Node r;
  r.R = I.full;
  r.X = 0;
  r.un = smask;
  r.symmetric = true;
  for (int i = 0; i < MaxSmall; i++) {
    r.assigned[i] = -1;
    r.allowed[i] = 0;
  }
  for (int i = 0; i < I.smallCount; i++) r.allowed[i] = (1ULL << I.small[i]) - 1;
  center = I.N + 1;
  if (I.smallCount > 0 && I.small[0] == 2 && (smask & 1u)) {
    r.R &= ~I.cls[0][1];
    r.un &= ~1u;
    r.assigned[0] = 1;
    center = 2 * (I.N / 2) + 2;
  }
  return r;
}

struct Engine {
  const Instance& I;
  Shared& G;
  int threads;
  bool debugJobs = getenv("MU_DEBUG") != nullptr;

  Engine(const Instance& inst, Shared& g, int t) : I(inst), G(g), threads(t) {}

  Cost smallCost(uint32_t smask) const {
    Cost k = costZero();
    for (int i = 0; i < I.smallCount; i++)
      if (smask >> i & 1) k = addCost(k, I.smallWeight[i]);
    return k;
  }

  int capacityOf(uint32_t smask) const {
    int c = 2 * I.largeCount;
    for (int i = 0; i < I.smallCount; i++)
      if (smask >> i & 1) c += I.capacity[i];
    return c;
  }

  void pushChildren(uint32_t E, int next) {
    std::vector<Task> children;
    for (int q = next; q < I.smallCount; q++) {
      Task t;
      t.kind = 0;
      t.E = E | (1u << q);
      t.next = q + 1;
      children.push_back(t);
    }
    G.pushMany(children);
  }

  void resolve(Job* j) {
    bool refutedNow = !j->found.load() && !j->restricted.load();
    if (debugJobs) {
      std::string omitted;
      for (int i = 0; i < I.smallCount; i++)
        if (j->E >> i & 1) omitted += std::to_string(I.small[i]) + ",";
      fprintf(stderr, "job %s %s nodes=%llu\n", omitted.c_str(), refutedNow ? "refuted" : (j->found.load() ? "found" : "bounded"),
              (unsigned long long)j->nodes.load());
    }
    MapEntry& m = G.currentMap[j->smask];
    if (refutedNow) {
      storeState(m, Refuted);
      G.stats.refuted.fetch_add(1, std::memory_order_relaxed);
    } else {
      Cost u;
      bool have = G.readU(u);
      m.bound = have ? maxCost(u, j->floor) : j->floor;
      storeState(m, Bounded);
      if (!j->priority) pushChildren(j->E, j->next);
    }
    delete j;
  }

  void runSubtask(Searcher& S, Job* j, const Node& start) {
    S.sourceLabel = "phase2";
    S.runNode(j, start, 0);
    G.stats.innerNodes.fetch_add(S.nodes, std::memory_order_relaxed);
    j->nodes.fetch_add(S.nodes, std::memory_order_relaxed);
    if (S.found) j->found.store(true);
    if (S.restricted || S.aborted) j->restricted.store(true);
    if (j->pending.fetch_sub(1) == 1) resolve(j);
  }

  void processOuter(Searcher& S, uint32_t E, int next, bool priority) {
    if (!priority) G.stats.outerNodes.fetch_add(1, std::memory_order_relaxed);
    uint32_t all = (I.smallCount ? ((1u << I.smallCount) - 1) : 0);
    uint32_t smask = all & ~E;
    MapEntry& m = G.currentMap[smask];
    if (loadState(m) == Refuted) {
      if (!priority) G.stats.refutedEarlier.fetch_add(1, std::memory_order_relaxed);
      return;
    }
    for (uint32_t t = E; t; t &= t - 1)
      if (loadState(G.currentMap[smask | (1u << __builtin_ctz(t))]) == Refuted) {
        storeState(m, Refuted);
        G.stats.refutedViaSuperset.fetch_add(1, std::memory_order_relaxed);
        return;
      }
    if (loadState(m) == Unknown && capacityOf(smask) < I.N) {
      storeState(m, Refuted);
      G.stats.capacityPruned.fetch_add(1, std::memory_order_relaxed);
      return;
    }
    Cost Ks = smallCost(smask);
    Cost lower = Ks;
    bool fromEarlier = false, fromPrevious = false;
    if (loadState(m) == Bounded && compareCost(m.bound, lower) > 0) {
      lower = m.bound;
      fromEarlier = true;
    }
    if (G.havePrevious) {
      const MapEntry& p = G.previousMap[smask & G.previousMask];
      if (p.state == Refuted) {
        storeState(m, Refuted);
        G.stats.reuseRefuted.fetch_add(1, std::memory_order_relaxed);
        return;
      }
      if (p.state == Bounded && compareCost(p.bound, lower) > 0) {
        lower = p.bound;
        fromPrevious = true;
        fromEarlier = false;
      }
    }
    Cost u;
    bool have = G.readU(u);
    if (have && compareCost(lower, u) >= 0) {
      m.bound = lower;
      storeState(m, Bounded);
      if (priority) return;
      if (fromPrevious)
        G.stats.reuseSkipped.fetch_add(1, std::memory_order_relaxed);
      else if (fromEarlier)
        G.stats.searchedEarlier.fetch_add(1, std::memory_order_relaxed);
      else
        G.stats.skippedByBound.fetch_add(1, std::memory_order_relaxed);
      pushChildren(E, next);
      return;
    }
    G.stats.searched.fetch_add(1, std::memory_order_relaxed);
    Job* j = new Job;
    j->E = E;
    j->next = next;
    j->smask = smask;
    j->Ks = Ks;
    j->floor = lower;
    j->priority = priority;
    Node root = rootNode(I, smask, j->center);
    j->pending.store(1);
    runSubtask(S, j, root);
  }

  void worker() {
    Searcher S(I, G);
    for (;;) {
      Task t;
      {
        std::unique_lock<std::mutex> lk(G.queueLock);
        while (G.queue.empty() && !G.finished) {
          G.waiting.fetch_add(1);
          G.queueSignal.wait(lk);
          G.waiting.fetch_sub(1);
        }
        if (G.queue.empty()) return;
        t = G.queue.back();
        G.queue.pop_back();
        G.queued.fetch_sub(1, std::memory_order_relaxed);
        G.active++;
      }
      if (t.kind == 1)
        runSubtask(S, t.job, t.node);
      else
        processOuter(S, t.E, t.next, t.kind == 2);
      {
        std::lock_guard<std::mutex> lk(G.queueLock);
        G.active--;
        if (G.queue.empty() && G.active == 0) {
          G.finished = true;
          G.queueSignal.notify_all();
        }
      }
    }
  }

  void runPool(std::vector<Task> initial) {
    G.queue.clear();
    G.queued.store(0);
    G.finished = false;
    G.active = 0;
    G.donationEnabled = true;
    G.pushMany(initial);
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; t++) pool.emplace_back([this] { worker(); });
    for (auto& t : pool) t.join();
    G.donationEnabled = false;
  }

  void setBound(bool useCap, const Cost& cap) {
    std::lock_guard<std::mutex> guard(G.bestLock);
    if (useCap) {
      G.U = cap;
      G.haveU = true;
    } else {
      G.haveU = false;
      if (!G.best.classes.empty()) {
        G.U = G.best.cost;
        G.haveU = true;
      }
      if (G.haveGiven && (!G.haveU || compareCost(G.given, G.U) < 0)) {
        G.U = G.given;
        G.haveU = true;
      }
    }
    G.version.fetch_add(1);
  }

  bool capBelowBest(const Cost& cap) {
    std::lock_guard<std::mutex> guard(G.bestLock);
    if (!G.best.classes.empty() && compareCost(cap, G.best.cost) >= 0) return false;
    if (G.haveGiven && compareCost(cap, G.given) >= 0) return false;
    return true;
  }

  bool witnessMeetsBound() {
    std::lock_guard<std::mutex> guard(G.bestLock);
    return !G.best.classes.empty() && compareCost(G.best.cost, G.U) == 0;
  }

  void phase2(const std::vector<uint32_t>& priorityList, const std::vector<uint32_t>& probeList, const std::vector<Cost>& caps) {
    G.currentMap.assign((size_t)1 << I.smallCount, MapEntry{});
    for (const Cost& cap : caps) {
      if (!capBelowBest(cap)) break;
      setBound(true, cap);
      G.stats.probePasses.fetch_add(1, std::memory_order_relaxed);
      runTasks(probeList, false);
      if (witnessMeetsBound()) break;
      G.stats.lastFailedCap = cap;
      G.stats.haveFailedCap = true;
    }
    setBound(false, costZero());
    G.stats.passes.fetch_add(1, std::memory_order_relaxed);
    runTasks(priorityList, true);
  }

  void runTasks(const std::vector<uint32_t>& priorityList, bool withTree) {
    std::vector<Task> first;
    std::vector<uint32_t> seen;
    for (uint32_t E : priorityList) {
      if (std::find(seen.begin(), seen.end(), E) != seen.end()) continue;
      seen.push_back(E);
      Task t;
      t.kind = 2;
      t.E = E;
      t.next = 0;
      first.push_back(t);
    }
    if (!first.empty()) runPool(first);
    if (!withTree) return;
    Task root;
    root.kind = 0;
    root.E = 0;
    root.next = 0;
    runPool({root});
  }

  bool limitedSearch(Searcher& S, uint32_t E, u64 nodeLimit) {
    uint32_t all = (I.smallCount ? ((1u << I.smallCount) - 1) : 0);
    uint32_t smask = all & ~E;
    if (capacityOf(smask) < I.N) return false;
    Job j;
    j.E = E;
    j.smask = smask;
    j.Ks = smallCost(smask);
    j.floor = j.Ks;
    if (G.havePrevious) {
      const MapEntry& p = G.previousMap[smask & G.previousMask];
      if (p.state == Refuted) return false;
      if (p.state == Bounded) j.floor = maxCost(j.floor, p.bound);
    }
    Node root = rootNode(I, smask, j.center);
    S.sourceLabel = "phase1";
    S.runNode(&j, root, nodeLimit);
    G.stats.phase1Searches.fetch_add(1, std::memory_order_relaxed);
    G.stats.phase1Nodes.fetch_add(S.nodes, std::memory_order_relaxed);
    return S.found;
  }

  void parallelLimited(const std::vector<uint32_t>& candidates, u64 nodeLimit, std::vector<char>* foundFlags) {
    std::atomic<size_t> nextIndex{0};
    if (foundFlags) foundFlags->assign(candidates.size(), 0);
    auto body = [&]() {
      Searcher S(I, G);
      for (;;) {
        size_t k = nextIndex.fetch_add(1);
        if (k >= candidates.size()) return;
        bool f = limitedSearch(S, candidates[k], nodeLimit);
        if (foundFlags) (*foundFlags)[k] = f;
      }
    };
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; t++) pool.emplace_back(body);
    for (auto& t : pool) t.join();
  }

  uint32_t omittedSmallOf(const Witness& w) const {
    uint32_t all = (I.smallCount ? ((1u << I.smallCount) - 1) : 0);
    uint32_t E = all;
    for (auto& c : w.classes)
      for (int i = 0; i < I.smallCount; i++)
        if (I.small[i] == c.first) E &= ~(1u << i);
    return E;
  }

  void phase1(u64 nodeLimit, const std::vector<uint32_t>& extra) {
    std::vector<uint32_t> candidates = extra;
    candidates.push_back(0);
    if (I.smallCount >= 1) candidates.push_back(1u);
    if (I.smallCount >= 2) candidates.push_back(2u);
    for (int q = 1; q < I.smallCount; q++) candidates.push_back(1u | (1u << q));
    parallelLimited(candidates, nodeLimit, nullptr);
    for (int round = 0; round < 3; round++) {
      Witness w;
      {
        std::lock_guard<std::mutex> guard(G.bestLock);
        if (!G.haveU) return;
        w = G.best;
      }
      uint32_t E = omittedSmallOf(w);
      std::vector<uint32_t> more;
      for (int q = 0; q < I.smallCount; q++)
        if (!(E >> q & 1)) more.push_back(E | (1u << q));
      if (more.empty()) return;
      Cost before;
      G.readU(before);
      parallelLimited(more, nodeLimit, nullptr);
      Cost after;
      G.readU(after);
      if (compareCost(after, before) >= 0) return;
    }
  }
};

static std::string fractionString(const Instance& I, const Cost& k, std::string* decimal) {
  mpz_t num, den, g;
  mpz_inits(num, den, g, NULL);
  costToMpz(num, k);
  mpz_set(den, I.M);
  mpz_gcd(g, num, den);
  mpz_divexact(num, num, g);
  mpz_divexact(den, den, g);
  char* a = mpz_get_str(NULL, 10, num);
  char* b = mpz_get_str(NULL, 10, den);
  std::string r = std::string(a) + "/" + b;
  if (decimal) {
    mpz_t t, d2;
    mpz_inits(t, d2, NULL);
    mpz_ui_pow_ui(t, 10, 12);
    mpz_mul(t, t, num);
    mpz_mul_ui(t, t, 2);
    mpz_add(t, t, den);
    mpz_mul_ui(d2, den, 2);
    mpz_fdiv_q(t, t, d2);
    char* c = mpz_get_str(NULL, 10, t);
    std::string s(c);
    while (s.size() < 13) s = "0" + s;
    *decimal = s.substr(0, s.size() - 12) + "." + s.substr(s.size() - 12);
    free(c);
    mpz_clears(t, d2, NULL);
  }
  free(a);
  free(b);
  mpz_clears(num, den, g, NULL);
  return r;
}

static bool parseRational(const char* text, mpq_t q) {
  std::string s(text);
  size_t dot = s.find('.');
  if (dot != std::string::npos) {
    std::string integerPart = s.substr(0, dot), fractionPart = s.substr(dot + 1);
    std::string fs = integerPart + fractionPart + "/1" + std::string(fractionPart.size(), '0');
    if (mpq_set_str(q, fs.c_str(), 10) != 0) return false;
  } else if (mpq_set_str(q, s.c_str(), 10) != 0) {
    return false;
  }
  mpq_canonicalize(q);
  return mpq_sgn(q) > 0;
}

static std::vector<Cost> capSchedule(const Instance& I, const char* text) {
  std::vector<Cost> caps;
  if (!text) return caps;
  std::string list(text);
  size_t pos = 0;
  mpq_t value;
  mpq_init(value);
  mpz_t t;
  mpz_init(t);
  while (pos < list.size()) {
    size_t comma = list.find(',', pos);
    std::string item = list.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
    if (!parseRational(item.c_str(), value) || mpq_cmp_ui(value, 4, 1) > 0) {
      fprintf(stderr, "bad --caps\n");
      exit(2);
    }
    mpz_mul(t, mpq_numref(value), I.M);
    mpz_cdiv_q(t, t, mpq_denref(value));
    Cost c;
    mpzToCost(c, t);
    caps.push_back(c);
    if (comma == std::string::npos) break;
    pos = comma + 1;
  }
  mpz_clear(t);
  mpq_clear(value);
  return caps;
}

static bool parseUpper(const Instance& I, const char* text, Cost& out) {
  mpq_t q;
  mpq_init(q);
  std::string s(text);
  size_t dot = s.find('.');
  if (dot != std::string::npos) {
    std::string integerPart = s.substr(0, dot), fractionPart = s.substr(dot + 1);
    std::string fs = integerPart + fractionPart + "/1" + std::string(fractionPart.size(), '0');
    if (mpq_set_str(q, fs.c_str(), 10) != 0) return false;
  } else if (mpq_set_str(q, s.c_str(), 10) != 0) {
    return false;
  }
  mpq_canonicalize(q);
  if (mpq_sgn(q) < 0) return false;
  mpz_t t, cap;
  mpz_inits(t, cap, NULL);
  mpz_mul(t, mpq_numref(q), I.M);
  mpz_fdiv_q(t, t, mpq_denref(q));
  mpz_add_ui(t, t, 1);
  mpz_mul_ui(cap, I.M, 64);
  if (mpz_cmp(t, cap) > 0) mpz_set(t, cap);
  mpzToCost(out, t);
  mpz_clears(t, cap, NULL);
  mpq_clear(q);
  return true;
}

static bool parseClasses(const char* text, std::vector<std::pair<int, int>>& out) {
  std::string s(text);
  size_t pos = 0;
  while (pos < s.size()) {
    size_t comma = s.find(',', pos);
    std::string item = s.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
    size_t colon = item.find(':');
    if (colon == std::string::npos) return false;
    out.push_back({atoi(item.substr(0, colon).c_str()), atoi(item.substr(colon + 1).c_str())});
    if (comma == std::string::npos) break;
    pos = comma + 1;
  }
  return true;
}

static bool seedFromWitness(const Instance& I, Shared& G, const std::vector<std::pair<int, int>>& seed) {
  for (auto& c : seed)
    if (c.first > I.N || !isPrime(c.first) || c.second < 0) return false;
  bool exact = false;
  for (int shift = 0; shift <= 1; shift++) {
    std::vector<std::pair<int, int>> classes;
    for (auto& c : seed) classes.push_back({c.first, (c.second + shift) % c.first});
    u128 uncovered;
    if (coversInterval(I, classes, &uncovered)) {
      G.offer(minimalWitness(I, classes), shift ? "seed-shifted" : "seed");
      exact = true;
      continue;
    }
    if (popcount128(uncovered) != 1) continue;
    int n = lowestBit(uncovered);
    for (int k = I.primeCount - 1; k >= 0; k--) {
      int p = I.primes[k];
      bool used = false;
      for (auto& c : classes)
        if (c.first == p) used = true;
      if (used) continue;
      std::vector<std::pair<int, int>> extended = classes;
      extended.push_back({p, n % p});
      if (coversInterval(I, extended, nullptr)) G.offer(minimalWitness(I, extended), shift ? "seed-shifted-extended" : "seed-extended");
      break;
    }
  }
  return exact;
}

static bool loadPreviousMap(const Instance& I, Shared& G, const char* path) {
  FILE* f = fopen(path, "r");
  if (!f) return false;
  int prevN = 0, prevSmall = 0;
  if (fscanf(f, "%d %d", &prevN, &prevSmall) != 2) {
    fclose(f);
    return false;
  }
  bool ok = prevN == I.N - 1 && !isPrime(I.N) && prevSmall <= I.smallCount;
  for (int i = 0; i < prevSmall && ok; i++) {
    int p;
    if (fscanf(f, "%d", &p) != 1 || p != I.small[i]) ok = false;
  }
  char mtext[200];
  if (ok && fscanf(f, "%199s", mtext) == 1) {
    char* mine = mpz_get_str(NULL, 16, I.M);
    if (strcmp(mine, mtext) != 0) ok = false;
    free(mine);
  } else {
    ok = false;
  }
  if (!ok) {
    fclose(f);
    return false;
  }
  G.previousMap.assign((size_t)1 << prevSmall, MapEntry{});
  G.previousMask = prevSmall ? ((1u << prevSmall) - 1) : 0;
  unsigned smask;
  int state;
  char hex[64];
  while (fscanf(f, "%u %d %63s", &smask, &state, hex) == 3) {
    if (smask > G.previousMask || (state != Bounded && state != Refuted)) {
      fclose(f);
      return false;
    }
    MapEntry e;
    e.state = (unsigned char)state;
    if (!hexToCost(hex, e.bound)) {
      fclose(f);
      return false;
    }
    G.previousMap[smask] = e;
  }
  fclose(f);
  G.havePrevious = true;
  return true;
}

static void saveMap(const Instance& I, Shared& G, const char* path) {
  std::string temporary = std::string(path) + ".tmp";
  FILE* f = fopen(temporary.c_str(), "w");
  if (!f) {
    fprintf(stderr, "cannot write %s\n", path);
    exit(2);
  }
  fprintf(f, "%d %d", I.N, I.smallCount);
  for (int i = 0; i < I.smallCount; i++) fprintf(f, " %d", I.small[i]);
  char* mine = mpz_get_str(NULL, 16, I.M);
  fprintf(f, " %s\n", mine);
  free(mine);
  for (size_t s = 0; s < G.currentMap.size(); s++) {
    const MapEntry& e = G.currentMap[s];
    if (e.state == Unknown) continue;
    fprintf(f, "%zu %d %s\n", s, (int)e.state, costToHex(e.state == Refuted ? costInfinite() : e.bound).c_str());
  }
  fclose(f);
  if (rename(temporary.c_str(), path) != 0) {
    fprintf(stderr, "cannot rename %s\n", path);
    exit(2);
  }
}

int main(int argc, char** argv) {
  int N = -1, threads = 8;
  const char* upper = nullptr;
  const char* seed = nullptr;
  const char* loadPath = nullptr;
  const char* savePath = nullptr;
  bool usePhase1 = true;
  const char* onlyOmitted = nullptr;
  const char* capList = nullptr;
  u64 phase1Limit = 200000;
  if (const char* e = getenv("THREADS")) threads = atoi(e);
  for (int k = 1; k < argc; k++) {
    std::string a = argv[k];
    if (a == "--N" && k + 1 < argc)
      N = atoi(argv[++k]);
    else if (a == "--threads" && k + 1 < argc)
      threads = atoi(argv[++k]);
    else if (a == "--upper" && k + 1 < argc)
      upper = argv[++k];
    else if (a == "--seed" && k + 1 < argc)
      seed = argv[++k];
    else if (a == "--load-map" && k + 1 < argc)
      loadPath = argv[++k];
    else if (a == "--save-map" && k + 1 < argc)
      savePath = argv[++k];
    else if (a == "--caps" && k + 1 < argc)
      capList = argv[++k];
    else if (a == "--only" && k + 1 < argc)
      onlyOmitted = argv[++k];
    else if (a == "--no-phase1")
      usePhase1 = false;
    else if (a == "--phase1-limit" && k + 1 < argc)
      phase1Limit = strtoull(argv[++k], nullptr, 10);
    else {
      fprintf(stderr,
              "usage: %s --N n [--threads T] [--upper U] [--seed p:a,p:a,...] [--load-map file] [--save-map file] "
              "[--no-phase1] [--phase1-limit nodes] [--caps c1,c2,...] [--only p,q,...]\n",
              argv[0]);
      return 2;
    }
  }
  if (N < 2 || N > MaxN) {
    fprintf(stderr, "need 2 <= N <= %d\n", MaxN);
    return 2;
  }
  if (threads < 1) threads = 1;
  auto t0 = std::chrono::steady_clock::now();
  double c0 = cpuSeconds();
  Instance I;
  I.build(N);
  Shared G;
  Engine engine(I, G, threads);
  std::string u0Fraction = "none", u0Decimal = "none", u0Source = "none";
  if (onlyOmitted) {
    uint32_t E = 0;
    std::string list(onlyOmitted);
    size_t pos = 0;
    while (pos < list.size()) {
      size_t comma = list.find(',', pos);
      int p = atoi(list.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos).c_str());
      for (int i = 0; i < I.smallCount; i++)
        if (I.small[i] == p) E |= 1u << i;
      if (comma == std::string::npos) break;
      pos = comma + 1;
    }
    if (upper) {
      Cost given;
      if (!parseUpper(I, upper, given)) return 2;
      G.haveU = true;
      G.U = given;
    }
    G.currentMap.assign((size_t)1 << I.smallCount, MapEntry{});
    Task t;
    t.kind = 2;
    t.E = E;
    engine.runPool({t});
    uint32_t smask = ((1u << I.smallCount) - 1) & ~E;
    double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    printf("{\"N\":%d,\"only\":\"%s\",\"state\":%d,\"found\":%s,\"inner_nodes\":%llu,\"wall_s\":%.3f,\"cpu_s\":%.3f}\n", N, onlyOmitted,
           (int)G.currentMap[smask].state, G.best.classes.empty() ? "false" : "true", (unsigned long long)G.stats.innerNodes.load(), wall,
           cpuSeconds() - c0);
    return 0;
  }
  bool reused = false;
  if (loadPath) reused = loadPreviousMap(I, G, loadPath);
  if (upper) {
    Cost given;
    if (!parseUpper(I, upper, given)) {
      fprintf(stderr, "bad --upper\n");
      return 2;
    }
    G.haveGiven = true;
    G.given = given;
    G.haveU = true;
    G.U = given;
    u0Source = "given";
  }
  std::vector<uint32_t> extra;
  {
    bool seedExact = false;
    if (seed) {
      std::vector<std::pair<int, int>> classes;
      if (!parseClasses(seed, classes)) {
        fprintf(stderr, "bad --seed\n");
        return 2;
      }
      if (!upper) seedExact = seedFromWitness(I, G, classes);
      uint32_t all = (I.smallCount ? ((1u << I.smallCount) - 1) : 0);
      uint32_t E = all;
      for (auto& c : classes)
        for (int i = 0; i < I.smallCount; i++)
          if (I.small[i] == c.first) E &= ~(1u << i);
      extra.push_back(E);
    }
    if (usePhase1 && !upper && !(seedExact && !isPrime(N))) engine.phase1(phase1Limit, extra);
    if (G.haveU && !upper) {
      std::string d;
      u0Fraction = fractionString(I, G.U, &d);
      u0Decimal = d;
      u0Source = G.bestSource;
    }
  }
  std::vector<uint32_t> priorityList = extra;
  if (!G.best.classes.empty()) priorityList.push_back(engine.omittedSmallOf(G.best));
  if (I.smallCount > 0 && I.small[0] == 2)
    for (int q = 1; q < I.smallCount; q++) priorityList.push_back(1u | (1u << q));
  std::vector<uint32_t> probeList = priorityList;
  {
    std::vector<uint32_t> centers = extra;
    if (!G.best.classes.empty()) centers.push_back(engine.omittedSmallOf(G.best));
    for (uint32_t E : centers)
      for (int q = 0; q < I.smallCount; q++) {
        probeList.push_back(E ^ (1u << q));
        for (int r = 0; r < I.smallCount; r++)
          if ((E >> q & 1) && !(E >> r & 1)) probeList.push_back((E & ~(1u << q)) | (1u << r));
      }
    if (I.smallCount > 0 && I.small[0] == 2)
      for (int q = 1; q < I.smallCount; q++)
        for (int r = q + 1; r < I.smallCount; r++) probeList.push_back(1u | (1u << q) | (1u << r));
  }
  auto t1 = std::chrono::steady_clock::now();
  engine.phase2(priorityList, probeList, capSchedule(I, capList));
  auto t2 = std::chrono::steady_clock::now();
  if (savePath) saveMap(I, G, savePath);
  double wall = std::chrono::duration<double>(t2 - t0).count();
  double wallPhase1 = std::chrono::duration<double>(t1 - t0).count();
  double cpu = cpuSeconds() - c0;
  printf("{\"N\":%d", N);
  if (upper) printf(",\"upper_given\":\"%s\"", upper);
  if (!G.best.classes.empty()) {
    if (!coversInterval(I, G.best.classes, nullptr)) {
      fprintf(stderr, "internal error: final witness does not cover\n");
      return 3;
    }
    std::string d;
    std::string fr = fractionString(I, G.best.cost, &d);
    printf(",\"status\":\"optimal\",\"mu\":\"%s\",\"mu_decimal\":\"%s\"", fr.c_str(), d.c_str());
    printf(",\"P\":[");
    for (size_t k = 0; k < G.best.classes.size(); k++) printf("%s%d", k ? "," : "", G.best.classes[k].first);
    printf("],\"omitted\":[");
    bool first = true;
    for (int i = 0; i < I.primeCount; i++) {
      bool used = false;
      for (auto& c : G.best.classes)
        if (c.first == I.primes[i]) used = true;
      if (!used) {
        printf("%s%d", first ? "" : ",", I.primes[i]);
        first = false;
      }
    }
    printf("],\"residues\":[");
    for (size_t k = 0; k < G.best.classes.size(); k++)
      printf("%s[%d,%d]", k ? "," : "", G.best.classes[k].first, G.best.classes[k].second);
    printf("],\"found_by\":\"%s\"", G.bestSource.c_str());
  } else if (upper) {
    printf(",\"status\":\"none_at_or_below_upper\"");
  } else {
    printf(",\"status\":\"no_covering\",\"mu\":\"infinite\"");
  }
  printf(",\"U0\":\"%s\",\"U0_decimal\":\"%s\",\"U0_source\":\"%s\"", u0Fraction.c_str(), u0Decimal.c_str(), u0Source.c_str());
  printf(",\"reused_previous\":%s", reused ? "true" : "false");
  Stats& st = G.stats;
  printf(",\"phase1_searches\":%llu,\"phase1_nodes\":%llu", (unsigned long long)st.phase1Searches.load(),
         (unsigned long long)st.phase1Nodes.load());
  printf(",\"outer_nodes\":%llu,\"sets_checked\":%llu,\"skipped_by_bound\":%llu,\"skipped_by_reuse\":%llu",
         (unsigned long long)st.outerNodes.load(), (unsigned long long)st.searched.load(),
         (unsigned long long)st.skippedByBound.load(), (unsigned long long)st.reuseSkipped.load());
  printf(",\"refuted\":%llu,\"refuted_by_reuse\":%llu,\"capacity_pruned\":%llu", (unsigned long long)st.refuted.load(),
         (unsigned long long)st.reuseRefuted.load(), (unsigned long long)st.capacityPruned.load());
  printf(",\"inner_nodes\":%llu,\"donations\":%llu", (unsigned long long)st.innerNodes.load(),
         (unsigned long long)st.donations.load());
  printf(",\"tree_hits_refuted_earlier\":%llu,\"tree_hits_searched_earlier\":%llu", (unsigned long long)st.refutedEarlier.load(),
         (unsigned long long)st.searchedEarlier.load());
  printf(",\"probe_passes\":%llu,\"refuted_via_superset\":%llu", (unsigned long long)st.probePasses.load(),
         (unsigned long long)st.refutedViaSuperset.load());
  if (st.haveFailedCap) {
    std::string d;
    fractionString(I, st.lastFailedCap, &d);
    printf(",\"last_failed_probe_cap\":\"%s\"", d.c_str());
  }
  printf(",\"threads\":%d,\"wall_s\":%.3f,\"phase1_wall_s\":%.3f,\"cpu_s\":%.3f}\n", threads, wall, wallPhase1, cpu);
  fflush(stdout);
  return 0;
}
