#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <mutex>
#include <numeric>
#include <string>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <immintrin.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

using u64 = std::uint64_t;
using u128 = unsigned __int128;

constexpr int kMaxModulus = 32;
constexpr int kSlotCount = 128;
constexpr int kMaxLength = 126;
constexpr int kDefaultPieces = 1080;

[[noreturn]] void fail(const std::string& message) {
  std::fprintf(stderr, "error: %s\n", message.c_str());
  std::fflush(stderr);
  std::exit(2);
}

u64 lcmUpTo(int n) {
  u64 value = 1;
  for (u64 k = 2; k <= static_cast<u64>(n); ++k) value = value / std::gcd(value, k) * k;
  return value;
}

inline u128 bitAt(int index) { return static_cast<u128>(1) << index; }

double cpuSeconds() {
  timespec now{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now);
  return static_cast<double>(now.tv_sec) + static_cast<double>(now.tv_nsec) * 1e-9;
}

double wallSeconds() {
  using Clock = std::chrono::steady_clock;
  return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
}

std::string joinInts(const std::vector<int>& values) {
  std::string text;
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i) text += ',';
    text += std::to_string(values[i]);
  }
  return text.empty() ? "-" : text;
}

std::string joinU64(const std::vector<u64>& values) {
  std::string text;
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i) text += ',';
    text += std::to_string(values[i]);
  }
  return text.empty() ? "-" : text;
}

struct WindowVerdict {
  bool good = false;
  int deficiency = 0;
  std::vector<u64> system;
  std::vector<int> obstacle;
  std::vector<int> obstacleOffsets;
};

class PlainMatcher {
 public:
  PlainMatcher(int n, int t, u64 a)
      : n_(n), t_(t), a_(a), options_(n + 1), placeOf_(n + 1, -1), holder_(t, 0), visited_(t, 0) {
    for (int k = 1; k <= n; ++k) {
      const int first = static_cast<int>((k - a % static_cast<u64>(k)) % static_cast<u64>(k));
      for (int offset = first; offset < t; offset += k) options_[k].push_back(offset);
    }
  }

  WindowVerdict solve() {
    for (int k = 1; k <= n_; ++k) {
      std::fill(visited_.begin(), visited_.end(), 0);
      place(k);
    }
    WindowVerdict verdict;
    for (int k = 1; k <= n_; ++k)
      if (placeOf_[k] < 0) verdict.deficiency++;
    verdict.good = verdict.deficiency == 0;
    if (verdict.good) {
      for (int k = 1; k <= n_; ++k) verdict.system.push_back(a_ + static_cast<u64>(placeOf_[k]));
      return verdict;
    }
    collectObstacle(verdict);
    return verdict;
  }

 private:
  int n_;
  int t_;
  u64 a_;
  std::vector<std::vector<int>> options_;
  std::vector<int> placeOf_;
  std::vector<int> holder_;
  std::vector<char> visited_;

  bool place(int k) {
    for (int offset : options_[k]) {
      if (visited_[offset]) continue;
      visited_[offset] = 1;
      if (holder_[offset] == 0 || place(holder_[offset])) {
        holder_[offset] = k;
        placeOf_[k] = offset;
        return true;
      }
    }
    return false;
  }

  void collectObstacle(WindowVerdict& verdict) const {
    std::vector<char> modulusReached(n_ + 1, 0);
    std::vector<char> offsetReached(t_, 0);
    std::vector<int> queue;
    for (int k = 1; k <= n_; ++k)
      if (placeOf_[k] < 0) {
        modulusReached[k] = 1;
        queue.push_back(k);
      }
    for (std::size_t head = 0; head < queue.size(); ++head) {
      for (int offset : options_[queue[head]]) {
        if (offsetReached[offset]) continue;
        offsetReached[offset] = 1;
        const int holder = holder_[offset];
        if (holder == 0) fail("plain matcher found an augmenting path after finishing");
        if (!modulusReached[holder]) {
          modulusReached[holder] = 1;
          queue.push_back(holder);
        }
      }
    }
    for (int k = 1; k <= n_; ++k)
      if (modulusReached[k]) verdict.obstacle.push_back(k);
    for (int offset = 0; offset < t_; ++offset)
      if (offsetReached[offset]) verdict.obstacleOffsets.push_back(offset);
    if (verdict.obstacleOffsets.size() >= verdict.obstacle.size()) fail("obstacle is not a Hall violation");
  }
};

