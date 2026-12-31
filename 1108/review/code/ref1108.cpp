#include <gmp.h>
#include <immintrin.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifndef PF
#define PF 16
#endif

#ifndef BREAK
#define BREAK 0
#endif

using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

static int N = 0, A = -1, NR = 0, W = 0, HB = 0, TB = 4, threadsN = 8;
static u64 P = 0, PS = 16384, Poverride = 0;
static int lonlyCap = 1000;
static int verifyShift = 16;
static int deepShift = 22;
static int fullCheck = 0;
static u64 timingFrom = 0, timingCount = 0;
static int skipBlocks = 0;
static u64 endChecks = 256;
static std::vector<u32> primes, lonly, smallP, largeP;
static std::vector<u64> lsum, deadMask;
static std::vector<u32> aliveLow;
static u64* bitmap = nullptr;
static u64 bitmapWords = 0;
static mpz_t fact[64];
static u64 nAL = 0;
static u64 tableSize = 0, tableLimit = 0, tableAlloc = 0;

struct SmallPrime {
  u64 p, p2, nf;
  u64 rf[32];
  std::vector<u32> off, ent;
};
static std::vector<SmallPrime> sps;
static std::vector<std::pair<u64, u32>> recs;
static std::mutex outMutex;
struct Found {
  u64 idx;
  std::string value;
  std::string kind;
};
static std::vector<Found> founds;
static std::atomic<u64> bugCount{0};
static std::atomic<u64> primesDone{0};
static bool cubeRes7[7], cubeRes9[9], cubeRes13[13], cubeRes19[19], cubeRes37[37];

static double now_s() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static void die(const char* msg) {
  fprintf(stderr, "fatal: %s\n", msg);
  exit(2);
}

static inline u32 addm32(u32 x, u32 y, u32 p) {
  u32 s = x + y;
  return std::min(s, s - p);
}
static inline u64 addm64(u64 x, u64 y, u64 m) {
  u64 s = x + y;
  return std::min(s, s - m);
}
static inline u32 hhome(u32 v) { return (v * 0x9E3779B1u) >> (32 - TB); }
static inline u16 htag(u32 v) { return (u16)(0x8000u | ((v * 0x85EBCA77u) >> 17)); }

static void build_value(mpz_t m, u64 idx) {
  mpz_set(m, fact[N]);
  for (int j = 1; j < N; j++)
    if ((idx >> (j - 1)) & 1) mpz_add(m, m, fact[j]);
}

static int remove_all(mpz_t m, u64 p) {
  int e = 0;
  while (mpz_divisible_ui_p(m, p)) {
    mpz_divexact_ui(m, m, p);
    e++;
  }
  return e;
}

static bool is_cube(mpz_t x, mpz_t tmp) {
  unsigned long r = mpz_fdiv_ui(x, 575757UL);
  if (!cubeRes7[r % 7] || !cubeRes9[r % 9] || !cubeRes13[r % 13] || !cubeRes19[r % 19] || !cubeRes37[r % 37])
    return false;
  return mpz_root(tmp, x, 3) != 0;
}

template <class F>
static void parallel_for(u64 n, u64 chunk, F f) {
  std::atomic<u64> next{0};
  std::vector<std::thread> th;
  for (int t = 0; t < threadsN; t++)
    th.emplace_back([&, t] {
      for (;;) {
        u64 s = next.fetch_add(chunk);
        if (s >= n) break;
        u64 e = std::min(n, s + chunk);
        f(t, s, e);
      }
    });
  for (auto& x : th) x.join();
}

static void sieve_primes(u64 lim) {
  std::vector<uint8_t> comp(lim / 2 + 1, 0);
  for (u64 i = 3; i * i <= lim; i += 2)
    if (!comp[i / 2])
      for (u64 j = i * i; j <= lim; j += 2 * i) comp[j / 2] = 1;
  primes.clear();
  if (lim >= 2) primes.push_back(2);
  for (u64 i = 3; i <= lim; i += 2)
    if (!comp[i / 2]) primes.push_back((u32)i);
}

