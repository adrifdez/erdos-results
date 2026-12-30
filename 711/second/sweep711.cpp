#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using u64 = unsigned long long;
using u128 = unsigned __int128;

namespace {

constexpr int kMaxModulus = 60;
constexpr int kMaxLength = 127;
constexpr int kMaxModules = 64;
constexpr int kMaxLevels = 20;

int n_ = 0;
int t_ = 0;
u128 fullMask = 0;
u128 progression[kMaxModulus + 1][kMaxModulus + 1];

inline u128 bitAt(int i) { return static_cast<u128>(1) << i; }

inline int lowestBit(u128 x) {
  const u64 low = static_cast<u64>(x);
  if (low) return __builtin_ctzll(low);
  return 64 + __builtin_ctzll(static_cast<u64>(x >> 64));
}

inline int bitCount(u128 x) {
  return __builtin_popcountll(static_cast<u64>(x)) + __builtin_popcountll(static_cast<u64>(x >> 64));
}

[[noreturn]] void fail(const char* message) {
  fprintf(stderr, "FATAL %s\n", message);
  fflush(stdout);
  exit(3);
}

bool isPrime(int x) {
  if (x < 2) return false;
  for (int d = 2; d * d <= x; d++)
    if (x % d == 0) return false;
  return true;
}

u64 gcdU64(u64 a, u64 b) {
  while (b) {
    const u64 r = a % b;
    a = b;
    b = r;
  }
  return a;
}

u64 inverseModulo(u64 value, u64 modulus) {
  long long oldR = static_cast<long long>(value % modulus), r = static_cast<long long>(modulus);
  long long oldS = 1, s = 0;
  while (r) {
    const long long q = oldR / r;
    long long tmp = oldR - q * r;
    oldR = r;
    r = tmp;
    tmp = oldS - q * s;
    oldS = s;
    s = tmp;
  }
  if (oldR != 1) fail("no modular inverse");
  long long result = oldS % static_cast<long long>(modulus);
  if (result < 0) result += static_cast<long long>(modulus);
  return static_cast<u64>(result);
}

std::vector<int> removalOrder;
bool removedModulus[kMaxModulus + 1];
u64 coreModulus = 1;
std::vector<int> branchPrimes;
int branchCount = 0;
u64 period = 1;
u128 coreWeight = 0;
u128 branchWeight[kMaxLevels];

int moduleCount = 0;
int moduleValue[kMaxModules];
int moduleCofactor[kMaxModules];
std::vector<int> coreModules;
std::vector<int> levelModules[kMaxLevels];
std::vector<int> placedBefore[kMaxLevels + 1];
int leafModule = -1;
u128 masks[kMaxModules];

int brokenMode = 0;
bool verifyMode = false;
bool genericMode = false;

int addModule(int value, int cofactor) {
  moduleValue[moduleCount] = value;
  moduleCofactor[moduleCount] = cofactor;
  return moduleCount++;
}

void setup(int n, int t) {
  if (n < 2 || n > kMaxModulus) fail("n out of range");
  if (t < 1 || t > kMaxLength) fail("t out of range");
  n_ = n;
  t_ = t;
  fullMask = bitAt(t) - 1;
  for (int k = 1; k <= kMaxModulus; k++)
    for (int o = 0; o < k; o++) {
      u128 mask = 0;
      for (int y = o; y < t; y += k) mask |= bitAt(y);
      progression[k][o] = mask;
    }
  for (int p : {2, 3, 5, 7}) {
    if (p > n) continue;
    int power = p;
    while (power * p <= n) power *= p;
    coreModulus *= static_cast<u64>(power);
  }
  int remaining = n;
  for (int k = 1; k <= n; k++) {
    if (t / k < remaining || coreModulus % static_cast<u64>(k) != 0) break;
    removedModulus[k] = true;
    removalOrder.push_back(k);
    remaining--;
  }
  for (int p = 11; p <= n; p++)
    if (isPrime(p)) {
      if (p * p <= n) fail("branch prime square not above n");
      branchPrimes.push_back(p);
    }
  branchCount = static_cast<int>(branchPrimes.size());
  if (branchCount > kMaxLevels) fail("too many branch primes");
  period = coreModulus;
  for (int p : branchPrimes) period *= static_cast<u64>(p);
  u64 lcmCheck = 1;
  for (int k = 1; k <= n; k++) lcmCheck = lcmCheck / gcdU64(lcmCheck, static_cast<u64>(k)) * static_cast<u64>(k);
  if (lcmCheck != period) fail("period differs from lcm(1..n)");
  {
    const u64 rest = period / coreModulus;
    coreWeight = static_cast<u128>(rest) * inverseModulo(rest % coreModulus, coreModulus) % period;
  }
  for (int i = 0; i < branchCount; i++) {
    const u64 p = static_cast<u64>(branchPrimes[i]);
    const u64 rest = period / p;
    branchWeight[i] = static_cast<u128>(rest) * inverseModulo(rest % p, p) % period;
  }
  for (int k = n; k >= 1; k--)
    if (!removedModulus[k] && coreModulus % static_cast<u64>(k) == 0) coreModules.push_back(addModule(k, 1));
  for (int i = 0; i < branchCount; i++) {
    const int p = branchPrimes[i];
    const bool isLeafLevel = (i == branchCount - 1);
    for (int j = n / p; j >= 1; j--) {
      const int k = j * p;
      if (removedModulus[k]) continue;
      if (coreModulus % static_cast<u64>(j) != 0) fail("cofactor outside core");
      if (brokenMode == 1 && j >= 2 && !isLeafLevel) continue;
      levelModules[i].push_back(addModule(k, j));
    }
  }
  if (moduleCount > kMaxModules) fail("too many modules");
  if (branchCount > 0) {
    if (levelModules[branchCount - 1].size() != 1) fail("leaf level must hold exactly one modulus");
    leafModule = levelModules[branchCount - 1][0];
  }
  placedBefore[0] = coreModules;
  for (int i = 0; i < branchCount; i++) {
    placedBefore[i + 1] = placedBefore[i];
    for (int m : levelModules[i]) placedBefore[i + 1].push_back(m);
  }
  if (brokenMode != 1) {
    int accounted = static_cast<int>(removalOrder.size()) + moduleCount;
    if (accounted != n) fail("moduli not partitioned");
  }
}

struct State {
  u128 used;
  int8_t positionOf[kMaxModules];
  int8_t holderOf[kMaxLength + 1];
};

bool augment(State& s, int m, u128& visited) {
  u128 candidates = masks[m] & ~visited;
  const u128 freeOnes = candidates & ~s.used;
  if (freeOnes) {
    const int y = lowestBit(freeOnes);
    s.positionOf[m] = static_cast<int8_t>(y);
    s.holderOf[y] = static_cast<int8_t>(m);
    s.used |= bitAt(y);
    return true;
  }
  visited |= candidates;
  while (candidates) {
    const int y = lowestBit(candidates);
    candidates &= candidates - 1;
    if (augment(s, s.holderOf[y], visited)) {
      s.positionOf[m] = static_cast<int8_t>(y);
      s.holderOf[y] = static_cast<int8_t>(m);
      return true;
    }
  }
  return false;
}

u128 nonEssential(const int8_t* positionOf, u128 used, const std::vector<int>& placed) {
  u128 reach = fullMask & ~used;
  bool grew = true;
  while (grew) {
    grew = false;
    for (int m : placed) {
      const u128 own = bitAt(positionOf[m]);
      if (!(reach & own) && (masks[m] & reach)) {
        reach |= own;
        grew = true;
      }
    }
  }
  return reach;
}

int leafPrime() { return branchPrimes[branchCount - 1]; }

int leafFoldCount = 0;
int leafFoldShift[kMaxLength + 1];
u64 leafLowMask = 0;

void prepareLeafFolds() {
  if (branchCount == 0) return;
  const int p = leafPrime();
  leafFoldCount = 0;
  for (int shift = 0; shift < t_; shift += p) leafFoldShift[leafFoldCount++] = shift;
  leafLowMask = (p >= 64) ? ~0ULL : ((1ULL << p) - 1);
}

inline u64 leafMisses(u128 reach) {
  u128 hit = reach;
  for (int i = 1; i < leafFoldCount; i++) hit |= reach >> leafFoldShift[i];
  return ~static_cast<u64>(hit) & leafLowMask;
}

struct Tally {
  u64 deficient = 0;
  u64 verified = 0;
  u64 lemmaChecks = 0;
  u64 cap = 5000000;
  bool truncated = false;
  std::vector<u64> starts;
};

Tally tally;
int offsets[kMaxLevels];
u64 currentCore = 0;
u128 cofactorMask[kMaxModulus + 1];

u64 windowStart() {
  u128 a = coreWeight * static_cast<u128>(currentCore);
  for (int i = 0; i < branchCount; i++) {
    const int p = branchPrimes[i];
    const int residue = (p - offsets[i]) % p;
    a += branchWeight[i] * static_cast<u128>(residue);
  }
  return static_cast<u64>(a % period);
}

void recordDeficient() {
  tally.deficient++;
  if (tally.starts.size() < tally.cap)
    tally.starts.push_back(windowStart());
  else
    tally.truncated = true;
}

void recordSubtree(int level) {
  if (level == branchCount) {
    recordDeficient();
    return;
  }
  for (int u = 0; u < branchPrimes[level]; u++) {
    offsets[level] = u;
    recordSubtree(level + 1);
  }
}

void verifyFullState(const State& s) {
  const u64 a = windowStart();
  int at[kMaxModulus + 1];
  for (int k = 0; k <= n_; k++) at[k] = -1;
  for (int m = 0; m < moduleCount; m++) at[moduleValue[m]] = s.positionOf[m];
  u128 occupied = s.used;
  for (auto it = removalOrder.rbegin(); it != removalOrder.rend(); ++it) {
    const int k = *it;
    const int first = static_cast<int>((static_cast<u64>(k) - a % static_cast<u64>(k)) % static_cast<u64>(k));
    const u128 options = progression[k][first] & ~occupied;
    if (!options) fail("removed modulus found no free multiple");
    const int y = lowestBit(options);
    occupied |= bitAt(y);
    at[k] = y;
  }
  u128 seen = 0;
  for (int k = 1; k <= n_; k++) {
    const int y = at[k];
    if (y < 0 || y >= t_) fail("representative outside window");
    if (seen & bitAt(y)) fail("representatives not distinct");
    seen |= bitAt(y);
    if ((a + static_cast<u64>(y)) % static_cast<u64>(k) != 0) fail("representative not a multiple");
  }
  tally.verified++;
}

void finishLeaf(const State& s) {
  const int level = branchCount - 1;
  const int p = leafPrime();
  const u128 reach = (brokenMode == 2) ? (fullMask & ~s.used) : nonEssential(s.positionOf, s.used, placedBefore[level]);
  const u64 misses = leafMisses(reach);
  u64 rest = misses;
  while (rest) {
    offsets[level] = __builtin_ctzll(rest);
    rest &= rest - 1;
    recordDeficient();
  }
  if (!verifyMode) return;
  for (int u = 0; u < p; u++) {
    offsets[level] = u;
    State w = s;
    masks[leafModule] = progression[p][u];
    u128 visited = 0;
    const bool matched = augment(w, leafModule, visited);
    tally.lemmaChecks++;
    if ((misses >> u) & 1) {
      if (matched && brokenMode != 2) fail("reachability rule disagrees with augmenting path");
      continue;
    }
    if (!matched) fail("reachability rule claimed good but no augmenting path");
    verifyFullState(w);
  }
}

u128 lossAt[kMaxLength + 1];
u64 lossStamp[kMaxLength + 1];
u64 lossGeneration = 0;

void finishPenultimate(int level, const State& s) {
  const int q = branchPrimes[level];
  const int qModule = levelModules[level][0];
  const u128 freeSet = fullMask & ~s.used;
  u128 oneStep = freeSet;
  lossGeneration++;
  for (int m : placedBefore[level]) {
    const u128 options = masks[m] & freeSet;
    if (!options) continue;
    const u128 own = bitAt(s.positionOf[m]);
    oneStep |= own;
    if (!(options & (options - 1))) {
      const int f = lowestBit(options);
      if (lossStamp[f] != lossGeneration) {
        lossStamp[f] = lossGeneration;
        lossAt[f] = 0;
      }
      lossAt[f] |= own;
    }
  }
  const std::vector<int>& placedWithQ = placedBefore[level + 1];
  const int leafLevel = level + 1;
  for (int u = 0; u < q; u++) {
    offsets[level] = u;
    const u128 qMask = progression[q][u];
    masks[qModule] = qMask;
    const u128 qFree = qMask & freeSet;
    u64 misses;
    if (qFree) {
      int chosen = -1;
      u128 chosenLoss = 0;
      int bestLoss = kMaxModules + 1;
      u128 options = qFree;
      while (options) {
        const int f = lowestBit(options);
        options &= options - 1;
        const u128 loss = (lossStamp[f] == lossGeneration) ? lossAt[f] : 0;
        if (!loss) {
          chosen = f;
          chosenLoss = 0;
          break;
        }
        const int lossSize = bitCount(loss);
        if (lossSize < bestLoss) {
          bestLoss = lossSize;
          chosen = f;
          chosenLoss = loss;
        }
      }
      const u128 chosenBit = bitAt(chosen);
      u128 reach = oneStep & ~chosenLoss & ~chosenBit;
      if (qFree & ~chosenBit) reach |= chosenBit;
      misses = leafMisses(reach);
      if (misses) {
        int8_t positionOf[kMaxModules];
        memcpy(positionOf, s.positionOf, sizeof(positionOf));
        positionOf[qModule] = static_cast<int8_t>(chosen);
        reach = nonEssential(positionOf, s.used | chosenBit, placedWithQ);
        misses = leafMisses(reach);
      }
    } else {
      State child = s;
      u128 visited = 0;
      if (!augment(child, qModule, visited)) {
        recordSubtree(leafLevel);
        continue;
      }
      misses = leafMisses(nonEssential(child.positionOf, child.used, placedWithQ));
    }
    while (misses) {
      offsets[leafLevel] = __builtin_ctzll(misses);
      misses &= misses - 1;
      recordDeficient();
    }
  }
}

void descend(int level, const State& s) {
  if (level == branchCount - 1) {
    finishLeaf(s);
    return;
  }
  const bool fastPath = !genericMode && !verifyMode && brokenMode == 0 && level == branchCount - 2 &&
                        levelModules[level].size() == 1;
  if (fastPath) {
    finishPenultimate(level, s);
    return;
  }
  const int p = branchPrimes[level];
  for (int u = 0; u < p; u++) {
    offsets[level] = u;
    State child = s;
    bool fits = true;
    for (int m : levelModules[level]) {
      masks[m] = progression[p][u] & cofactorMask[moduleCofactor[m]];
      u128 visited = 0;
      if (!augment(child, m, visited)) {
        fits = false;
        break;
      }
    }
    if (!fits) {
      recordSubtree(level + 1);
      continue;
    }
    descend(level + 1, child);
  }
}

int firstOffset(u64 residue, int k) {
  return static_cast<int>((static_cast<u64>(k) - residue % static_cast<u64>(k)) % static_cast<u64>(k));
}

void processCore(u64 c) {
  currentCore = c;
  for (int j = 1; j <= n_; j++) cofactorMask[j] = progression[j][firstOffset(c, j)];
  State s;
  s.used = 0;
  memset(s.positionOf, -1, sizeof(s.positionOf));
  memset(s.holderOf, -1, sizeof(s.holderOf));
  for (int m : coreModules) {
    masks[m] = progression[moduleValue[m]][firstOffset(c, moduleValue[m])];
    u128 visited = 0;
    if (!augment(s, m, visited)) {
      recordSubtree(0);
      return;
    }
  }
  if (branchCount == 0) {
    if (verifyMode) verifyFullState(s);
    return;
  }
  descend(0, s);
}

struct FreshOutcome {
  bool good = false;
  int deficiency = 0;
  std::vector<int> representative;
  std::vector<int> konig;
  u128 konigPositions = 0;
  std::vector<int> dmSet;
  std::vector<std::vector<int>> minimal;
};

struct FreshMatcher {
  int n = 0;
  int t = 0;
  u128 multiples[kMaxModulus + 1];
  int positionOf[kMaxModulus + 1];
  int ownerOf[kMaxLength + 1];
  bool seen[kMaxLength + 1];