WindowVerdict solveWindow(int n, int t, u64 a) { return PlainMatcher(n, t, a).solve(); }

bool obstacleHolds(int n, int t, u64 a, const std::vector<int>& obstacle) {
  std::vector<char> used(t, 0);
  int positions = 0;
  for (int k : obstacle) {
    if (k < 1 || k > n) return false;
    for (int offset = 0; offset < t; ++offset)
      if ((a + static_cast<u64>(offset)) % static_cast<u64>(k) == 0 && !used[offset]) {
        used[offset] = 1;
        positions++;
      }
  }
  return positions < static_cast<int>(obstacle.size());
}

constexpr int kTopBit = kSlotCount - 1;

inline u128 lowestBitOf(u128 x) { return x & (~x + 1); }

inline int indexOfLowestBit(u128 x) {
  const u64 low = static_cast<u64>(x);
  const u64 high = static_cast<u64>(x >> 64);
  const u64 lowIsEmpty = static_cast<u64>(0) - static_cast<u64>(low == 0);
  return static_cast<int>(_tzcnt_u64(low) + (_tzcnt_u64(high) & lowIsEmpty));
}

inline int bitOfOffset(int offset) { return kTopBit - offset; }

struct Tables {
  int n;
  int t;
  u128 residueMask[kMaxModulus + 1][kMaxModulus];
  u128 leaveMask[kMaxModulus + 1];
  int leaveResidue[kMaxModulus + 1];
  std::uint8_t offsetResidue[kSlotCount][kMaxModulus + 1];

  Tables(int moduli, int length) : n(moduli), t(length) {
    std::memset(residueMask, 0, sizeof residueMask);
    std::memset(offsetResidue, 0, sizeof offsetResidue);
    for (int k = 1; k <= n; ++k)
      for (int offset = 0; offset < t; ++offset) residueMask[k][offset % k] |= bitAt(bitOfOffset(offset));
    leaveMask[0] = bitAt(kTopBit);
    leaveResidue[0] = 0;
    for (int k = 1; k <= n; ++k) {
      leaveResidue[k] = (k - 1) % k;
      leaveMask[k] = 0;
      for (int ahead = k; ahead <= t; ahead += k) leaveMask[k] |= bitAt(bitOfOffset(ahead));
    }
    for (int offset = 0; offset < kSlotCount; ++offset)
      for (int k = 1; k <= kMaxModulus; ++k) offsetResidue[offset][k] = static_cast<std::uint8_t>(offset % k);
  }
};

class Sweeper {
 public:
  Sweeper(const Tables& tables, bool greedyOnly) : tables_(tables), greedyOnly_(greedyOnly) {}

  template <bool kSelfCheck, class OnDeficient>
  u64 sweep(u64 low, u64 high, OnDeficient&& onDeficient) {
    reset(low);
    u64 deficientCount = 0;
    if (kSelfCheck) verify();
    if (freeCount_) {
      deficientCount++;
      onDeficient(low);
    }
    u128 occupied = matched_;
    int freeNow = freeCount_;
    std::uint16_t* const owner = owner_;
    const u128* const leaveMask = tables_.leaveMask;
    for (u64 a = low + 1; a < high; ++a) {
      const unsigned leavingSlot = static_cast<unsigned>(a - 1) & (kSlotCount - 1);
      const unsigned leaving = owner[leavingSlot];
      owner[leavingSlot] = 0;
      const u128 open = leaveMask[leaving] & ~occupied;
      if (__builtin_expect(open == 0, 0)) {
        occupied <<= 1;
        start_ = a;
        matched_ = occupied;
        if (!repairOne(static_cast<int>(leaving), tables_.leaveResidue[leaving]))
          freeModuli_[freeCount_++] = static_cast<int>(leaving);
        occupied = matched_;
        freeNow = freeCount_;
      } else {
        const u128 pick = lowestBitOf(open);
        occupied = (occupied | pick) << 1;
        owner[static_cast<unsigned>(a + (kTopBit - 1) - static_cast<u64>(indexOfLowestBit(pick))) &
              (kSlotCount - 1)] = static_cast<std::uint16_t>(leaving);
      }
      if (__builtin_expect(freeNow != 0, 0)) {
        start_ = a;
        matched_ = occupied;
        repairFree();
        occupied = matched_;
        freeNow = freeCount_;
        if (freeNow) {
          deficientCount++;
          onDeficient(a);
        }
      }
      if (kSelfCheck) {
        start_ = a;
        matched_ = occupied;
        verify();
      }
    }
    start_ = high - 1;
    matched_ = occupied;
    return deficientCount;
  }