struct ThreadState {
  std::vector<u32> lowp, highp;
  std::vector<u64> lowq, highq;
  std::vector<u16> tags;
  std::vector<u32> ls;
  std::vector<u32> rlowp, tgt, hpos, bl;
  std::vector<u64> rlowq;
  u64 kbuf[64];
  int nk = 0;
  std::vector<std::pair<u64, u32>> rec;
  u64 hits = 0, kills = 0, verified = 0;
  std::vector<u64> bits;
  std::vector<std::pair<u32, u32>> pairs;
  mpz_t m, orig, Rbig, tmp;
  u64 surv = 0, nCof1 = 0, nSq = 0, nCube = 0, nOther = 0, deepDone = 0, survCounter = 0, blockKills = 0;
  ThreadState() {
    mpz_init(m);
    mpz_init(orig);
    mpz_init(Rbig);
    mpz_init(tmp);
  }
};

static void flush_kills(ThreadState& s) {
  for (int i = 0; i < s.nk; i++) {
    u64 idx = s.kbuf[i];
    __atomic_fetch_or(&bitmap[idx >> 6], 1ull << (idx & 63), __ATOMIC_RELAXED);
  }
  s.nk = 0;
}

static inline void push_kill(ThreadState& s, u64 idx) {
  __builtin_prefetch(&bitmap[idx >> 6], 1, 0);
  s.kbuf[s.nk++] = idx;
  if (s.nk == 64) flush_kills(s);
}

static void verify_event(ThreadState& s, u64 idx, u64 p, bool squareExpected) {
  build_value(s.tmp, idx);
  bool d1 = mpz_divisible_ui_p(s.tmp, p) != 0;
  bool d2 = mpz_divisible_ui_p(s.tmp, p * p) != 0;
  bool ok = squareExpected ? (d1 && d2) : (d1 && !d2);
  if (!ok) bugCount++;
  s.verified++;
}

struct MitmCtx {
  u32 p;
  u64 p2;
  const u32* lowp;
  const u32* highp;
  const u64* lowq;
  const u64* highq;
  u32 lowMask;
  const u16* tags;
  const u32* ls;
  const u64* rlq;
  u64 bq;
  u64 hi;
  int RB;
  ThreadState* s;
};

__attribute__((noinline)) static void slow_probe(MitmCtx& c, u32 i, u32 v, u32 pos) {
  ThreadState& s = *c.s;
  const __m256i tv = _mm256_set1_epi16((short)htag(v));
  const __m256i zero = _mm256_setzero_si256();
  const u64 vmask = (1ull << verifyShift) - 1;
  const u64 rpat = (c.hi << c.RB) | i;
  const u64 Rq = addm64(c.bq, c.rlq[i], c.p2);
  bool stop = false;
  for (;;) {
    __m256i xx = _mm256_loadu_si256((const __m256i*)(c.tags + pos));
    u32 me = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi16(xx, tv)) & 0x55555555u;
    u32 mz = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi16(xx, zero));
    if (mz) me &= (mz & (0u - mz)) - 1u;
    while (me) {
      u32 slot = pos + ((u32)__builtin_ctz(me) >> 1);
      me &= me - 1;
      u32 l = c.ls[slot];
      u32 li = l & c.lowMask;
      u32 h = l >> W;
      if (addm32(c.lowp[li], c.highp[h], c.p) != v) continue;
      s.hits++;
      u64 mq = addm64(addm64(c.lowq[li], c.highq[h], c.p2), Rq, c.p2);
      u64 idx = (u64)l | (rpat << A);
#if BREAK == 1
      mq = 1;
#endif
      if (mq) {
        s.kills++;
        if ((s.kills & vmask) == 0) verify_event(s, idx, c.p, false);
        push_kill(s, idx);
      } else {
        s.rec.push_back({idx, c.p});
        if ((s.rec.size() & 255) == 1) verify_event(s, idx, c.p, true);
      }
#if BREAK == 2
      stop = true;
      break;
#endif
    }
    if (mz || stop) break;
    pos += 16;
  }
}

