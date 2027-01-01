#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <omp.h>
#include <parallel/algorithm>

#ifndef BREAK
#define BREAK 0
#endif

using u64 = uint64_t;
using u32 = uint32_t;
using u16 = uint16_t;
using u8 = uint8_t;
using u128 = unsigned __int128;

static double wall() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

[[noreturn]] static void die(const char* msg, u64 v = 0) {
  fprintf(stderr, "FATAL: %s %llu\n", msg, (unsigned long long)v);
  fflush(stdout);
  exit(2);
}

static u64 isqrt_u64(u64 n) {
  u64 r = (u64)std::sqrt((long double)n);
  while (r > 0 && r * r > n) --r;
  while ((r + 1) * (r + 1) <= n) ++r;
  return r;
}

struct Mont {
  u64 n, ninv, one, minus_one, r2;
  explicit Mont(u64 modulus) : n(modulus) {
    u64 x = n;
    for (int i = 0; i < 5; ++i) x *= 2 - n * x;
    ninv = 0 - x;
    one = (0 - n) % n;
    minus_one = n - one;
    r2 = (u64)((u128)one * one % n);
  }
  u64 redc(u128 t) const {
    u64 m = (u64)t * ninv;
    u64 r = (u64)((t + (u128)m * n) >> 64);
    return r >= n ? r - n : r;
  }
  u64 mul(u64 a, u64 b) const { return redc((u128)a * b); }
  u64 to(u64 a) const { return mul(a % n, r2); }
};

static bool strong_probable_prime(const Mont& M, u64 base, u64 d, int s) {
  u64 reduced = base % M.n;
  if (reduced == 0) return true;
  u64 b = M.to(reduced), x = M.one;
  for (int i = 63 - __builtin_clzll(d); i >= 0; --i) {
    x = M.mul(x, x);
    if ((d >> i) & 1) x = M.mul(x, b);
  }
  if (x == M.one || x == M.minus_one) return true;
  for (int i = 1; i < s; ++i) {
    x = M.mul(x, x);
    if (x == M.minus_one) return true;
    if (x == M.one) return false;
  }
  return false;
}

static const u64 kSmallPrimes[12] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};

static int bases_needed(u64 n) {
  if (n < 2047ULL) return 1;
  if (n < 1373653ULL) return 2;
  if (n < 25326001ULL) return 3;
  if (n < 3215031751ULL) return 4;
  if (n < 2152302898747ULL) return 5;
  if (n < 3474749660383ULL) return 6;
  if (n < 341550071728321ULL) return 7;
  if (n < 3825123056546413051ULL) return 9;
  return 12;
}

static bool is_prime_u64(u64 n) {
  if (n < 2) return false;
  for (u64 p : kSmallPrimes) {
    if (n == p) return true;
    if (n % p == 0) return false;
  }
  if (n < 41 * 41) return true;
  if (n >= (1ULL << 62)) die("is_prime_u64: n too large", n);
  u64 d = n - 1;
  int s = __builtin_ctzll(d);
  d >>= s;
  int nb = bases_needed(n);
#if BREAK == 6
  nb = 1;
#endif
  Mont M(n);
  for (int i = 0; i < nb; ++i)
    if (!strong_probable_prime(M, kSmallPrimes[i], d, s)) return false;
  return true;
}

struct Config {
  int H = 0;
  u64 B = 0;
  int jd = 2;
  u64 seg = 786432;
  u64 w0 = 6291456;
  int dump_from = 0;
  std::string prefix = "out";
  int print_limit = 50;
};

struct HSieveResult {
  std::vector<u64> counts;
  std::vector<u64> top;
};