 private:
  const Tables& tables_;
  bool greedyOnly_;
  u64 start_ = 0;
  u128 matched_ = 0;
  std::uint16_t owner_[kSlotCount] = {};
  int freeModuli_[kMaxModulus + 1] = {};
  int freeCount_ = 0;

  unsigned slotOfOffset(int offset) const {
    return static_cast<unsigned>(start_ + static_cast<u64>(offset)) & (kSlotCount - 1);
  }

  int residueOfFree(int k) const {
    return static_cast<int>((static_cast<u64>(k) - start_ % static_cast<u64>(k)) % static_cast<u64>(k));
  }

  void reset(u64 a) {
    start_ = a;
    matched_ = 0;
    std::memset(owner_, 0, sizeof owner_);
    freeCount_ = 0;
    for (int k = tables_.n; k >= 1; --k)
      if (!augment(k, residueOfFree(k))) freeModuli_[freeCount_++] = k;
  }

  void claim(int k, u128 pick) {
    matched_ |= pick;
    owner_[slotOfOffset(kTopBit - indexOfLowestBit(pick))] = static_cast<std::uint16_t>(k);
  }

  bool repairOne(int root, int rootResidue) {
    const u128 candidates = tables_.residueMask[root][rootResidue];
    const u128 direct = candidates & ~matched_;
    if (direct) {
      claim(root, lowestBitOf(direct));
      return true;
    }
    if (greedyOnly_) return false;
    u128 remaining = candidates;
    while (remaining) {
      const u128 candidate = lowestBitOf(remaining);
      remaining ^= candidate;
      const int offset = kTopBit - indexOfLowestBit(candidate);
      const unsigned slot = slotOfOffset(offset);
      const int holder = owner_[slot];
      const u128 alternatives = tables_.residueMask[holder][tables_.offsetResidue[offset][holder]] & ~matched_;
      if (alternatives) {
        claim(holder, lowestBitOf(alternatives));
        owner_[slot] = static_cast<std::uint16_t>(root);
        return true;
      }
    }
    return augment(root, rootResidue);
  }

  bool augment(int root, int rootResidue) {
    int queueModulus[kMaxModulus + 1];
    int queueResidue[kMaxModulus + 1];
    int queueVia[kMaxModulus + 1];
    int queueParent[kMaxModulus + 1];
    int head = 0;
    int tail = 1;
    queueModulus[0] = root;
    queueResidue[0] = rootResidue;
    queueVia[0] = -1;
    queueParent[0] = -1;
    u128 seen = 0;
    while (head < tail) {
      const int k = queueModulus[head];
      u128 reach = tables_.residueMask[k][queueResidue[head]] & ~seen;
      const u128 open = reach & ~matched_;
      if (open) {
        const u128 pick = lowestBitOf(open);
        matched_ |= pick;
        int target = kTopBit - indexOfLowestBit(pick);
        for (int node = head; node >= 0; node = queueParent[node]) {
          owner_[slotOfOffset(target)] = static_cast<std::uint16_t>(queueModulus[node]);
          target = queueVia[node];
        }
        return true;
      }
      if (greedyOnly_) return false;
      seen |= reach;
      while (reach) {
        const u128 single = lowestBitOf(reach);
        reach ^= single;
        const int offset = kTopBit - indexOfLowestBit(single);
        const int next = owner_[slotOfOffset(offset)];
        queueModulus[tail] = next;
        queueResidue[tail] = tables_.offsetResidue[offset][next];
        queueVia[tail] = offset;
        queueParent[tail] = head;
        tail++;
      }
      head++;
    }
    return false;
  }