static void mitm_prime(u32 p, ThreadState& s) {
  const u64 p2 = (u64)p * p;
  u32 fp[64];
  u64 fq[64];
  u64 x = 1;
  for (int j = 1; j <= N; j++) {
    x = x * (u64)j % p2;
    fq[j] = x;
    fp[j] = (u32)(x % p);
  }
  u32* lowp = s.lowp.data();
  u64* lowq = s.lowq.data();
  u32* highp = s.highp.data();
  u64* highq = s.highq.data();
  lowp[0] = 0;
  lowq[0] = 0;
  for (int k = 0; k < W; k++) {
    u32 half = 1u << k;
    u32 ap = fp[k + 1];
    u64 aq = fq[k + 1];
    for (u32 i = 0; i < half; i++) {
      lowp[i + half] = addm32(lowp[i], ap, p);
      lowq[i + half] = addm64(lowq[i], aq, p2);
    }
  }
  highp[0] = 0;
  highq[0] = 0;
  for (int k = 0; k < HB; k++) {
    u32 half = 1u << k;
    u32 ap = fp[W + 1 + k];
    u64 aq = fq[W + 1 + k];
    for (u32 i = 0; i < half; i++) {
      highp[i + half] = addm32(highp[i], ap, p);
      highq[i + half] = addm64(highq[i], aq, p2);
    }
  }
  u16* tags = s.tags.data();
  u32* ls = s.ls.data();
  std::memset(tags, 0, tableAlloc * sizeof(u16));
  const u32 HW = 1u << HB;
  const u32 nLow = (u32)aliveLow.size();
  const u32* al = aliveLow.data();
  u32* bv = s.tgt.data();
  u32* bpos = s.hpos.data();
  u32* bl = s.bl.data();
  const int shiftB = 32 - TB;
  for (u32 h = 0; h < HW; h++) {
    u32 hp = highp[h];
    for (u32 t0 = 0; t0 < nLow; t0 += 4096) {
      const u32 cnt = std::min<u32>(4096, nLow - t0);
      for (u32 t = 0; t < cnt; t++) {
        u32 i = al[t0 + t];
        u32 v = addm32(lowp[i], hp, p);
        bv[t] = v;
        bpos[t] = (v * 0x9E3779B1u) >> shiftB;
        bl[t] = i | (h << W);
      }
      for (u32 t = 0; t < cnt; t++) {
        if (t + PF < cnt) _mm_prefetch((const char*)(tags + bpos[t + PF]), _MM_HINT_T0);
        u32 pos = bpos[t];
        for (;;) {
          __m256i xx = _mm256_loadu_si256((const __m256i*)(tags + pos));
          u32 mz = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi16(xx, _mm256_setzero_si256()));
          if (mz) {
            pos += (u32)__builtin_ctz(mz) >> 1;
            break;
          }
          pos += 16;
        }
        if (pos >= tableLimit) die("hash table overflow");
        tags[pos] = htag(bv[t]);
        ls[pos] = bl[t];
      }
    }
  }
  MitmCtx c;
  c.p = p;
  c.p2 = p2;
  c.lowp = lowp;
  c.highp = highp;
  c.lowq = lowq;
  c.highq = highq;
  c.lowMask = (1u << W) - 1;
  c.tags = tags;
  c.ls = ls;
  c.s = &s;
  const int RB = std::min(NR, 12);
  const int RH = NR - RB;
  const u32 nChunk = 1u << RB;
  u32* rlp = s.rlowp.data();
  u64* rlq = s.rlowq.data();
  u32* tgt = s.tgt.data();
  u32* hpos = s.hpos.data();
  rlp[0] = 0;
  rlq[0] = 0;
  for (int k = 0; k < RB; k++) {
    u32 half = 1u << k;
    u32 ap = fp[A + 1 + k];
    u64 aq = fq[A + 1 + k];
    for (u32 i = 0; i < half; i++) {
      rlp[i + half] = addm32(rlp[i], ap, p);
      rlq[i + half] = addm64(rlq[i], aq, p2);
    }
  }
  c.rlq = rlq;
  c.RB = RB;
  const int shift = 32 - TB;
  const __m256i zero = _mm256_setzero_si256();
  for (u64 hi = 0; hi < (1ull << RH); hi++) {
    u32 bp = fp[N];
    u64 bq = fq[N];
    for (int b = 0; b < RH; b++)
      if ((hi >> b) & 1) {
        bp = addm32(bp, fp[A + 1 + RB + b], p);
        bq = addm64(bq, fq[A + 1 + RB + b], p2);
      }
    c.bq = bq;
    c.hi = hi;
    for (u32 i = 0; i < nChunk; i++) {
      u32 x = addm32(bp, rlp[i], p);
      u32 v = p - x;
      v = std::min(v, v - p);
      tgt[i] = v;
      hpos[i] = (v * 0x9E3779B1u) >> shift;
    }
    for (u32 i = 0; i < nChunk; i++) {
      _mm_prefetch((const char*)(tags + hpos[(i + PF) & (nChunk - 1)]), _MM_HINT_T0);
      const u32 v = tgt[i];
      const u32 pos = hpos[i];
      const __m256i tv = _mm256_set1_epi16((short)htag(v));
      const __m256i xx = _mm256_loadu_si256((const __m256i*)(tags + pos));
      const u32 me = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi16(xx, tv)) & 0x55555555u;
      const u32 mz = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi16(xx, zero));
      if (__builtin_expect(mz == 0 || (me & ((mz & (0u - mz)) - 1u)) != 0, 0)) slow_probe(c, i, v, pos);
    }
  }
}