  bool tryAssign(int k) {
    for (int y = 0; y < t; y++) {
      if (!((multiples[k] >> y) & 1) || seen[y]) continue;
      seen[y] = true;
      if (ownerOf[y] < 0 || tryAssign(ownerOf[y])) {
        ownerOf[y] = k;
        positionOf[k] = y;
        return true;
      }
    }
    return false;
  }

  std::vector<int> alternatingReach(const std::vector<int>& roots, u128& positionsOut) {
    std::vector<int> queue(roots);
    bool inSet[kMaxModulus + 1] = {};
    for (int k : roots) inSet[k] = true;
    u128 positions = 0;
    for (size_t head = 0; head < queue.size(); head++) {
      const int k = queue[head];
      for (int y = 0; y < t; y++) {
        if (!((multiples[k] >> y) & 1) || ((positions >> y) & 1)) continue;
        positions |= bitAt(y);
        const int owner = ownerOf[y];
        if (owner < 0) fail("fresh matcher left an augmenting path");
        if (!inSet[owner]) {
          inSet[owner] = true;
          queue.push_back(owner);
        }
      }
    }
    std::sort(queue.begin(), queue.end());
    positionsOut = positions;
    return queue;
  }
};

FreshOutcome freshDecide(u64 a, int n, int t) {
  FreshMatcher fm;
  fm.n = n;
  fm.t = t;
  for (int k = 1; k <= n; k++) {
    const int first = firstOffset(a, k);
    u128 mask = 0;
    for (int y = first; y < t; y += k) mask |= bitAt(y);
    fm.multiples[k] = mask;
    fm.positionOf[k] = -1;
  }
  for (int y = 0; y <= kMaxLength; y++) fm.ownerOf[y] = -1;
  std::vector<int> unmatched;
  for (int k = 1; k <= n; k++) {
    memset(fm.seen, 0, sizeof(fm.seen));
    if (!fm.tryAssign(k)) unmatched.push_back(k);
  }
  FreshOutcome out;
  if (unmatched.empty()) {
    out.good = true;
    out.representative.assign(fm.positionOf + 1, fm.positionOf + n + 1);
    return out;
  }
  out.deficiency = static_cast<int>(unmatched.size());
  out.konig = fm.alternatingReach({unmatched[0]}, out.konigPositions);
  if (bitCount(out.konigPositions) + 1 != static_cast<int>(out.konig.size())) fail("konig set is not tight");
  u128 dmPositions = 0;
  out.dmSet = fm.alternatingReach(unmatched, dmPositions);
  const int d = static_cast<int>(out.dmSet.size());
  if (d <= 16) {
    const unsigned subsets = 1u << d;
    std::vector<unsigned char> containsObstacle(subsets, 0);
    for (unsigned mask = 1; mask < subsets; mask++) {
      u128 positions = 0;
      for (int i = 0; i < d; i++)
        if ((mask >> i) & 1) positions |= fm.multiples[out.dmSet[i]];
      const bool obstacle = bitCount(positions) < __builtin_popcount(mask);
      bool below = false;
      for (int i = 0; i < d && !below; i++)
        if ((mask >> i) & 1) below = containsObstacle[mask & ~(1u << i)];
      containsObstacle[mask] = obstacle || below;
      if (obstacle && !below) {
        std::vector<int> set;
        for (int i = 0; i < d; i++)
          if ((mask >> i) & 1) set.push_back(out.dmSet[i]);
        out.minimal.push_back(set);
      }
    }
    std::sort(out.minimal.begin(), out.minimal.end());
  }
  return out;
}

std::string joinDots(const std::vector<int>& values) {
  std::string text;
  for (size_t i = 0; i < values.size(); i++) {
    if (i) text += '.';
    text += std::to_string(values[i]);
  }
  return text;
}

std::string positionsText(u128 positions) {
  std::vector<int> list;
  while (positions) {
    list.push_back(lowestBit(positions));
    positions &= positions - 1;
  }
  return joinDots(list);
}

void printDeficientLine(u64 a, const FreshOutcome& outcome) {
  std::string minimalText;
  for (size_t i = 0; i < outcome.minimal.size(); i++) {
    if (i) minimalText += '|';
    minimalText += joinDots(outcome.minimal[i]);
  }
  if (minimalText.empty()) minimalText = "-";
  printf("D %llu S=%s P=%s min=%s dm=%s def=%d\n", a, joinDots(outcome.konig).c_str(),
         positionsText(outcome.konigPositions).c_str(), minimalText.c_str(), joinDots(outcome.dmSet).c_str(),
         outcome.deficiency);
}

void printGoodLine(u64 a, const FreshOutcome& outcome) {
  printf("G %llu", a);
  for (int y : outcome.representative) printf(" %llu", a + static_cast<u64>(y));
  printf("\n");
}

int runSweep(int pieces, int piece) {
  if (pieces < 1 || piece < 0 || piece >= pieces) fail("bad piece index");
  const auto begin = std::chrono::steady_clock::now();
  const u64 coreLow = coreModulus * static_cast<u64>(piece) / static_cast<u64>(pieces);
  const u64 coreHigh = coreModulus * static_cast<u64>(piece + 1) / static_cast<u64>(pieces);
  printf("# sweep711 n=%d t=%d pieces=%d piece=%d core_modulus=%llu period=%llu verify=%d broken=%d generic=%d\n", n_,
         t_, pieces, piece, coreModulus, period, verifyMode ? 1 : 0, brokenMode, genericMode ? 1 : 0);
  for (u64 c = coreLow; c < coreHigh; c++) processCore(c);
  std::sort(tally.starts.begin(), tally.starts.end());
  u64 confirmed = 0;
  u64 disagreements = 0;
  for (u64 a : tally.starts) {
    const FreshOutcome outcome = freshDecide(a, n_, t_);
    if (outcome.good) {
      disagreements++;
      printf("X %llu fresh_check_found_system\n", a);
      continue;
    }
    confirmed++;
    printDeficientLine(a, outcome);
  }
  const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
  const u64 windows = (coreHigh - coreLow) * (period / coreModulus);
  printf(
      "S n=%d t=%d pieces=%d piece=%d core_low=%llu core_high=%llu windows=%llu deficient=%llu confirmed=%llu "
      "disagreements=%llu listed=%zu truncated=%d verified=%llu lemma_checks=%llu seconds=%.3f\n",
      n_, t_, pieces, piece, coreLow, coreHigh, windows, tally.deficient, confirmed, disagreements,
      tally.starts.size(), tally.truncated ? 1 : 0, tally.verified, tally.lemmaChecks, seconds);
  if (verifyMode && tally.verified + tally.deficient != windows) fail("verified plus deficient differs from windows");
  if (disagreements && brokenMode == 0) return 4;
  if (tally.truncated) return 5;
  return 0;
}

int runCheck(int argc, char** argv, int first) {
  std::vector<u64> starts;
  for (int i = first; i < argc; i++)
    if (argv[i][0] != '-') starts.push_back(strtoull(argv[i], nullptr, 10));
  if (starts.empty()) {
    unsigned long long value;
    while (scanf("%llu", &value) == 1) starts.push_back(value);
  }
  for (u64 a : starts) {
    const FreshOutcome outcome = freshDecide(a, n_, t_);
    if (outcome.good)
      printGoodLine(a, outcome);
    else
      printDeficientLine(a, outcome);
  }
  return 0;
}

void usage() {
  fprintf(stderr,
          "usage: sweep711 sweep N T PIECES PIECE [--verify] [--generic] [--broken=K] [--cap=X]\n"
          "       sweep711 check N T [A ...]\n"
          "       sweep711 info N T\n");
  exit(2);
}

}