static HSieveResult height_sieve(const Config& cfg, const std::vector<u64>& Y) {
  const int jd = cfg.jd;
  const u64 L = Y[jd];
  const u64 SEG = cfg.seg;
  const u64 W0 = cfg.w0;
  const u64 TL = L / 2;
  HSieveResult res;
  res.counts.assign(jd + 1, 0);
  if (SEG % 12 != 0 || W0 % SEG != 0 || W0 < 2 * SEG) die("bad seg/w0");
  const u64 Lr = ((L + 1 + SEG - 1) / SEG) * SEG;
  if (isqrt_u64(Lr) + 2 >= W0) die("w0 too small for L", L);

  const u64 tbytes = TL / 6 + 2;
  u8* T = (u8*)calloc(tbytes, 1);
  if (!T) die("calloc table", tbytes);
  auto getT = [&](u64 n) -> u8 {
    u64 idx = n / 3;
    return (T[idx >> 1] >> ((idx & 1) << 2)) & 15;
  };
  auto setT = [&](u64 n, u8 h) {
    u64 idx = n / 3;
    T[idx >> 1] |= (u8)(h << ((idx & 1) << 2));
  };

  double t0 = wall();
  std::vector<u32> spf(W0, 0);
  for (u64 i = 2; i < W0; ++i)
    if (!spf[i])
      for (u64 j = i; j < W0; j += i)
        if (!spf[j]) spf[j] = (u32)i;
  std::vector<u8> Hs(W0, 0);
  Hs[2] = 1;
  for (u64 p = 3; p < W0; ++p) {
    if (spf[p] != p) continue;
    u64 m = p - 1;
    int h = 0;
    while (m > 1) {
      u64 r = spf[m];
      if (Hs[r] > h) h = Hs[r];
      while (m % r == 0) m /= r;
    }
    Hs[p] = (u8)std::min(15, h + 1);
  }
  for (u64 p = 2; p < W0 && p <= L; ++p) {
    if (spf[p] != p) continue;
    int hv = Hs[p];
    if (p >= 5 && p <= TL) setT(p, (u8)hv);
    for (int j = 1; j <= jd; ++j)
      if (p <= Y[j] && hv >= j) res.counts[j]++;
    if (hv >= jd && p <= Y[jd]) res.top.push_back(p);
  }
  std::vector<u64> bp;
  const u64 rmax = isqrt_u64(Lr) + 1;
  for (u64 r = 3; r <= rmax; ++r)
    if (spf[r] == r) bp.push_back(r);
  printf("hsieve: L=%llu table=%.2f GB base primes=%zu init %.1fs\n", (unsigned long long)L,
         tbytes / 1e9, bp.size(), wall() - t0);
  fflush(stdout);

  u64 A = W0;
  while (A < Lr) {
    u64 A2 = std::min((2 * A / SEG) * SEG, Lr);
    u64 nseg = (A2 - A) / SEG;
    std::vector<std::vector<u64>> outs(nseg);
    std::vector<u64> batch_counts(jd + 1, 0);
#pragma omp parallel
    {
      const u64 np = SEG / 2;
      std::vector<u8> isp(np), mh(np);
      std::vector<u64> rem(np);
      std::vector<u64> cnt(jd + 1, 0);
#pragma omp for schedule(dynamic, 1)
      for (u64 s = 0; s < nseg; ++s) {
        const u64 lo = A + s * SEG, hi = lo + SEG;
        memset(isp.data(), 1, np);
        for (u64 r : bp) {
          if (r * r >= hi) break;
          u64 start = std::max(lo + 1, r * r);
          u64 m = ((start + r - 1) / r) * r;
          if (!(m & 1)) m += r;
          for (; m < hi; m += 2 * r) isp[(m - lo - 1) >> 1] = 0;
        }
        for (u64 i = 0; i < np; ++i) {
          if (!isp[i]) continue;
          u64 x = lo + 2 * i;
          x >>= __builtin_ctzll(x);
          rem[i] = x;
          mh[i] = 1;
        }
        const u64 half = lo / 2;
        for (u64 r : bp) {
          if (r * r >= hi) break;
          u64 i = (r - half % r) % r;
          const u8 hr = Hs[r];
          for (; i < np; i += r) {
            if (!isp[i]) continue;
            u64 x = rem[i] / r;
            while (x % r == 0) x /= r;
            rem[i] = x;
            if (hr > mh[i]) mh[i] = hr;
          }
        }
        std::vector<u64>& out = outs[s];
        for (u64 i = 0; i < np; ++i) {
          if (!isp[i]) continue;
          const u64 n = lo + 1 + 2 * i;
          if (n > L) break;
          int h = mh[i];
          const u64 c = rem[i];
#if BREAK != 2
          if (c > 1) {
            int hc = getT(c);
            if (hc == 0) die("cofactor without height", c);
            if (hc > h) h = hc;
          }
#endif
          const int hv = std::min(15, h + 1);
          if (n <= TL) setT(n, (u8)hv);
          for (int j = 1; j <= jd; ++j) {
#if BREAK == 4
            if (n < Y[j] && hv >= j) cnt[j]++;
#else
            if (n <= Y[j] && hv >= j) cnt[j]++;
#endif
          }
#if BREAK == 4
          if (hv >= jd && n < Y[jd]) out.push_back(n);
#else
          if (hv >= jd) out.push_back(n);
#endif
        }
      }
#pragma omp critical
      for (int j = 1; j <= jd; ++j) batch_counts[j] += cnt[j];
    }
    for (int j = 1; j <= jd; ++j) res.counts[j] += batch_counts[j];
    for (auto& v : outs) res.top.insert(res.top.end(), v.begin(), v.end());
    printf("hsieve: batch [%llu,%llu) done, %.1fs, |top|=%zu\n", (unsigned long long)A,
           (unsigned long long)A2, wall() - t0, res.top.size());
    fflush(stdout);
    A = A2;
  }
  free(T);
  for (size_t i = 1; i < res.top.size(); ++i)
    if (res.top[i] <= res.top[i - 1]) die("hsieve output not increasing");
  return res;
}