  void repairFree() {
    int kept = 0;
    for (int i = 0; i < freeCount_; ++i) {
      const int k = freeModuli_[i];
      if (!augment(k, residueOfFree(k))) freeModuli_[kept++] = k;
    }
    freeCount_ = kept;
  }

  void verify() const {
    const int n = tables_.n;
    const int t = tables_.t;
    std::vector<int> appearances(n + 1, 0);
    for (int offset = 0; offset < kSlotCount; ++offset) {
      const bool isMatched = static_cast<bool>((matched_ >> bitOfOffset(offset)) & 1);
      const int k = owner_[slotOfOffset(offset)];
      if (offset >= t) {
        if (isMatched || k) fail("state outside the window at a=" + std::to_string(start_));
        continue;
      }
      if (isMatched != (k != 0)) fail("owner table and mask disagree at a=" + std::to_string(start_));
      if (!k) continue;
      if (k > n || (start_ + static_cast<u64>(offset)) % static_cast<u64>(k) != 0)
        fail("representative is not a multiple at a=" + std::to_string(start_));
      appearances[k]++;
    }
    for (int i = 0; i < freeCount_; ++i) appearances[freeModuli_[i]]++;
    for (int k = 1; k <= n; ++k)
      if (appearances[k] != 1) fail("modulus not represented exactly once at a=" + std::to_string(start_));
    const WindowVerdict independent = solveWindow(n, t, start_);
    if (independent.deficiency != freeCount_)
      fail("incremental matching is not maximum at a=" + std::to_string(start_));
    if (!independent.good && !obstacleHolds(n, t, start_, independent.obstacle))
      fail("independent obstacle fails at a=" + std::to_string(start_));
  }
};

struct Options {
  int pieces = kDefaultPieces;
  int threads = 1;
  bool greedyOnly = false;
  bool selfCheck = false;
  long firstPiece = 0;
  long lastPiece = -1;
};

struct PiecePlan {
  u64 period;
  u64 pieceLength;
  long pieceCount;
  u64 low(long index) const { return static_cast<u64>(index) * pieceLength; }
  u64 high(long index) const { return std::min(period, static_cast<u64>(index + 1) * pieceLength); }
};

PiecePlan planFor(int n, int pieces) {
  PiecePlan plan{};
  plan.period = lcmUpTo(n);
  const u64 requested = static_cast<u64>(std::max(1, pieces));
  plan.pieceLength = (plan.period + requested - 1) / requested;
  plan.pieceCount = static_cast<long>((plan.period + plan.pieceLength - 1) / plan.pieceLength);
  return plan;
}

u64 runRange(const Tables& tables, bool greedyOnly, bool selfCheck, u64 low, u64 high, std::vector<u64>& starts) {
  Sweeper sweeper(tables, greedyOnly);
  auto record = [&starts](u64 a) { starts.push_back(a); };
  if (selfCheck) return sweeper.sweep<true>(low, high, record);
  return sweeper.sweep<false>(low, high, record);
}

bool fileExists(const std::string& path) {
  struct stat info{};
  return stat(path.c_str(), &info) == 0;
}

void ensureDirectory(const std::string& path) {
  if (mkdir(path.c_str(), 0755) != 0 && errno != EEXIST) fail("cannot create " + path);
}