static void block_work(u64 r, ThreadState& s) {
  const u64 nbits = 1ull << A;
  const u64 nW = std::max<u64>(1, nbits / 64);
  const u64 blockMask = nbits >= 64 ? ~0ull : ((1ull << nbits) - 1);
  u64* bits = s.bits.data();
  const u64 base = r << A;
  if (A >= 6) {
    std::memcpy(bits, bitmap + (base >> 6), nW * sizeof(u64));
  } else {
    bits[0] = (bitmap[base >> 6] >> (base & 63)) & blockMask;
  }
  for (u64 w = 0; w < nW; w++) bits[w] |= deadMask[w];
  mpz_set(s.Rbig, fact[N]);
  for (int b = 0; b < NR; b++)
    if ((r >> b) & 1) mpz_add(s.Rbig, s.Rbig, fact[A + 1 + b]);
  s.pairs.clear();
  const u32 amask = (u32)(nbits - 1);
  const u64 vmask = (1ull << verifyShift) - 1;
  for (const SmallPrime& sp : sps) {
    u64 c = sp.nf;
    u64 rr = r;
    while (rr) {
      int b = __builtin_ctzll(rr);
      rr &= rr - 1;
      c = addm64(c, sp.rf[b], sp.p2);
    }
    u64 negc = c ? sp.p2 - c : 0;
    u64 u = negc % sp.p;
    u32 qs = (u32)(negc / sp.p);
    const u32* e = sp.ent.data() + sp.off[u];
    const u32* ee = sp.ent.data() + sp.off[u + 1];
#if BREAK == 3
    if (ee > e) ee--;
#endif
    for (; e < ee; e++) {
      u32 l = *e & amask;
      u32 q = *e >> A;
#if BREAK == 1
      q = qs + 1;
#endif
      if (q != qs) {
        bits[l >> 6] |= 1ull << (l & 63);
        if ((++s.blockKills & vmask) == 0) verify_event(s, base + l, sp.p, false);
      } else {
        s.pairs.push_back({l, (u32)sp.p});
        if ((s.pairs.size() & 255) == 1) verify_event(s, base + l, sp.p, true);
      }
    }
  }
  std::sort(s.pairs.begin(), s.pairs.end());
  auto rlo = std::lower_bound(recs.begin(), recs.end(), std::make_pair(base, (u32)0));
  auto rhi = std::lower_bound(recs.begin(), recs.end(), std::make_pair(base + nbits, (u32)0));
  const std::pair<u64, u32>* ri = recs.data() + (rlo - recs.begin());
  const std::pair<u64, u32>* re = recs.data() + (rhi - recs.begin());
  const std::pair<u32, u32>* pb = s.pairs.data();
  const std::pair<u32, u32>* pend = pb + s.pairs.size();
  const u64 dmask = (1ull << deepShift) - 1;
  for (u64 wi = 0; wi < nW; wi++) {
    u64 sb = ~bits[wi] & blockMask;
    while (sb) {
      u32 l = (u32)(wi * 64 + __builtin_ctzll(sb));
      sb &= sb - 1;
      s.surv++;
      u64 idx = base + l;
      while (pb != pend && pb->first < l) pb++;
      const std::pair<u32, u32>* pj = pb;
      while (pj != pend && pj->first == l) pj++;
      while (ri != re && ri->first < idx) ri++;
      const std::pair<u64, u32>* rj = ri;
      while (rj != re && rj->first == idx) rj++;
      mpz_add_ui(s.m, s.Rbig, lsum[l]);
      bool deep = fullCheck || ((s.survCounter++ & dmask) == 0);
      if (deep) {
        mpz_set(s.orig, s.m);
        build_value(s.tmp, idx);
        if (mpz_cmp(s.tmp, s.orig) != 0) bugCount++;
      }
      for (u32 p : lonly)
        if (remove_all(s.m, p) == 1) bugCount++;
      for (auto q = pb; q != pj; q++)
        if (remove_all(s.m, q->second) < 2) bugCount++;
      for (auto q = ri; q != rj; q++)
        if (remove_all(s.m, q->second) < 2) bugCount++;
      if (deep) {
        bool ok = true;
        for (u32 q : primes) {
          if (mpz_divisible_ui_p(s.orig, q)) {
            if (!mpz_divisible_ui_p(s.orig, (u64)q * q)) ok = false;
            if (mpz_divisible_ui_p(s.m, q)) ok = false;
          }
        }
        if (!ok) bugCount++;
        s.deepDone++;
      }
      const char* kind = nullptr;
      if (mpz_cmp_ui(s.m, 1) == 0) {
        kind = "smooth";
        s.nCof1++;
      } else if (mpz_perfect_square_p(s.m)) {
        kind = "square-cofactor";
        s.nSq++;
      } else if (is_cube(s.m, s.tmp)) {
        kind = "cube-cofactor";
        s.nCube++;
      } else {
        s.nOther++;
      }
      if (kind) {
        build_value(s.tmp, idx);
        char* str = mpz_get_str(nullptr, 10, s.tmp);
        std::lock_guard<std::mutex> lk(outMutex);
        founds.push_back({idx, std::string(str), std::string(kind)});
        free(str);
      }
      pb = pj;
      ri = rj;
    }
  }
  if (A >= 6) {
    std::memcpy(bitmap + (base >> 6), bits, nW * sizeof(u64));
  } else {
    __atomic_fetch_or(&bitmap[base >> 6], (bits[0] & blockMask) << (base & 63), __ATOMIC_RELAXED);
  }
}