struct SieveTables {
  std::vector<u32> primes;
  std::vector<std::vector<u16>> inv;
  u64 rmax = 0;
};

static SieveTables make_sieve_tables(u32 limit) {
  SieveTables st;
  std::vector<char> comp(limit + 1, 0);
  for (u32 i = 2; i <= limit; ++i) {
    if (comp[i]) continue;
    for (u64 j = (u64)i * i; j <= limit; j += i) comp[j] = 1;
    if (i >= 3) st.primes.push_back(i);
  }
  st.rmax = st.primes.back();
  st.inv.resize(st.primes.size());
  for (size_t t = 0; t < st.primes.size(); ++t) {
    u32 r = st.primes[t];
    st.inv[t].assign(r, 0);
    st.inv[t][1] = 1;
    for (u32 a = 2; a < r; ++a) st.inv[t][a] = (u16)((r - (u64)(r / a) * st.inv[t][r % a] % r) % r);
    for (u32 a = 1; a < r; ++a)
      if ((u64)a * st.inv[t][a] % r != 1) die("bad inverse table", r);
  }
  return st;
}

struct LevelStats {
  u64 candidates = 0, tested = 0, found = 0;
  int parts = 0;
};

static const u64 kBlock = 32768;
static const u64 kSieveMin = 512;

static void scan_q(u64 q, u64 klo, u64 khi, const SieveTables& st, std::vector<u64>& out,
                   u64& tested, std::vector<u8>& mark, std::vector<u64>& off) {
  const u64 tq = 2 * q;
  u64 kdirect_end = std::min(khi, (st.rmax - 1) / tq);
  for (u64 k = klo; k <= kdirect_end; ++k) {
    u64 c = 1 + tq * k;
    ++tested;
    if (is_prime_u64(c)) out.push_back(c);
  }
  u64 ks = std::max(klo, kdirect_end + 1);
  if (ks > khi) return;
  if (khi - ks + 1 < kSieveMin) {
    for (u64 k = ks; k <= khi; ++k) {
      u64 c = 1 + tq * k;
      ++tested;
      if (is_prime_u64(c)) out.push_back(c);
    }
    return;
  }
  const size_t nr = st.primes.size();
  for (size_t t = 0; t < nr; ++t) {
    u64 r = st.primes[t];
    u64 a = tq % r;
    if (a == 0) {
      off[t] = UINT64_MAX;
      continue;
    }
    u64 iv = st.inv[t][a];
#if BREAK == 5
    u64 kr = iv % r;
#else
    u64 kr = (r - iv) % r;
#endif
    off[t] = (kr + r - ks % r) % r;
  }
  for (u64 kb = ks; kb <= khi; kb += kBlock) {
    u64 len = std::min(kBlock, khi - kb + 1);
    memset(mark.data(), 0, len);
    for (size_t t = 0; t < nr; ++t) {
      if (off[t] == UINT64_MAX) continue;
      u64 r = st.primes[t];
      u64 x = off[t];
      for (; x < len; x += r) mark[x] = 1;
      off[t] = x - len;
    }
    for (u64 x = 0; x < len; ++x) {
      if (mark[x]) continue;
      u64 c = 1 + tq * (kb + x);
      ++tested;
      if (is_prime_u64(c)) out.push_back(c);
    }
  }
}

