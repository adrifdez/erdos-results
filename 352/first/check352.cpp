#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <utility>
#include <vector>

typedef long long ll;

struct Lattice {
  ll x;
  ll y;
  bool operator<(const Lattice& o) const { return x != o.x ? x < o.x : y < o.y; }
  bool operator==(const Lattice& o) const { return x == o.x && y == o.y; }
};

static ll targetN = 0;

static ll absll(ll v) { return v < 0 ? -v : v; }

static ll twiceAreaShoelace(const Lattice& a, const Lattice& b, const Lattice& c) {
  return absll(a.x * (b.y - c.y) + b.x * (c.y - a.y) + c.x * (a.y - b.y));
}

static ll squaredLength(const Lattice& a, const Lattice& b) {
  return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

static bool tripleAvoids(const Lattice& a, const Lattice& b, const Lattice& c) {
  ll longest = std::max(std::max(squaredLength(a, b), squaredLength(b, c)), squaredLength(a, c));
  ll offset = twiceAreaShoelace(a, b, c) - 2 * targetN;
  return offset * offset - 4 * longest > 0;
}

struct Rejection : std::runtime_error {
  using std::runtime_error::runtime_error;
};

static void require(bool condition, const std::string& why) {
  if (!condition) throw Rejection(why);
}

class ByteSource {
 public:
  explicit ByteSource(FILE* f) : file(f) {}
  int next() {
    if (pos == len) {
      len = fread(buf, 1, sizeof buf, file);
      pos = 0;
      if (len == 0) return -1;
    }
    return buf[pos++];
  }
  int byte() {
    int c = next();
    require(c >= 0, "unexpected end of certificate stream");
    return c;
  }
  unsigned long long number() {
    unsigned long long value = 0;
    for (int shift = 0;; shift += 7) {
      require(shift < 63, "malformed varint");
      int c = byte();
      value |= (unsigned long long)(c & 127) << shift;
      if (!(c & 128)) return value;
    }
  }
  long long signedNumber() {
    unsigned long long z = number();
    return (z & 1) ? -(long long)((z + 1) / 2) : (long long)(z / 2);
  }

 private:
  FILE* file;
  unsigned char buf[1 << 16];
  size_t len = 0, pos = 0;
};

struct Totals {
  long long branches = 0, nodes = 0, auditedPairs = 0, canonicalNodes = 0, explicitNodes = 0;
};

class DiameterCase {
 public:
  DiameterCase(Lattice b, ByteSource& source) : far(b), in(source) {}

  long long run(Totals& totals) {
    squaredDiameter = squaredLength(origin, far);
    require(squaredDiameter < targetN * targetN, "diameter vector too long");
    require(tripleAvoids(origin, origin, far) && tripleAvoids(origin, far, far) &&
                tripleAvoids(origin, origin, origin) && tripleAvoids(far, far, far),
            "diameter pair itself is not N-avoiding");
    collectCandidates();
    buildGraph();
    const char magic[] = "P352";
    for (int i = 0; i < 4; i++) require(in.byte() == magic[i], "bad magic");
    require((ll)in.number() == targetN, "stream is for another N");
    require(in.byte() == 'B', "expected diameter header");
    require((ll)in.number() == far.x && (ll)in.number() == far.y, "diameter header mismatch");
    long long best = 0;
    require(in.byte() == 'L', "expected the no-high branch");
    long long t = (long long)in.number();
    std::vector<int> pool;
    for (int i = 0; i < count; i++)
      if (!isHigh[i]) pool.push_back(i);
    std::vector<int> chosen;
    checkNode(pool, chosen, -1, t - 2, totals);
    best = std::max(best, t);
    totals.branches++;
    int highSeen = 0;
    for (int h = 0; h < count; h++) {
      if (!isHigh[h]) continue;
      highSeen++;
      int tag = in.byte();
      require(tag == 'H', "branch header mismatch: expected a fixed-high branch");
      ll hx = in.signedNumber(), hy = in.signedNumber();
      require(hx == points[h].x && hy == points[h].y, "branch header mismatch: wrong high point");
      t = (long long)in.number();
      std::vector<int> highPool;
      for (int i = 0; i < count; i++) {
        if (i == h) continue;
        if (isHigh[i] && !(points[h] < points[i])) continue;
        if (linked(h, i)) highPool.push_back(i);
      }
      checkNode(highPool, chosen, h, t - 3, totals);
      best = std::max(best, t);
      totals.branches++;
    }
    require(in.byte() == 'E', "branch header mismatch: expected end of diameter case");
    require((long long)in.number() == highSeen, "high branch count mismatch");
    require(in.next() < 0, "trailing data after diameter case");
    return best;
  }

 private:
  const Lattice origin{0, 0};
  Lattice far;
  ByteSource& in;
  ll squaredDiameter = 0;
  std::vector<Lattice> points;
  std::vector<char> isHigh;
  int count = 0, words = 0;
  std::vector<uint64_t> graph;

  void collectCandidates() {
    for (ll x = -targetN; x <= targetN; x++)
      for (ll y = -targetN; y <= targetN; y++) {
        Lattice q{x, y};
        if (q == origin || q == far) continue;
        if (squaredLength(q, origin) > squaredDiameter || squaredLength(q, far) > squaredDiameter) continue;
        Lattice trio[3] = {origin, far, q};
        bool ok = true;
        for (int i = 0; i < 3 && ok; i++)
          for (int j = i; j < 3 && ok; j++)
            for (int k = j; k < 3 && ok; k++) ok = tripleAvoids(trio[i], trio[j], trio[k]);
        if (ok) points.push_back(q);
      }
    std::sort(points.begin(), points.end());
    count = (int)points.size();
    words = (count + 63) / 64;
    for (auto& q : points) {
      ll doubled = twiceAreaShoelace(origin, far, q);
      require(doubled != 2 * targetN, "candidate with area exactly N");
      isHigh.push_back(doubled > 2 * targetN);
    }
  }

  bool baseCompatible(int u, int w) const {
    return squaredLength(points[u], points[w]) <= squaredDiameter && tripleAvoids(origin, points[u], points[w]) &&
           tripleAvoids(far, points[u], points[w]);
  }

  void buildGraph() {
    graph.assign((size_t)count * words, 0);
    for (int u = 0; u < count; u++)
      for (int w = u + 1; w < count; w++)
        if (baseCompatible(u, w)) {
          graph[(size_t)u * words + w / 64] |= 1ULL << (w % 64);
          graph[(size_t)w * words + u / 64] |= 1ULL << (u % 64);
        }
  }

  bool linked(int u, int w) const { return graph[(size_t)u * words + w / 64] >> (w % 64) & 1; }

  bool jointlyPossible(int u, int w, const std::vector<int>& chosen, int high) const {
    if (!linked(u, w)) return false;
    if (high >= 0 && !tripleAvoids(points[high], points[u], points[w])) return false;
    for (int s : chosen)
      if (!tripleAvoids(points[s], points[u], points[w])) return false;
    return true;
  }

  std::vector<int> slotScratch, bucketScratch;
  std::vector<uint64_t> blockedScratch, remainingScratch;

  void canonicalColouring(const std::vector<int>& pool, std::vector<int>& colour) {
    std::vector<int>& slotOf = slotScratch;
    std::vector<uint64_t>& blocked = blockedScratch;
    std::vector<uint64_t>& remaining = remainingScratch;
    slotOf.resize(count);
    remaining.assign(words, 0);
    blocked.assign(words, 0);
    for (size_t i = 0; i < pool.size(); i++) {
      slotOf[pool[i]] = (int)i;
      remaining[pool[i] / 64] |= 1ULL << (pool[i] % 64);
    }
    size_t left = pool.size();
    int current = 0;
    int lowWord = 0;
    while (left > 0) {
      current++;
      while (!remaining[lowWord]) lowWord++;
      std::fill(blocked.begin() + lowWord, blocked.end(), 0);
      for (int i = lowWord; i < words; i++) {
        uint64_t open = remaining[i] & ~blocked[i];
        while (open) {
          int bit = __builtin_ctzll(open);
          int v = i * 64 + bit;
          colour[slotOf[v]] = current;
          remaining[i] &= ~(1ULL << bit);
          left--;
          const uint64_t* row = &graph[(size_t)v * words];
          for (int j = i; j < words; j++) blocked[j] |= row[j];
          open &= open - 1;
          open &= ~blocked[i];
        }
      }
    }
  }

  void checkNode(const std::vector<int>& pool, std::vector<int>& chosen, int high, long long missing, Totals& totals) {
    require(missing >= 1, "certificate claims a bound that the fixed points already reach");
    totals.nodes++;
    require((long long)in.number() == (long long)pool.size(), "pool size mismatch");
    long long declared = (long long)in.number();
    std::vector<int> colour(pool.size());
    if (declared == 0) {
      canonicalColouring(pool, colour);
      totals.canonicalNodes++;
    } else {
      for (auto& c : colour) {
        c = in.byte();
        if (declared > 255) c |= in.byte() << 8;
        require(c >= 1 && c <= declared, "colour out of range");
      }
      totals.explicitNodes++;
    }
    int highestColour = 0;
    for (int c : colour) highestColour = std::max(highestColour, c);
    std::vector<int>& bucket = bucketScratch;
    bucket.assign(highestColour + 2, 0);
    for (int c : colour) bucket[c + 1]++;
    for (int c = 1; c <= highestColour + 1; c++) bucket[c] += bucket[c - 1];
    std::vector<int> sequence(pool.size());
    for (size_t i = 0; i < pool.size(); i++) sequence[bucket[colour[i]]++] = (int)i;
    for (size_t first = 0; first < sequence.size();) {
      size_t last = first;
      while (last < sequence.size() && colour[sequence[last]] == colour[sequence[first]]) last++;
      for (size_t i = first; i < last; i++) {
        int u = pool[sequence[i]];
        const uint64_t* row = &graph[(size_t)u * words];
        for (size_t j = i + 1; j < last; j++) {
          totals.auditedPairs++;
          int w = pool[sequence[j]];
          if (!(row[w / 64] >> (w % 64) & 1)) continue;
          require(!jointlyPossible(u, w, chosen, high), "same colour pair compatible");
        }
      }
      first = last;
    }
    long long expanded = 0;
    for (int slot : sequence)
      if (colour[slot] >= missing) expanded++;
    require((long long)in.number() == expanded, "children count mismatch");
    for (long long r = 0; r < expanded; r++) {
      size_t position = sequence.size() - 1 - (size_t)r;
      int v = pool[sequence[position]];
      std::vector<int> next;
      for (size_t p = 0; p < position; p++) {
        int u = pool[sequence[p]];
        if (jointlyPossible(v, u, chosen, high)) next.push_back(u);
      }
      std::sort(next.begin(), next.end());
      chosen.push_back(v);
      checkNode(next, chosen, high, missing - 1, totals);
      chosen.pop_back();
    }
  }
};

static std::vector<Lattice> diameterRepresentatives() {
  std::set<Lattice> reps;
  for (ll x = -targetN; x <= targetN; x++)
    for (ll y = -targetN; y <= targetN; y++) {
      if (x == 0 && y == 0) continue;
      if (x * x + y * y >= targetN * targetN) continue;
      ll a = absll(x), b = absll(y);
      reps.insert(Lattice{std::max(a, b), std::min(a, b)});
    }
  return std::vector<Lattice>(reps.begin(), reps.end());
}

static bool exists(const std::string& path) {
  struct stat st;
  return stat(path.c_str(), &st) == 0;
}

int main(int argc, char** argv) {
  if (argc < 3) {
    fprintf(stderr, "usage: check352 result.txt certificate-dir [threads]\n");
    return 2;
  }
  std::string resultPath = argv[1], dir = argv[2];
  int threads = argc > 3 ? std::max(1, atoi(argv[3])) : 1;
  std::ifstream result(resultPath);
  if (!result) {
    printf("REJECTED: cannot read result file\n");
    return 1;
  }
  long long claimed = -1;
  std::vector<Lattice> witness;
  bool haveWitness = false;
  std::string line;
  while (std::getline(result, line)) {
    std::istringstream ls(line);
    std::string key;
    ls >> key;
    if (key == "N") ls >> targetN;
    if (key == "f") ls >> claimed;
    if (key == "witness") {
      long long k;
      ls >> k;
      for (long long i = 0; i < k; i++) {
        Lattice p;
        if (!(ls >> p.x >> p.y)) {
          printf("REJECTED: witness line shorter than its declared size\n");
          return 1;
        }
        witness.push_back(p);
      }
      haveWitness = true;
    }
  }
  if (targetN < 1 || claimed < 1 || !haveWitness) {
    printf("REJECTED: result file lacks N, f or witness\n");
    return 1;
  }
  std::set<Lattice> distinct(witness.begin(), witness.end());
  if (distinct.size() != witness.size()) {
    printf("REJECTED: witness has repeated points\n");
    return 1;
  }
  long long triples = 0;
  for (size_t i = 0; i < witness.size(); i++)
    for (size_t j = i; j < witness.size(); j++)
      for (size_t k = j; k < witness.size(); k++) {
        triples++;
        if (!tripleAvoids(witness[i], witness[j], witness[k])) {
          printf("REJECTED: witness triple (%lld,%lld) (%lld,%lld) (%lld,%lld) is not N-avoiding\n", witness[i].x,
                 witness[i].y, witness[j].x, witness[j].y, witness[k].x, witness[k].y);
          return 1;
        }
      }
  if ((long long)witness.size() != claimed) {
    printf("REJECTED: witness has %zu points but f = %lld is claimed\n", witness.size(), claimed);
    return 1;
  }

  std::vector<Lattice> cases = diameterRepresentatives();
  std::stable_sort(cases.begin(), cases.end(), [](const Lattice& a, const Lattice& b) {
    return a.x * a.x + a.y * a.y > b.x * b.x + b.y * b.y;
  });
  std::atomic<size_t> cursor{0};
  std::mutex guard;
  std::vector<std::string> failures;
  long long upper = 1;
  Totals all;
  std::vector<std::thread> crew;
  for (int t = 0; t < threads; t++)
    crew.emplace_back([&]() {
      Totals mine;
      long long myUpper = 1;
      while (true) {
        size_t i = cursor++;
        if (i >= cases.size()) break;
        Lattice b = cases[i];
        std::string tag = std::to_string(b.x) + "_" + std::to_string(b.y);
        std::string lowFile = dir + "/L_" + tag + ".zst", highFile = dir + "/H_" + tag + ".zst";
        std::string where = "B=(" + std::to_string(b.x) + "," + std::to_string(b.y) + "): ";
        if (!exists(lowFile) || !exists(highFile)) {
          std::lock_guard<std::mutex> g(guard);
          failures.push_back(where + "missing certificate file");
          continue;
        }
        std::string cmd = "zstd -dcq '" + lowFile + "' '" + highFile + "'";
        FILE* pipe = popen(cmd.c_str(), "r");
        std::string failure;
        long long caseBest = 0;
        if (!pipe) failure = "cannot start decompressor";
        else {
          ByteSource source(pipe);
          try {
            DiameterCase dc(b, source);
            caseBest = dc.run(mine);
          } catch (const Rejection& e) {
            failure = e.what();
          }
          while (source.next() >= 0) {
          }
          int rc = pclose(pipe);
          if (failure.empty() && rc != 0) failure = "decompression failed";
        }
        if (!failure.empty()) {
          std::lock_guard<std::mutex> g(guard);
          failures.push_back(where + failure);
          continue;
        }
        myUpper = std::max(myUpper, caseBest - 1);
      }
      std::lock_guard<std::mutex> g(guard);
      upper = std::max(upper, myUpper);
      all.branches += mine.branches;
      all.nodes += mine.nodes;
      all.auditedPairs += mine.auditedPairs;
      all.canonicalNodes += mine.canonicalNodes;
      all.explicitNodes += mine.explicitNodes;
    });
  for (auto& th : crew) th.join();
  if (!failures.empty()) {
    std::sort(failures.begin(), failures.end());
    printf("REJECTED: %zu diameter cases fail; first: %s\n", failures.size(), failures[0].c_str());
    return 1;
  }
  if (upper != claimed) {
    printf("REJECTED: certificates give f <= %lld but f = %lld is claimed\n", upper, claimed);
    return 1;
  }
  printf("VERIFIED N=%lld f=%lld witness_triples=%lld diameter_cases=%zu branches=%lld nodes=%lld explicit=%lld canonical=%lld audited_pairs=%lld\n",
         targetN, claimed, triples, cases.size(), all.branches, all.nodes, all.explicitNodes, all.canonicalNodes,
         all.auditedPairs);
  return 0;
}