void writeFileAtomically(const std::string& path, const std::string& content) {
  const std::string temporary = path + ".tmp";
  const int descriptor = open(temporary.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (descriptor < 0) fail("cannot write " + temporary);
  std::size_t done = 0;
  while (done < content.size()) {
    const ssize_t written = write(descriptor, content.data() + done, content.size() - done);
    if (written <= 0) fail("short write on " + temporary);
    done += static_cast<std::size_t>(written);
  }
  fsync(descriptor);
  close(descriptor);
  if (rename(temporary.c_str(), path.c_str()) != 0) fail("cannot rename " + temporary);
}

std::string readFile(const std::string& path) {
  FILE* file = std::fopen(path.c_str(), "rb");
  if (!file) fail("cannot read " + path);
  std::string content;
  char buffer[1 << 16];
  std::size_t got = 0;
  while ((got = std::fread(buffer, 1, sizeof buffer, file)) > 0) content.append(buffer, got);
  std::fclose(file);
  return content;
}

std::string piecePath(const std::string& directory, long index) {
  char name[32];
  std::snprintf(name, sizeof name, "/p%05ld.txt", index);
  return directory + name;
}

std::string metaText(int n, int t, const PiecePlan& plan, const Options& options) {
  char text[512];
  std::snprintf(text, sizeof text, "n %d t %d period %" PRIu64 " pieces %ld piece_length %" PRIu64 " rule %s\n", n, t,
                plan.period, plan.pieceCount, plan.pieceLength, options.greedyOnly ? "greedy-only" : "exact");
  return text;
}

int commandSweep(int n, int t, const std::string& directory, const Options& options) {
  const PiecePlan plan = planFor(n, options.pieces);
  const Tables tables(n, t);
  ensureDirectory(directory);
  const std::string metaPath = directory + "/meta.txt";
  const std::string meta = metaText(n, t, plan, options);
  if (fileExists(metaPath)) {
    if (readFile(metaPath) != meta) fail("meta.txt in " + directory + " has other parameters");
  } else {
    writeFileAtomically(metaPath, meta);
  }
  const long last = options.lastPiece < 0 ? plan.pieceCount - 1 : std::min(options.lastPiece, plan.pieceCount - 1);
  std::atomic<long> next(options.firstPiece);
  std::mutex logLock;
  std::atomic<u64> totalCount(0);
  std::atomic<long> donePieces(0);
  std::atomic<long> skippedPieces(0);
  const std::string logPath = directory + "/progress.log";
  auto worker = [&]() {
    for (;;) {
      const long index = next.fetch_add(1);
      if (index > last) return;
      const std::string path = piecePath(directory, index);
      if (fileExists(path)) {
        skippedPieces++;
        continue;
      }
      const u64 low = plan.low(index);
      const u64 high = plan.high(index);
      std::vector<u64> starts;
      const double wallStart = wallSeconds();
      const double cpuStart = cpuSeconds();
      const u64 count = runRange(tables, options.greedyOnly, options.selfCheck, low, high, starts);
      const double cpuUsed = cpuSeconds() - cpuStart;
      const double wallUsed = wallSeconds() - wallStart;
      if (count != starts.size()) fail("count and list disagree");
      char header[256];
      std::snprintf(header, sizeof header,
                    "piece %ld lo %" PRIu64 " hi %" PRIu64 " n %d t %d count %" PRIu64 " wall %.3f cpu %.3f\n", index,
                    low, high, n, t, count, wallUsed, cpuUsed);
      std::string content = header;
      for (u64 a : starts) {
        content += std::to_string(a);
        content += '\n';
      }
      content += "end\n";
      writeFileAtomically(path, content);
      totalCount += count;
      donePieces++;
      std::lock_guard<std::mutex> guard(logLock);
      FILE* log = std::fopen(logPath.c_str(), "a");
      if (log) {
        std::fputs(header, log);
        std::fclose(log);
      }
    }
  };
  std::vector<std::thread> pool;
  const double wallStart = wallSeconds();
  for (int i = 0; i < std::max(1, options.threads); ++i) pool.emplace_back(worker);
  for (std::thread& thread : pool) thread.join();
  std::printf("sweep n %d t %d pieces_run %ld pieces_skipped %ld count_in_run %" PRIu64 " wall %.1f\n", n, t,
              donePieces.load(), skippedPieces.load(), totalCount.load(), wallSeconds() - wallStart);
  return 0;
}

int commandRange(int n, int t, u64 low, u64 high, const Options& options) {
  const Tables tables(n, t);
  std::vector<u64> starts;
  const double wallStart = wallSeconds();
  const u64 count = runRange(tables, options.greedyOnly, options.selfCheck, low, high, starts);
  std::printf("range n %d t %d lo %" PRIu64 " hi %" PRIu64 " count %" PRIu64 " wall %.3f\n", n, t, low, high, count,
              wallSeconds() - wallStart);
  for (u64 a : starts) std::printf("deficient %" PRIu64 "\n", a);
  return 0;
}

void printVerdict(int n, int t, u64 a, const WindowVerdict& verdict) {
  if (verdict.good) {
    std::printf("window n %d t %d a %" PRIu64 " good system %s\n", n, t, a, joinU64(verdict.system).c_str());
    return;
  }
  std::printf("window n %d t %d a %" PRIu64 " deficient deficiency %d obstacle %s offsets %s\n", n, t, a,
              verdict.deficiency, joinInts(verdict.obstacle).c_str(), joinInts(verdict.obstacleOffsets).c_str());
}

int commandWindow(int n, int t, u64 a) {
  const WindowVerdict verdict = solveWindow(n, t, a);
  printVerdict(n, t, a, verdict);
  const Tables tables(n, t);
  std::vector<u64> starts;
  const u64 incremental = runRange(tables, false, true, a, a + 1, starts);
  if ((incremental == 0) != verdict.good) fail("incremental and plain verdicts disagree");
  return 0;
}

std::vector<u64> readSweepStarts(const std::string& directory, int n, int t) {
  const std::string meta = readFile(directory + "/meta.txt");
  int metaN = 0;
  int metaT = 0;
  u64 period = 0;
  long pieces = 0;
  u64 pieceLength = 0;
  char rule[32] = {0};
  if (std::sscanf(meta.c_str(), "n %d t %d period %" SCNu64 " pieces %ld piece_length %" SCNu64 " rule %31s", &metaN,
                  &metaT, &period, &pieces, &pieceLength, rule) != 6)
    fail("bad meta.txt");
  if (metaN != n || metaT != t || std::strcmp(rule, "exact") != 0 || period != lcmUpTo(n))
    fail("sweep directory does not match n, t or rule");
  std::vector<u64> starts;
  u64 covered = 0;
  for (long index = 0; index < pieces; ++index) {
    const std::string path = piecePath(directory, index);
    if (!fileExists(path)) fail("missing piece " + path);
    const std::string content = readFile(path);
    long pieceIndex = 0;
    u64 low = 0;
    u64 high = 0;
    int pn = 0;
    int pt = 0;
    u64 count = 0;
    if (std::sscanf(content.c_str(), "piece %ld lo %" SCNu64 " hi %" SCNu64 " n %d t %d count %" SCNu64, &pieceIndex,
                    &low, &high, &pn, &pt, &count) != 6)
      fail("bad header in " + path);
    if (pieceIndex != index || low != static_cast<u64>(index) * pieceLength || pn != n || pt != t)
      fail("piece header mismatch in " + path);
    covered += high - low;
    std::size_t cursor = content.find('\n') + 1;
    u64 listed = 0;
    for (;;) {
      const std::size_t lineEnd = content.find('\n', cursor);
      if (lineEnd == std::string::npos) fail("piece without end marker " + path);
      const std::string line = content.substr(cursor, lineEnd - cursor);
      cursor = lineEnd + 1;
      if (line == "end") break;
      const u64 a = std::strtoull(line.c_str(), nullptr, 10);
      if (a < low || a >= high) fail("start outside its piece in " + path);
      starts.push_back(a);
      listed++;
    }
    if (listed != count) fail("piece count mismatch in " + path);
  }
  if (covered != period) fail("pieces do not cover the period");
  std::sort(starts.begin(), starts.end());
  return starts;
}

int commandExtend(int n, int t0, const std::string& directory, const std::string& resultPath) {
  const std::vector<u64> starts = readSweepStarts(directory, n, t0);
  std::map<int, u64> leastGoodHistogram;
  std::map<std::string, u64> obstacleAtStart;
  std::string lines;
  int largestDeficient = t0 - 1;
  for (u64 a : starts) {
    const WindowVerdict atStart = solveWindow(n, t0, a);
    if (atStart.good) fail("sweep listed a good window a=" + std::to_string(a));
    if (!obstacleHolds(n, t0, a, atStart.obstacle)) fail("obstacle check failed a=" + std::to_string(a));
    WindowVerdict lastDeficient = atStart;
    int length = t0 + 1;
    WindowVerdict current;
    for (;; ++length) {
      if (length > kMaxLength) fail("no good length below the table limit for a=" + std::to_string(a));
      current = solveWindow(n, length, a);
      if (current.good) break;
      if (!obstacleHolds(n, length, a, current.obstacle)) fail("obstacle check failed a=" + std::to_string(a));
      lastDeficient = current;
    }
    leastGoodHistogram[length]++;
    obstacleAtStart[joinInts(atStart.obstacle)]++;
    largestDeficient = std::max(largestDeficient, length - 1);
    lines += "a " + std::to_string(a) + " least_good " + std::to_string(length) + " obstacle_t0 " +
             joinInts(atStart.obstacle) + " offsets_t0 " + joinInts(atStart.obstacleOffsets) + " last_deficient " +
             std::to_string(length - 1) + " obstacle_last " + joinInts(lastDeficient.obstacle) + " offsets_last " +
             joinInts(lastDeficient.obstacleOffsets) + " system " + joinU64(current.system) + "\n";
  }
  std::string summary;
  summary += "n " + std::to_string(n) + " t0 " + std::to_string(t0) + " period " + std::to_string(lcmUpTo(n)) +
             " deficient_t0 " + std::to_string(starts.size()) + "\n";
  for (int length = t0; length <= largestDeficient + 1; ++length) {
    u64 stillDeficient = 0;
    for (const auto& [leastGood, count] : leastGoodHistogram)
      if (leastGood > length) stillDeficient += count;
    summary += "count t " + std::to_string(length) + " " + std::to_string(stillDeficient) + "\n";
  }
  summary += "largest_deficient_t " + std::to_string(largestDeficient) + "\n";
  summary += "M " + std::to_string(largestDeficient + 2) + "\n";
  for (const auto& [obstacle, count] : obstacleAtStart)
    summary += "obstacle_t0 " + obstacle + " " + std::to_string(count) + "\n";
  writeFileAtomically(resultPath, summary + lines);
  std::fputs(summary.c_str(), stdout);
  return 0;
}

Options parseOptions(int argc, char** argv, int firstOption) {
  Options options;
  for (int i = firstOption; i < argc; ++i) {
    const std::string flag = argv[i];
    auto value = [&]() -> const char* {
      if (i + 1 >= argc) fail("missing value for " + flag);
      return argv[++i];
    };
    if (flag == "--pieces") options.pieces = std::atoi(value());
    else if (flag == "--threads") options.threads = std::atoi(value());
    else if (flag == "--greedy-only") options.greedyOnly = true;
    else if (flag == "--self-check") options.selfCheck = true;
    else if (flag == "--first") options.firstPiece = std::atol(value());
    else if (flag == "--last") options.lastPiece = std::atol(value());
    else fail("unknown option " + flag);
  }
  return options;
}

void checkShape(int n, int t) {
  if (n < 1 || n > kMaxModulus) fail("n must be in 1.." + std::to_string(kMaxModulus));
  if (t < 0 || t > kMaxLength) fail("t must be in 0.." + std::to_string(kMaxLength));
}

void usage() {
  std::fputs(
      "usage:\n"
      "  sweep711 sweep N T DIR [--pieces P] [--threads K] [--first I] [--last J] [--greedy-only] [--self-check]\n"
      "  sweep711 range N T LO HI [--greedy-only] [--self-check]\n"
      "  sweep711 window N T A\n"
      "  sweep711 extend N T0 DIR RESULT\n"
      "  sweep711 plan N [--pieces P]\n",
      stderr);
  std::exit(1);
}

}

int main(int argc, char** argv) {
  if (argc < 3) usage();
  const std::string command = argv[1];
  const int n = std::atoi(argv[2]);
  if (command == "plan") {
    const Options options = parseOptions(argc, argv, 3);
    const PiecePlan plan = planFor(n, options.pieces);
    std::printf("n %d period %" PRIu64 " pieces %ld piece_length %" PRIu64 "\n", n, plan.period, plan.pieceCount,
                plan.pieceLength);
    return 0;
  }
  if (argc < 5) usage();
  const int t = std::atoi(argv[3]);
  checkShape(n, t);
  if (command == "sweep") return commandSweep(n, t, argv[4], parseOptions(argc, argv, 5));
  if (command == "window") return commandWindow(n, t, std::strtoull(argv[4], nullptr, 10));
  if (command == "range") {
    if (argc < 6) usage();
    return commandRange(n, t, std::strtoull(argv[4], nullptr, 10), std::strtoull(argv[5], nullptr, 10),
                        parseOptions(argc, argv, 6));
  }
  if (command == "extend") {
    if (argc < 6) usage();
    return commandExtend(n, t, argv[4], argv[5]);
  }
  usage();
}