static std::vector<u64> sparse_level(const std::vector<u64>& S, u64 Y, const SieveTables& st,
                                     LevelStats& ls) {
  std::vector<u64> result;
  if (S.empty() || Y < 3) return result;
  long double total = 0;
  for (u64 q : S) {
    if (2 * q + 1 > Y) break;
    total += (long double)((Y - 1) / (2 * q));
  }
  ls.candidates = (u64)total;
  int P = (int)(total / 4e9L) + 1;
  ls.parts = P;
  for (int t = 0; t < P; ++t) {
    const u64 e0 = (u64)((u128)Y * t / P), e1 = (u64)((u128)Y * (t + 1) / P);
    if (e1 < 3) continue;
    const u64 qmax = (e1 - 1) / 2;
    const size_t nq = std::upper_bound(S.begin(), S.end(), qmax) - S.begin();
    const u64 heavy_q = std::max<u64>(1, (e1 - e0) / (2 * 16384));
    const size_t nheavy = std::upper_bound(S.begin(), S.begin() + nq, heavy_q) - S.begin();
    std::vector<std::vector<u64>> outs(omp_get_max_threads());
    u64 tested_total = 0;
#pragma omp parallel reduction(+ : tested_total)
    {
      std::vector<u64>& out = outs[omp_get_thread_num()];
      std::vector<u8> mark(kBlock);
      std::vector<u64> off(st.primes.size());
      u64 tested = 0;
      auto handle = [&](size_t idx) {
        const u64 q = S[idx];
        const u64 tq = 2 * q;
        u64 klo = e0 == 0 ? 1 : (e0 - 1) / tq + 1;
#if BREAK == 3
        u64 khi = (e1 - 2) / tq;
#else
        u64 khi = (e1 - 1) / tq;
#endif
#if BREAK == 1
        klo = std::max<u64>(klo, 2);
#endif
        if (klo <= khi) scan_q(q, klo, khi, st, out, tested, mark, off);
      };
#pragma omp for schedule(dynamic, 1) nowait
      for (size_t idx = 0; idx < nheavy; ++idx) handle(idx);
#pragma omp for schedule(dynamic, 4096)
      for (size_t idx = nheavy; idx < nq; ++idx) handle(idx);
      tested_total += tested;
    }
    size_t tot = 0;
    for (auto& v : outs) tot += v.size();
    std::vector<u64> part;
    part.reserve(tot);
    for (auto& v : outs) {
      part.insert(part.end(), v.begin(), v.end());
      std::vector<u64>().swap(v);
    }
    ls.found += tot;
    ls.tested += tested_total;
    __gnu_parallel::sort(part.begin(), part.end());
    part.erase(std::unique(part.begin(), part.end()), part.end());
    for (u64 c : part)
      if (c <= e0 || c > e1) die("candidate outside its part", c);
    result.insert(result.end(), part.begin(), part.end());
  }
  return result;
}

static void dump(const Config& cfg, int j, const std::vector<u64>& S) {
  std::string fn = cfg.prefix + "_S" + std::to_string(j) + ".txt";
  FILE* f = fopen(fn.c_str(), "w");
  if (!f) die("cannot open dump file");
  for (u64 x : S) fprintf(f, "%llu\n", (unsigned long long)x);
  fclose(f);
}

static int self_test(u64 limit) {
  std::vector<char> comp(limit + 1, 0);
  u64 bad = 0, np = 0;
  for (u64 i = 2; i <= limit; ++i) {
    bool p = !comp[i];
    if (p) {
      ++np;
      for (u64 j = i * i; j <= limit; j += i) comp[j] = 1;
    }
    if (p != is_prime_u64(i)) ++bad;
  }
  printf("self_test: n<=%llu primes=%llu mismatches=%llu\n", (unsigned long long)limit,
         (unsigned long long)np, (unsigned long long)bad);
  const u64 psp[] = {2047ULL, 1373653ULL, 25326001ULL, 3215031751ULL, 2152302898747ULL,
                     3474749660383ULL, 341550071728321ULL, 3825123056546413051ULL};
  for (u64 n : psp)
    printf("self_test: is_prime(%llu)=%d (composite expected)\n", (unsigned long long)n,
                      (int)is_prime_u64(n));
  const u64 pr[] = {2305843009213693951ULL, 2957807053316399ULL};
  for (u64 n : pr)
      printf("self_test: is_prime(%llu)=%d (prime expected)\n", (unsigned long long)n,
             (int)is_prime_u64(n));
  return bad == 0 ? 0 : 1;
}