int main(int argc, char** argv) {
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    size_t eq = a.find('=');
    if (eq == std::string::npos) die("arguments are key=value");
    std::string k = a.substr(0, eq);
    u64 v = strtoull(a.c_str() + eq + 1, nullptr, 10);
    if (k == "N") N = (int)v;
    else if (k == "a") A = (int)v;
    else if (k == "ps") PS = v;
    else if (k == "threads") threadsN = (int)v;
    else if (k == "P") Poverride = v;
    else if (k == "lonly") lonlyCap = (int)v;
    else if (k == "verify") verifyShift = (int)v;
    else if (k == "deep") deepShift = (int)v;
    else if (k == "full") fullCheck = (int)v;
    else if (k == "tfrom") timingFrom = v;
    else if (k == "tcount") timingCount = v;
    else if (k == "skipblocks") skipBlocks = (int)v;
    else if (k == "endcheck") endChecks = v;
    else die("unknown argument");
  }
  if (N < 1 || N > 40) die("N out of range");
  if (A < 0) A = std::min(17, N / 2 + 1);
  if (A > N - 1) A = N - 1;
  if (A > 20) die("a must be at most 20");
  NR = N - 1 - A;
  if (threadsN < 1 || threadsN > 8) die("threads must be 1..8");
  double t0 = now_s();

  for (int i = 0; i < 7; i++) cubeRes7[(i * i * i) % 7] = true;
  for (int i = 0; i < 9; i++) cubeRes9[(i * i * i) % 9] = true;
  for (int i = 0; i < 13; i++) cubeRes13[(i * i * i) % 13] = true;
  for (int i = 0; i < 19; i++) cubeRes19[(i * i * i) % 19] = true;
  for (int i = 0; i < 37; i++) cubeRes37[(i * i * i) % 37] = true;

  for (int j = 0; j <= N; j++) mpz_init(fact[j]);
  mpz_set_ui(fact[0], 1);
  for (int j = 1; j <= N; j++) mpz_mul_ui(fact[j], fact[j - 1], j);
  mpz_t S, r5, t5;
  mpz_inits(S, r5, t5, nullptr);
  for (int j = 1; j <= N; j++) mpz_add(S, S, fact[j]);
  mpz_root(r5, S, 5);
  mpz_add_ui(r5, r5, 1);
  mpz_pow_ui(t5, r5, 5);
  if (mpz_cmp(t5, S) <= 0) die("B check 1");
  mpz_sub_ui(t5, r5, 1);
  mpz_pow_ui(t5, t5, 5);
  if (mpz_cmp(t5, S) > 0) die("B check 2");
  u64 B = mpz_get_ui(r5);
  P = std::max<u64>(B, 50);
  if (Poverride) P = Poverride;
  mpz_ui_pow_ui(t5, P, 5);
  bool fifthOk = mpz_cmp(t5, S) > 0;
  if (P >= (1ull << 31)) die("P too large");

  sieve_primes(P);
  for (u32 p : primes) {
    if (2 * (u64)p <= (u64)A + 1 && (int)p <= lonlyCap) lonly.push_back(p);
    else if (p <= PS) smallP.push_back(p);
    else largeP.push_back(p);
  }
  if (timingFrom || timingCount) {
    std::vector<u32> keep;
    for (u32 p : largeP)
      if (p >= timingFrom && (!timingCount || keep.size() < timingCount)) keep.push_back(p);
    largeP.swap(keep);
  }
  const int partial = (timingFrom || timingCount || skipBlocks) ? 1 : 0;
  W = lonly.empty() ? 0 : (int)(2 * lonly.back() - 1);
  HB = A - W;
  if (!smallP.empty() && (u64)smallP.back() > (1ull << (32 - A))) die("ps too large for packing");

  const u64 nbitsL = 1ull << A;
  lsum.assign(nbitsL, 0);
  {
    std::vector<u64> fu(N + 1, 0);
    for (int j = 1; j <= A; j++) fu[j] = mpz_get_ui(fact[j]);
    for (int k = 0; k < A; k++) {
      u64 half = 1ull << k;
      for (u64 i = 0; i < half; i++) lsum[i + half] = lsum[i] + fu[k + 1];
    }
  }
  auto deadOf = [&](u64 l) {
    for (u32 p : lonly) {
      u64 v = lsum[l];
#if BREAK == 1
      if (v % p == 0) return true;
#else
      if (v % p == 0 && v % ((u64)p * p) != 0) return true;
#endif
    }
    return false;
  };
  deadMask.assign(std::max<u64>(1, nbitsL / 64), 0);
  u64 deadCount = 0;
  for (u64 l = 0; l < nbitsL; l++)
    if (deadOf(l)) {
      deadMask[l >> 6] |= 1ull << (l & 63);
      deadCount++;
    }
  const u64 lowMaskW = (1ull << W) - 1;
  for (u64 l = 0; l < nbitsL; l++)
    if (deadOf(l) != deadOf(l & lowMaskW)) die("dead mask does not depend only on low bits");
  for (u64 i = 0; i < (1ull << W); i++)
    if (!deadOf(i)) aliveLow.push_back((u32)i);
  nAL = (u64)aliveLow.size() << HB;
  if (nAL + deadCount != nbitsL) die("alive count mismatch");
  TB = 4;
  while ((1ull << TB) < 2 * nAL) TB++;
  tableSize = 1ull << TB;
  tableLimit = tableSize + 4096;
  tableAlloc = tableLimit + 64;

  const u64 totalBits = 1ull << (N - 1);
  bitmapWords = std::max<u64>(1, totalBits / 64);
  bitmap = (u64*)calloc(bitmapWords, sizeof(u64));
  if (!bitmap) die("bitmap allocation");
  double t1 = now_s();

  sps.resize(smallP.size());
  parallel_for(smallP.size(), 16, [&](int, u64 s0, u64 s1) {
    std::vector<u64> lowq(1ull << W), highq(1ull << HB);
    std::vector<u64> fq(N + 1);
    for (u64 k = s0; k < s1; k++) {
      SmallPrime& sp = sps[k];
      sp.p = smallP[k];
      sp.p2 = sp.p * sp.p;
      u64 x = 1;
      for (int j = 1; j <= N; j++) {
        x = x * (u64)j % sp.p2;
        fq[j] = x;
      }
      sp.nf = fq[N];
      for (int b = 0; b < NR; b++) sp.rf[b] = fq[A + 1 + b];
      lowq[0] = 0;
      for (int kk = 0; kk < W; kk++) {
        u64 half = 1ull << kk;
        for (u64 i = 0; i < half; i++) lowq[i + half] = addm64(lowq[i], fq[kk + 1], sp.p2);
      }
      highq[0] = 0;
      for (int kk = 0; kk < HB; kk++) {
        u64 half = 1ull << kk;
        for (u64 i = 0; i < half; i++) highq[i + half] = addm64(highq[i], fq[W + 1 + kk], sp.p2);
      }
      sp.off.assign(sp.p + 1, 0);
      for (u64 h = 0; h < (1ull << HB); h++)
        for (u32 i : aliveLow) sp.off[addm64(lowq[i], highq[h], sp.p2) % sp.p + 1]++;
      for (u64 u = 0; u < sp.p; u++) sp.off[u + 1] += sp.off[u];
      std::vector<u32> fill(sp.off.begin(), sp.off.end() - 1);
      sp.ent.assign(nAL, 0);
      for (u64 h = 0; h < (1ull << HB); h++)
        for (u32 i : aliveLow) {
          u64 v = addm64(lowq[i], highq[h], sp.p2);
          u64 u = v % sp.p;
          u64 q = v / sp.p;
          u64 l = (u64)i | (h << W);
          sp.ent[fill[u]++] = (u32)(l | (q << A));
        }
    }
  });
  double t2 = now_s();

  std::vector<ThreadState> ts(threadsN);
  for (auto& s : ts) {
    s.lowp.assign(1ull << W, 0);
    s.lowq.assign(1ull << W, 0);
    s.highp.assign(1ull << HB, 0);
    s.highq.assign(1ull << HB, 0);
    s.tags.assign(tableAlloc, 0);
    s.ls.assign(tableAlloc, 0);
    s.rlowp.assign(4096, 0);
    s.rlowq.assign(4096, 0);
    s.tgt.assign(4096, 0);
    s.hpos.assign(4096, 0);
    s.bl.assign(4096, 0);
    s.bits.assign(std::max<u64>(1, nbitsL / 64), 0);
  }
  const u64 nLarge = largeP.size();
  const u64 progressStep = std::max<u64>(1, nLarge / 20);
  std::atomic<u64> nextReport{progressStep};
  parallel_for(nLarge, 64, [&](int t, u64 s0, u64 s1) {
    for (u64 k = s0; k < s1; k++) mitm_prime(largeP[k], ts[t]);
    u64 done = primesDone.fetch_add(s1 - s0) + (s1 - s0);
    u64 nr = nextReport.load();
    if (done >= nr && nextReport.compare_exchange_strong(nr, nr + progressStep)) {
      fprintf(stderr, "progress N=%d mitm %llu/%llu primes, %.1f s\n", N, (unsigned long long)done,
              (unsigned long long)nLarge, now_s() - t0);
    }
  });
  for (auto& s : ts) flush_kills(s);
  double t3 = now_s();

  for (auto& s : ts) {
    recs.insert(recs.end(), s.rec.begin(), s.rec.end());
    std::vector<std::pair<u64, u32>>().swap(s.rec);
  }
  std::sort(recs.begin(), recs.end());
  for (size_t i = 1; i < recs.size(); i++)
    if (recs[i] == recs[i - 1]) die("duplicate record");

  const u64 nBlocks = 1ull << NR;
  if (!skipBlocks)
    parallel_for(nBlocks, 16, [&](int t, u64 s0, u64 s1) {
      for (u64 r = s0; r < s1; r++) block_work(r, ts[t]);
    });
  double t4 = now_s();

  std::atomic<u64> endSurvivors{0}, endMismatch{0}, endDone{0};
  if (!skipBlocks && endChecks) {
    parallel_for(endChecks, 1, [&](int t, u64 s0, u64 s1) {
      for (u64 k = s0; k < s1; k++) {
        u64 z = (u64)N * 0x9E3779B97F4A7C15ull + (k + 1) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        z ^= z >> 31;
        u64 idx = z & (totalBits - 1);
        build_value(ts[t].tmp, idx);
        bool truthKilled = false;
        for (u32 q : primes) {
          if (mpz_divisible_ui_p(ts[t].tmp, q) && !mpz_divisible_ui_p(ts[t].tmp, (u64)q * q)) {
            truthKilled = true;
            break;
          }
        }
        bool progKilled = (bitmap[idx >> 6] >> (idx & 63)) & 1;
        if (!truthKilled) endSurvivors++;
        if (truthKilled != progKilled) {
          endMismatch++;
          bugCount++;
          fprintf(stderr, "endcheck mismatch idx=%llu truth=%d program=%d\n", (unsigned long long)idx, (int)truthKilled,
                  (int)progKilled);
        }
        endDone++;
      }
    });
  }
  double t6 = now_s();

  u64 C = 0, hits = 0, kills = 0, verified = 0, c1 = 0, sq = 0, cu = 0, other = 0, deepDone = 0, blockKills = 0;
  for (auto& s : ts) {
    C += s.surv;
    hits += s.hits;
    kills += s.kills;
    verified += s.verified;
    c1 += s.nCof1;
    sq += s.nSq;
    cu += s.nCube;
    other += s.nOther;
    deepDone += s.deepDone;
    blockKills += s.blockKills;
  }
  std::sort(founds.begin(), founds.end(), [](const Found& x, const Found& y) { return x.idx < y.idx; });
  for (auto& f : founds) {
    std::string set;
    for (int j = 1; j < N; j++)
      if ((f.idx >> (j - 1)) & 1) set += std::to_string(j) + ",";
    set += std::to_string(N);
    printf("FOUND N=%d idx=%llu value=%s set={%s} kind=%s\n", N, (unsigned long long)f.idx, f.value.c_str(),
           set.c_str(), f.kind.c_str());
  }
  printf(
      "SUMMARY N=%d partial=%d break=%d a=%d nR=%d W=%d ps=%llu B=%llu P=%llu fifth_power_ok=%d primes=%zu lonly=%zu small=%zu "
      "large=%zu aliveL=%llu deadL=%llu C=%llu found=%zu cof1=%llu square=%llu cube=%llu other=%llu mitm_hits=%llu "
      "mitm_kills=%llu block_kills=%llu records=%zu verified_events=%llu deep_checked=%llu endcheck=%llu endcheck_survivors=%llu endcheck_mismatch=%llu bugs=%llu "
      "t_setup=%.2f t_lists=%.2f t_mitm=%.2f t_blocks=%.2f t_endcheck=%.2f t_total=%.2f threads=%d\n",
      N, partial, BREAK, A, NR, W, (unsigned long long)PS, (unsigned long long)B, (unsigned long long)P, fifthOk ? 1 : 0,
      primes.size(), lonly.size(), smallP.size(), largeP.size(), (unsigned long long)nAL,
      (unsigned long long)deadCount, (unsigned long long)C, founds.size(), (unsigned long long)c1,
      (unsigned long long)sq, (unsigned long long)cu, (unsigned long long)other, (unsigned long long)hits,
      (unsigned long long)kills, (unsigned long long)blockKills, recs.size(), (unsigned long long)verified,
      (unsigned long long)deepDone, (unsigned long long)endDone.load(), (unsigned long long)endSurvivors.load(),
      (unsigned long long)endMismatch.load(), (unsigned long long)bugCount.load(), t1 - t0, t2 - t1, t3 - t2, t4 - t3,
      t6 - t4, t6 - t0, threadsN);
  return 0;
}