int main(int argc, char** argv) {
  if (argc < 4) usage();
  const std::string mode = argv[1];
  const int n = atoi(argv[2]);
  const int t = atoi(argv[3]);
  u64 cap = 5000000;
  for (int i = 4; i < argc; i++) {
    const std::string arg = argv[i];
    if (arg == "--verify") verifyMode = true;
    if (arg == "--generic") genericMode = true;
    if (arg.rfind("--broken=", 0) == 0) brokenMode = atoi(arg.c_str() + 9);
    if (arg.rfind("--cap=", 0) == 0) cap = strtoull(arg.c_str() + 6, nullptr, 10);
  }
  setup(n, t);
  prepareLeafFolds();
  tally.cap = cap;
  if (mode == "sweep") {
    if (argc < 6) usage();
    return runSweep(atoi(argv[4]), atoi(argv[5]));
  }
  if (mode == "check") return runCheck(argc, argv, 4);
  if (mode == "info") {
    printf("n=%d t=%d period=%llu core_modulus=%llu removed=", n_, t_, period, coreModulus);
    for (int k : removalOrder) printf("%d,", k);
    printf(" branch=");
    for (int p : branchPrimes) printf("%d,", p);
    printf(" modules=%d\n", moduleCount);
    return 0;
  }
  usage();
}