int main(int argc, char** argv) {
  Config cfg;
  std::vector<std::string> pos;
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    auto next = [&]() -> std::string {
      if (i + 1 >= argc) die("missing value");
      return argv[++i];
    };
    if (a == "--seg") cfg.seg = std::stoull(next());
    else if (a == "--w0") cfg.w0 = std::stoull(next());
    else if (a == "--dump-from") cfg.dump_from = std::stoi(next());
    else if (a == "--prefix") cfg.prefix = next();
    else if (a == "--print") cfg.print_limit = std::stoi(next());
    else if (a == "--self-test") return self_test(std::stoull(next()));
    else pos.push_back(a);
  }
  if (pos.size() != 3) {
    fprintf(stderr, "usage: chains H B jd [--seg s] [--w0 w] [--dump-from j] [--prefix p]\n");
    return 1;
  }
  cfg.H = std::stoi(pos[0]);
  cfg.B = std::stoull(pos[1]);
  cfg.jd = std::stoi(pos[2]);
  if (cfg.H < 2 || cfg.jd < 2 || cfg.jd > cfg.H || cfg.jd > 14) die("need 2 <= jd <= min(H,14)");
  if (cfg.B >= (1ULL << 60)) die("B too large");
  std::vector<u64> Y(cfg.H + 1, 0);
  for (int j = 1; j <= cfg.H; ++j) Y[j] = cfg.B >> (cfg.H - j);
  printf("BREAK=%d H=%d B=%llu jd=%d seg=%llu w0=%llu threads=%d\n", BREAK, cfg.H,
         (unsigned long long)cfg.B, cfg.jd, (unsigned long long)cfg.seg,
         (unsigned long long)cfg.w0, omp_get_max_threads());
  fflush(stdout);
  double t0 = wall();
  std::vector<u64> N(cfg.H + 1, 0);
  HSieveResult hr = height_sieve(cfg, Y);
  for (int j = 1; j <= cfg.jd; ++j) N[j] = hr.counts[j];
  if (hr.top.size() != N[cfg.jd]) die("top size mismatch", hr.top.size());
  std::vector<u64> S = std::move(hr.top);
  printf("level %d: Y=%llu N=%llu (height sieve, %.1fs)\n", cfg.jd, (unsigned long long)Y[cfg.jd],
         (unsigned long long)N[cfg.jd], wall() - t0);
  fflush(stdout);
  if (cfg.dump_from && cfg.jd >= cfg.dump_from) dump(cfg, cfg.jd, S);
  SieveTables st = make_sieve_tables(4096);
  for (int j = cfg.jd + 1; j <= cfg.H; ++j) {
    double tl = wall();
    LevelStats ls;
    std::vector<u64> next = sparse_level(S, Y[j], st, ls);
    std::vector<u64>().swap(S);
    S = std::move(next);
    N[j] = S.size();
    printf("level %d: Y=%llu N=%llu candidates=%llu tested=%llu found=%llu parts=%d %.1fs\n", j,
           (unsigned long long)Y[j], (unsigned long long)N[j], (unsigned long long)ls.candidates,
           (unsigned long long)ls.tested, (unsigned long long)ls.found, ls.parts, wall() - tl);
    fflush(stdout);
    if (cfg.dump_from && j >= cfg.dump_from) dump(cfg, j, S);
  }
  printf("COUNTS");
  for (int j = 1; j <= cfg.H; ++j) printf(" %llu", (unsigned long long)N[j]);
  printf("\n");
  for (int j = 1; j <= cfg.H; ++j)
    printf("N %d %llu %llu\n", j, (unsigned long long)Y[j], (unsigned long long)N[j]);
  printf("TOP %zu:", S.size());
  for (size_t i = 0; i < S.size() && (int)i < cfg.print_limit; ++i)
    printf(" %llu", (unsigned long long)S[i]);
  printf("\n");
  printf("total %.1fs\n", wall() - t0);
  return 0;
}
