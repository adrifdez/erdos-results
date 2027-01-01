#include <gmp.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using u64 = uint64_t;
using u32 = uint32_t;
using u128 = unsigned __int128;

[[noreturn]] static void fail(const std::string& msg) {
  fprintf(stderr, "FATAL %s\n", msg.c_str());
  exit(2);
}

static void require(bool condition, const std::string& msg) {
  if (!condition) fail(msg);
}

static std::string mpz_to_string(const mpz_t v) {
  char* raw = mpz_get_str(nullptr, 10, v);
  std::string s(raw);
  void (*freefunc)(void*, size_t);
  mp_get_memory_functions(nullptr, nullptr, &freefunc);
  freefunc(raw, strlen(raw) + 1);
  return s;
}

struct Mpz {
  mpz_t v;
  Mpz() { mpz_init(v); }
  explicit Mpz(const std::string& s) {
    require(mpz_init_set_str(v, s.c_str(), 10) == 0, "bad integer " + s);
  }
  Mpz(const Mpz& o) { mpz_init_set(v, o.v); }
  Mpz& operator=(const Mpz& o) {
    mpz_set(v, o.v);
    return *this;
  }
  ~Mpz() { mpz_clear(v); }
  std::string str() const { return mpz_to_string(v); }
};

static u64 fnv1a(const std::string& s) {
  u64 h = 1469598103934665603ULL;
  for (unsigned char ch : s) {
    h ^= ch;
    h *= 1099511628211ULL;
  }
  return h;
}

static std::string hex64(u64 v) {
  char buf[32];
  snprintf(buf, sizeof buf, "%016llx", (unsigned long long)v);
  return buf;
}

static int env_threads() {
  const char* t = getenv("THREADS");
  int n = t ? atoi(t) : 20;
  return n < 1 ? 1 : n;
}

static void write_atomic(const std::string& path, const std::string& content) {
  static std::atomic<u64> counter{0};
  std::string tmp = path + ".tmp." + std::to_string(getpid()) + "." + std::to_string(counter++);
  int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  require(fd >= 0, "cannot create " + tmp);
  size_t done = 0;
  while (done < content.size()) {
    ssize_t w = write(fd, content.data() + done, content.size() - done);
    require(w > 0, "write failed " + tmp);
    done += size_t(w);
  }
  require(fsync(fd) == 0, "fsync failed " + tmp);
  close(fd);
  require(rename(tmp.c_str(), path.c_str()) == 0, "rename failed " + path);
}

static bool finished_file(const std::string& path, const std::string& tag) {
  std::ifstream in(path);
  if (!in) return false;
  std::string line, last;
  bool tag_ok = false;
  while (std::getline(in, line)) {
    if (line == "tag " + tag) tag_ok = true;
    if (!line.empty()) last = line;
  }
  return tag_ok && last == "end";
}

static void make_dir(const std::string& path) {
  std::string cur;
  std::stringstream ss(path);
  std::string part;
  if (!path.empty() && path[0] == '/') cur = "/";
  while (std::getline(ss, part, '/')) {
    if (part.empty()) continue;
    cur += part + "/";
    mkdir(cur.c_str(), 0755);
  }
}

using Options = std::map<std::string, std::string>;

static Options parse_options(int argc, char** argv, int first) {
  Options o;
  for (int i = first; i < argc; i++) {
    std::string a = argv[i];
    require(a.rfind("--", 0) == 0, "bad option " + a);
    std::string key = a.substr(2);
    if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) {
      o[key] = argv[++i];
    } else {
      o[key] = "1";
    }
  }
  return o;
}

static std::string opt(const Options& o, const std::string& key, const std::string& dflt) {
  auto it = o.find(key);
  return it == o.end() ? dflt : it->second;
}

struct Params {
  std::map<std::string, std::string> kv;
  std::vector<std::pair<int, std::string>> dq;
  std::string get(const std::string& key) const {
    auto it = kv.find(key);
    require(it != kv.end(), "missing parameter " + key);
    return it->second;
  }
};

static Params read_params(const std::string& path) {
  Params p;
  std::ifstream in(path);
  require(bool(in), "cannot read " + path);
  std::string key;
  while (in >> key) {
    if (key == "DQ") {
      int e;
      std::string c;
      in >> e >> c;
      p.dq.push_back({e, c});
    } else {
      std::string v;
      in >> v;
      p.kv[key] = v;
    }
  }
  return p;
}

struct FastMod {
  u64 p;
  u64 m;
};

static FastMod make_fastmod(u64 p) { return {p, u64(((u128)1 << 64) / p) + 1}; }

static inline u64 fmod64(u64 x, const FastMod& f) {
  u64 q = u64(((u128)x * f.m) >> 64);
  return x - q * f.p;
}

static u64 inverse_mod(u64 a, u64 p) {
  int64_t t = 0, nt = 1, r = int64_t(p), nr = int64_t(a % p);
  while (nr != 0) {
    int64_t q = r / nr;
    int64_t tmp = t - q * nt;
    t = nt;
    nt = tmp;
    tmp = r - q * nr;
    r = nr;
    nr = tmp;
  }
  require(r == 1, "not invertible");
  return u64(t < 0 ? t + int64_t(p) : t);
}

static std::vector<u64> primes_upto(u64 n) {
  std::vector<uint8_t> s(n + 1, 1);
  std::vector<u64> out;
  for (u64 i = 2; i <= n; i++) {
    if (!s[i]) continue;
    out.push_back(i);
    for (u64 j = i * i; j <= n; j += i) s[j] = 0;
  }
  return out;
}

static std::vector<uint8_t> allowed_residues(int k, u64 p) {
  std::vector<uint8_t> square(p, 0);
  for (u64 a = 0; a < p; a++) square[a * a % p] = 1;
#ifdef BROKEN_ZERO
  square[0] = 0;
#endif
  std::vector<uint8_t> ok(p, 0);
  for (u64 x = 0; x < p; x++) {
    u64 v = 1;
    for (int j = 0; j < k; j++) v = v * ((x + u64(j)) % p) % p;
    ok[x] = square[(v + 1) % p];
  }
  return ok;
}

struct SievePrime {
  u64 p = 0;
  u64 count = 0;
  double score = 0;
  std::vector<uint8_t> ok;
};

struct Stage2Prime {
  u64 p;
  FastMod fm;
  u64 winv;
  std::vector<u64> words;
};

struct Stage3Prime {
  FastMod fm;
  std::vector<uint8_t> ok;
};

struct SievePlan {
  int k = 0;
  u64 xa = 1, xb = 0;
  std::vector<SievePrime> wheel, st2, st3;
  u64 W = 1;
  std::vector<u64> crt;
  std::vector<std::vector<u64>> wheel_residues;
  u64 nres = 1;
  std::vector<Stage2Prime> s2;
  std::vector<Stage3Prime> s3;
  u64 chunk_size = 1;
  u64 nchunks = 1;
  std::string tag;
  std::string description;
};

static SievePlan make_plan(int k, u64 xa, u64 xb, const Options& o) {
  SievePlan plan;
  plan.k = k;
  plan.xa = xa;
  plan.xb = xb;
  require(xa >= 1 && xb >= xa, "bad x range");
  u64 pmax = std::stoull(opt(o, "pmax", "6000"));
  size_t n2 = std::stoull(opt(o, "n2", "10"));
  size_t n3 = std::stoull(opt(o, "n3", "60"));
  size_t nwheel = std::stoull(opt(o, "nwheel", "4"));
  u64 wheel_pmax = std::stoull(opt(o, "wheel-pmax", "1000"));
  u64 st2_pmax = std::stoull(opt(o, "st2-pmax", "2048"));
  u64 wcap = std::max<u64>(1, xb / std::stoull(opt(o, "min-class-length", "4096")));
  require(pmax < 16384, "pmax too large for fmod64");
  require(xb < (u64(1) << 50), "x range too large for fmod64");
  std::vector<SievePrime> ranked;
  for (u64 p : primes_upto(pmax)) {
    if (p <= u64(k)) continue;
    SievePrime sp;
    sp.p = p;
    sp.ok = allowed_residues(k, p);
    for (uint8_t b : sp.ok) sp.count += b;
    sp.score = std::log(double(sp.count) / double(p)) / std::log(double(p));
    ranked.push_back(std::move(sp));
  }
  std::stable_sort(ranked.begin(), ranked.end(), [](const SievePrime& a, const SievePrime& b) {
    if (a.score != b.score) return a.score < b.score;
    return a.p < b.p;
  });
  std::vector<uint8_t> used(ranked.size(), 0);
  for (size_t i = 0; i < ranked.size() && plan.wheel.size() < nwheel; i++) {
    const SievePrime& sp = ranked[i];
    if (sp.p > wheel_pmax) continue;
    if ((u128)plan.W * sp.p > wcap) continue;
    plan.W *= sp.p;
    plan.wheel.push_back(sp);
    used[i] = 1;
  }
  for (size_t i = 0; i < ranked.size() && plan.st2.size() < n2; i++) {
    if (used[i] || ranked[i].p > st2_pmax) continue;
    plan.st2.push_back(ranked[i]);
    used[i] = 1;
  }
  for (size_t i = 0; i < ranked.size() && plan.st3.size() < n3; i++) {
    if (used[i]) continue;
    plan.st3.push_back(ranked[i]);
    used[i] = 1;
  }
  std::stable_sort(plan.st3.begin(), plan.st3.end(), [](const SievePrime& a, const SievePrime& b) {
    return a.count * b.p < b.count * a.p;
  });
  for (const SievePrime& w : plan.wheel) {
    u64 rest = plan.W / w.p;
    u64 e = u64((u128)rest * inverse_mod(rest % w.p, w.p) % plan.W);
    plan.crt.push_back(e);
    std::vector<u64> res;
    for (u64 a = 0; a < w.p; a++)
      if (w.ok[a]) res.push_back(a);
    plan.nres *= res.size();
    plan.wheel_residues.push_back(res);
  }
  for (const SievePrime& q : plan.st2) {
    Stage2Prime s;
    s.p = q.p;
    s.fm = make_fastmod(q.p);
    u64 wmod = plan.W % q.p;
    s.winv = inverse_mod(wmod, q.p);
    std::vector<uint8_t> pattern(q.p);
    for (u64 j = 0; j < q.p; j++) pattern[j] = q.ok[(j * wmod) % q.p];
    s.words.assign(q.p + 1, 0);
    for (u64 b = 0; b < 64 * q.p; b++)
      if (pattern[b % q.p]) s.words[b >> 6] |= u64(1) << (b & 63);
    s.words[q.p] = s.words[0];
    plan.s2.push_back(std::move(s));
  }
  for (const SievePrime& q : plan.st3) plan.s3.push_back({make_fastmod(q.p), q.ok});
  u64 target = std::stoull(opt(o, "chunks", "1024"));
  plan.chunk_size = std::max<u64>(1, (plan.nres + target - 1) / target);
  plan.nchunks = (plan.nres + plan.chunk_size - 1) / plan.chunk_size;
  std::ostringstream d;
  d << "k " << k << "\nxa " << xa << "\nxb " << xb << "\nW " << plan.W << "\nwheel_residues_total " << plan.nres
    << "\nchunk_size " << plan.chunk_size << "\nchunks " << plan.nchunks << "\n";
  auto list = [&](const char* name, const std::vector<SievePrime>& v) {
    d << name;
    for (const SievePrime& sp : v) d << " " << sp.p << ":" << sp.count;
    d << "\n";
  };
  list("wheel", plan.wheel);
  list("stage2", plan.st2);
  list("stage3", plan.st3);
  double frac = 1;
  for (const SievePrime& sp : plan.wheel) frac *= double(sp.count) / double(sp.p);
  d << "wheel_fraction " << frac << "\n";
  double frac2 = 1;
  for (const SievePrime& sp : plan.st2) frac2 *= double(sp.count) / double(sp.p);
  d << "stage2_fraction " << frac2 << "\n";
  double frac3 = 1;
  for (const SievePrime& sp : plan.st3) frac3 *= double(sp.count) / double(sp.p);
  d << "stage3_fraction " << frac3 << "\n";
  d << "expected_final_survivors " << double(xb - xa + 1) * frac * frac2 * frac3 << "\n";
  plan.description = d.str();
  std::string tagsrc = "sieve-v1\n" + plan.description;
#ifdef BROKEN_PHASE
  tagsrc += "broken-phase\n";
#endif
#ifdef BROKEN_ZERO
  tagsrc += "broken-zero\n";
#endif
  plan.tag = hex64(fnv1a(tagsrc));
  return plan;
}

static bool pk_plus_one_is_square(int k, u64 x) {
  Mpz P;
  mpz_set_ui(P.v, 1);
  for (int j = 0; j < k; j++) mpz_mul_ui(P.v, P.v, x + u64(j));
  mpz_add_ui(P.v, P.v, 1);
  return mpz_perfect_square_p(P.v) != 0;
}

struct ChunkResult {
  u64 residues = 0;
  u64 class_candidates = 0;
  u64 stage2_survivors = 0;
  u64 final_survivors = 0;
  u64 sum_stage2 = 0;
  u64 sumsq_stage2 = 0;
  std::vector<u64> survivors;
  std::vector<u64> listed_residues;
  bool list_residues = false;
};

static void sieve_residue(const SievePlan& plan, u64 index, std::vector<u64>& bits, ChunkResult& cr) {
  u64 rem = index;
  u128 acc = 0;
  for (size_t i = plan.wheel.size(); i-- > 0;) {
    u64 n = plan.wheel_residues[i].size();
    u64 a = plan.wheel_residues[i][rem % n];
    rem /= n;
    acc += (u128)a * plan.crt[i];
  }
  u64 r = u64(acc % plan.W);
  if (cr.list_residues) cr.listed_residues.push_back(r);
  const u64 W = plan.W;
  if (r > plan.xb) return;
  u64 jlo = plan.xa <= r ? 0 : (plan.xa - r + W - 1) / W;
  u64 jhi = (plan.xb - r) / W;
  cr.residues++;
  if (jlo > jhi) return;
  u64 nbits = jhi - jlo + 1;
  u64 nwords = (nbits + 63) / 64;
  bits.assign(nwords, ~u64(0));
  if (nbits % 64) bits[nwords - 1] = (u64(1) << (nbits % 64)) - 1;
  cr.class_candidates += nbits;
  for (const Stage2Prime& q : plan.s2) {
    u64 rq = fmod64(r, q.fm);
#ifdef BROKEN_PHASE
    u64 t = rq;
#else
    u64 t = fmod64(rq * q.winv, q.fm);
#endif
    t = fmod64(t + fmod64(jlo, q.fm), q.fm);
    u64 i = t >> 6;
    const unsigned s = unsigned(t & 63);
    const u64* pw = q.words.data();
    u64 w = 0;
    while (w < nwords) {
      u64 run = std::min<u64>(nwords - w, q.p - i);
      u64* dst = bits.data() + w;
      const u64* src = pw + i;
      for (u64 z = 0; z < run; z++) dst[z] &= (src[z] >> s) | ((src[z + 1] << 1) << (63 - s));
      w += run;
      i += run;
      if (i == q.p) i = 0;
    }
  }
  for (u64 w = 0; w < nwords; w++) {
    u64 v = bits[w];
    while (v) {
      unsigned u = unsigned(__builtin_ctzll(v));
      v &= v - 1;
      u64 x = r + (jlo + 64 * w + u) * W;
      cr.stage2_survivors++;
      cr.sum_stage2 += x;
      cr.sumsq_stage2 += x * x;
      bool pass = true;
      for (const Stage3Prime& p3 : plan.s3) {
        if (!p3.ok[fmod64(x, p3.fm)]) {
          pass = false;
          break;
        }
      }
      if (pass) {
        cr.final_survivors++;
        cr.survivors.push_back(x);
      }
    }
  }
}

static std::string chunk_path(const std::string& dir, u64 c) {
  char buf[64];
  snprintf(buf, sizeof buf, "/chunk_%06llu.txt", (unsigned long long)c);
  return dir + buf;
}

static int run_sieve(int k, u64 xa, u64 xb, const std::string& outdir, const Options& o) {
  SievePlan plan = make_plan(k, xa, xb, o);
  bool restrict_indices = o.count("index-begin") > 0;
  u64 index_begin = std::stoull(opt(o, "index-begin", "0"));
  u64 index_end = std::stoull(opt(o, "index-end", std::to_string(plan.nres)));
  bool list_residues = opt(o, "list-residues", "0") == "1";
  if (restrict_indices || list_residues)
    plan.tag += "-i" + std::to_string(index_begin) + "-" + std::to_string(index_end) + (list_residues ? "-r" : "");
  make_dir(outdir);
  write_atomic(outdir + "/plan.txt", "tag " + plan.tag + "\n" + plan.description + "end\n");
  fprintf(stderr, "%s", plan.description.c_str());
  if (opt(o, "plan-only", "0") == "1") return 0;
  u64 cfirst = std::stoull(opt(o, "chunk-begin", "0"));
  u64 clast = std::min<u64>(plan.nchunks, std::stoull(opt(o, "chunk-end", std::to_string(plan.nchunks))));
  int threads = env_threads();
  std::atomic<u64> next{cfirst};
  std::atomic<u64> done_count{0};
  auto t0 = std::chrono::steady_clock::now();
  auto worker = [&]() {
    std::vector<u64> bits;
    for (;;) {
      u64 c = next++;
      if (c >= clast) break;
      std::string path = chunk_path(outdir, c);
      if (finished_file(path, plan.tag)) continue;
      auto c0 = std::chrono::steady_clock::now();
      ChunkResult cr;
      u64 b = c * plan.chunk_size, e = std::min(plan.nres, b + plan.chunk_size);
      if (restrict_indices) {
        b = std::max(b, index_begin);
        e = std::min(e, index_end);
        if (b >= e) continue;
      }
      cr.list_residues = list_residues;
      for (u64 idx = b; idx < e; idx++) sieve_residue(plan, idx, bits, cr);
      std::sort(cr.survivors.begin(), cr.survivors.end());
      double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - c0).count();
      std::ostringstream out;
      out << "tag " << plan.tag << "\n";
      out << "chunk " << c << " index_begin " << b << " index_end " << e << "\n";
      out << "residues_enumerated " << (e - b) << "\n";
      out << "class_candidates " << cr.class_candidates << "\n";
      out << "stage2_survivors " << cr.stage2_survivors << " sum " << cr.sum_stage2 << " sumsq " << cr.sumsq_stage2
          << "\n";
      out << "final_survivors " << cr.final_survivors << "\n";
      for (u64 x : cr.survivors)
        out << "survivor x " << x << " square " << (pk_plus_one_is_square(k, x) ? 1 : 0) << "\n";
      for (u64 r : cr.listed_residues) out << "residue " << r << "\n";
      out << "seconds " << secs << "\n";
      out << "end\n";
      write_atomic(path, out.str());
      u64 dc = ++done_count;
      if (dc % 16 == 0) {
        double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        fprintf(stderr, "sieve chunks done this run %llu, elapsed %.1f s\n", (unsigned long long)dc, el);
      }
    }
  };
  std::vector<std::thread> pool;
  for (int t = 0; t < threads; t++) pool.emplace_back(worker);
  for (auto& th : pool) th.join();
  double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  fprintf(stderr, "sieve finished chunks [%llu, %llu) in %.2f s with %d threads\n", (unsigned long long)cfirst,
          (unsigned long long)clast, el, threads);
  return 0;
}

struct U3 {
  u64 a0, a1, a2;
};

static inline bool lt3(const U3& x, const U3& y) {
  if (x.a2 != y.a2) return x.a2 < y.a2;
  if (x.a1 != y.a1) return x.a1 < y.a1;
  return x.a0 < y.a0;
}

static inline U3 add3(const U3& x, u128 v) {
  U3 r;
  u128 s0 = (u128)x.a0 + u64(v);
  r.a0 = u64(s0);
  u128 s1 = (u128)x.a1 + u64(v >> 64) + u64(s0 >> 64);
  r.a1 = u64(s1);
  r.a2 = x.a2 + u64(s1 >> 64);
  return r;
}

static inline U3 sub3(const U3& x, u128 v) {
  U3 r;
  u64 v0 = u64(v), v1 = u64(v >> 64);
  r.a0 = x.a0 - v0;
  u64 b0 = x.a0 < v0;
  u128 t1 = (u128)x.a1 - v1 - b0;
  r.a1 = u64(t1);
  u64 b1 = (x.a1 < v1) || (x.a1 == v1 && b0);
  r.a2 = x.a2 - b1;
  return r;
}

static inline U3 l_times_square(u64 l, u64 X) {
  u128 sq = (u128)X * X;
  u128 p0 = (u128)l * u64(sq);
  u128 p1 = (u128)l * u64(sq >> 64) + u64(p0 >> 64);
#ifdef BROKEN_TRUNC128
  return {u64(p0), u64(p1), 0};
#else
  return {u64(p0), u64(p1), u64(p1 >> 64)};
#endif
}

static U3 mpz_to_u3(const mpz_t v) {
  require(mpz_sgn(v) >= 0 && mpz_sizeinbase(v, 2) <= 192, "value does not fit 192 bits");
  U3 r{0, 0, 0};
  size_t count = 0;
  u64 limbs[4] = {0, 0, 0, 0};
  mpz_export(limbs, &count, -1, sizeof(u64), 0, 0, v);
  r.a0 = limbs[0];
  r.a1 = limbs[1];
  r.a2 = limbs[2];
  return r;
}

struct LoopSetup {
  int k = 0;
  u64 D = 1;
  Mpz Lo, Hi;
  U3 lo3{}, hi3{};
  u64 lfast = 1;
  std::vector<Mpz> dq;
  u64 X1 = 0;
};

static void x_of_l_gmp(const LoopSetup& s, u64 l, mpz_t X, mpz_t T) {
  Mpz q, r;
  mpz_cdiv_q_ui(q.v, s.Lo.v, l);
  mpz_sqrtrem(X, r.v, q.v);
  if (mpz_sgn(r.v) != 0) mpz_add_ui(X, X, 1);
  mpz_mul(T, X, X);
  mpz_mul_ui(T, T, l);
}

struct Hit {
  u64 l;
  std::string X;
  std::string offset;
  int odd;
  int square;
  int l_matches;
  std::string x;
};

static Hit exact_hit_test(const LoopSetup& s, u64 l, const mpz_t X, const mpz_t T) {
  Hit h;
  h.l = l;
  h.X = mpz_to_string(X);
  Mpz off, F, X2, term, Y, rem, val, t;
  mpz_sub(off.v, T, s.Lo.v);
  h.offset = off.str();
  h.odd = mpz_odd_p(X) ? 1 : 0;
  int m = s.k / 2;
  mpz_mul(X2.v, X, X);
  mpz_set_ui(F.v, 1);
  for (int i = 1; i <= m; i++) {
    mpz_sub_ui(term.v, X2.v, u64(2 * i - 1) * u64(2 * i - 1));
    mpz_mul(F.v, F.v, term.v);
  }
  mpz_set_ui(t.v, 4);
  mpz_pow_ui(t.v, t.v, u64(m));
  mpz_add(F.v, F.v, t.v);
  h.square = mpz_perfect_square_p(F.v) ? 1 : 0;
  h.l_matches = -1;
  h.x = "-";
  if (h.square) {
    mpz_sqrt(Y.v, F.v);
    mpz_set_ui(val.v, 0);
    for (size_t i = 0; i < s.dq.size(); i++) {
      mpz_mul(val.v, val.v, X);
      mpz_add(val.v, val.v, s.dq[i].v);
    }
    mpz_submul_ui(val.v, Y.v, s.D);
    h.l_matches = mpz_cmp_ui(val.v, l) == 0 ? 1 : 0;
    if (h.odd) {
      mpz_sub_ui(t.v, X, u64(s.k - 1));
      mpz_fdiv_q_2exp(t.v, t.v, 1);
      h.x = t.str();
    }
  }
  return h;
}

struct BlockResult {
  u64 tested = 0, gmp_steps = 0, fast_steps = 0, fallbacks = 0, corrections = 0;
  u64 sumX = 0, sumR = 0;
  std::vector<Hit> hits;
  std::string final_X;
};

static bool window_hit_u3(const U3& T, const U3& hi) {
#ifdef BROKEN_WINDOW_STRICT
  return lt3(T, hi);
#else
  return !lt3(hi, T);
#endif
}

static bool window_hit_mpz(const mpz_t T, const mpz_t hi) {
#ifdef BROKEN_WINDOW_STRICT
  return mpz_cmp(T, hi) < 0;
#else
  return mpz_cmp(T, hi) <= 0;
#endif
}

static void run_block(const LoopSetup& s, u64 la, u64 lb, bool gmp_only, BlockResult& br) {
  Mpz X, T, tmp;
  const u64 limit = u64(1) << 62;
  const int max_steps = 64;
  bool have_prev = false;
  u64 Xprev = 0;
  for (u64 l = la; l <= lb; l++) {
    br.tested++;
    bool done = false;
    if (!gmp_only && have_prev && l >= s.lfast) {
      u64 d = Xprev / (2 * l);
      u64 Xc = Xprev - d;
      U3 Tc = l_times_square(l, Xc);
      int steps = 0;
      bool ok = true;
#ifndef BROKEN_NO_CORRECTION
      if (lt3(Tc, s.lo3)) {
        while (lt3(Tc, s.lo3)) {
          Tc = add3(Tc, (u128)l * (2 * Xc + 1));
          Xc++;
          if (++steps > max_steps) {
            ok = false;
            break;
          }
        }
      } else {
        for (;;) {
          U3 down = sub3(Tc, (u128)l * (2 * Xc - 1));
          if (lt3(down, s.lo3)) break;
          Tc = down;
          Xc--;
          if (++steps > max_steps) {
            ok = false;
            break;
          }
        }
      }
#endif
      if (ok) {
        br.fast_steps++;
        br.corrections += u64(steps);
        br.sumX += Xc;
        br.sumR += Tc.a0 - s.lo3.a0;
        if (window_hit_u3(Tc, s.hi3)) {
          mpz_set_ui(X.v, Xc);
          mpz_set_ui(T.v, Tc.a2);
          mpz_mul_2exp(T.v, T.v, 64);
          mpz_add_ui(T.v, T.v, Tc.a1);
          mpz_mul_2exp(T.v, T.v, 64);
          mpz_add_ui(T.v, T.v, Tc.a0);
          br.hits.push_back(exact_hit_test(s, l, X.v, T.v));
        }
        Xprev = Xc;
        done = true;
      } else {
        br.fallbacks++;
      }
    }
    if (!done) {
      x_of_l_gmp(s, l, X.v, T.v);
      br.gmp_steps++;
      require(mpz_cmp(T.v, s.Lo.v) >= 0, "gmp step lower check");
      mpz_mul_2exp(tmp.v, X.v, 1);
      mpz_sub_ui(tmp.v, tmp.v, 1);
      mpz_mul_ui(tmp.v, tmp.v, l);
      mpz_sub(tmp.v, T.v, tmp.v);
      require(mpz_cmp(tmp.v, s.Lo.v) < 0, "gmp step minimality check");
      br.sumX += mpz_get_ui(X.v);
      mpz_sub(tmp.v, T.v, s.Lo.v);
      br.sumR += mpz_get_ui(tmp.v);
      if (window_hit_mpz(T.v, s.Hi.v)) br.hits.push_back(exact_hit_test(s, l, X.v, T.v));
      if (mpz_cmp_ui(X.v, limit) < 0) {
        Xprev = mpz_get_ui(X.v);
        have_prev = true;
      } else {
        have_prev = false;
      }
    }
  }
  x_of_l_gmp(s, lb, X.v, T.v);
  br.final_X = X.str();
  if (!gmp_only && have_prev) require(mpz_cmp_ui(X.v, Xprev) == 0, "final X disagrees with GMP");
}

static std::string block_path(const std::string& dir, u64 b) {
  char buf[64];
  snprintf(buf, sizeof buf, "/block_%06llu.txt", (unsigned long long)b);
  return dir + buf;
}

static LoopSetup make_loop_setup(const Params& P, const Options& o) {
  LoopSetup s;
  s.k = std::stoi(P.get("k"));
  s.D = std::stoull(P.get("D"));
  s.X1 = std::stoull(P.get("X1"));
  s.Lo = Mpz(opt(o, "lo", P.get("Lo")));
  s.Hi = Mpz(opt(o, "hi", P.get("Hi")));
#ifdef BROKEN_LO_PLUS_ONE
  mpz_add_ui(s.Lo.v, s.Lo.v, 1);
#endif
  require(mpz_cmp(s.Lo.v, s.Hi.v) <= 0, "Lo > Hi");
  s.lo3 = mpz_to_u3(s.Lo.v);
  s.hi3 = mpz_to_u3(s.Hi.v);
  std::vector<std::pair<int, std::string>> dq = P.dq;
  std::sort(dq.begin(), dq.end(), [](auto& a, auto& b) { return a.first > b.first; });
  for (size_t i = 0; i < dq.size(); i++) {
    require(dq[i].first == int(dq.size() - 1 - i), "DQ exponents");
    s.dq.push_back(Mpz(dq[i].second));
  }
  Mpz X, T;
  u64 l = 1;
  for (;;) {
    x_of_l_gmp(s, l, X.v, T.v);
    Mpz bound;
    mpz_set_ui(bound.v, l);
    mpz_mul_ui(bound.v, bound.v, l);
    mpz_mul_ui(bound.v, bound.v, 4);
    if (mpz_cmp_ui(X.v, u64(1) << 62) < 0 && mpz_cmp(X.v, bound.v) < 0) break;
    l *= 2;
  }
  s.lfast = std::stoull(opt(o, "lfast", std::to_string(l)));
  return s;
}

static std::string loop_tag(const LoopSetup& s, u64 lbegin, u64 lend, u64 bsize) {
  std::ostringstream t;
  t << "lloop-v1\nk " << s.k << "\nLo " << s.Lo.str() << "\nHi " << s.Hi.str() << "\nl " << lbegin << " " << lend
    << "\nblock " << bsize << "\n";
#ifdef BROKEN_WINDOW_STRICT
  t << "broken-window\n";
#endif
#ifdef BROKEN_NO_CORRECTION
  t << "broken-correction\n";
#endif
#ifdef BROKEN_TRUNC128
  t << "broken-trunc\n";
#endif
#ifdef BROKEN_LO_PLUS_ONE
  t << "broken-lo\n";
#endif
  return hex64(fnv1a(t.str()));
}

static int run_lloop(const Params& P, const std::string& outdir, const Options& o) {
  LoopSetup s = make_loop_setup(P, o);
  u64 L = std::stoull(P.get("L"));
  u64 lbegin = std::stoull(opt(o, "l-begin", "1"));
  u64 lend = std::stoull(opt(o, "l-end", std::to_string(L)));
  u64 bsize = std::stoull(opt(o, "block", "536870912"));
  bool gmp_only = opt(o, "gmp-only", "0") == "1";
  require(lbegin >= 1 && lend >= lbegin && lend < (u64(1) << 40), "bad l range");
  std::string tag = loop_tag(s, lbegin, lend, bsize) + (gmp_only ? "g" : "f");
  u64 nblocks = (lend - lbegin) / bsize + 1;
  make_dir(outdir);
  std::ostringstream info;
  info << "tag " << tag << "\nk " << s.k << "\nLo " << s.Lo.str() << "\nHi " << s.Hi.str() << "\nl_begin " << lbegin
       << "\nl_end " << lend << "\nblock " << bsize << "\nblocks " << nblocks << "\nlfast " << s.lfast
       << "\ngmp_only " << (gmp_only ? 1 : 0) << "\nend\n";
  write_atomic(outdir + "/lplan.txt", info.str());
  fprintf(stderr, "%s", info.str().c_str());
  u64 bfirst = std::stoull(opt(o, "block-begin", "0"));
  u64 blast = std::min<u64>(nblocks, std::stoull(opt(o, "block-end", std::to_string(nblocks))));
  int threads = env_threads();
  std::atomic<u64> next{bfirst};
  std::atomic<u64> done_count{0};
  auto t0 = std::chrono::steady_clock::now();
  auto worker = [&]() {
    for (;;) {
      u64 b = next++;
      if (b >= blast) break;
      std::string path = block_path(outdir, b);
      if (finished_file(path, tag)) continue;
      u64 la = lbegin + b * bsize;
      u64 lb = std::min(lend, la + bsize - 1);
      auto c0 = std::chrono::steady_clock::now();
      BlockResult br;
      run_block(s, la, lb, gmp_only, br);
      double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - c0).count();
      std::ostringstream out;
      out << "tag " << tag << "\n";
      out << "block " << b << " l_begin " << la << " l_end " << lb << "\n";
      out << "tested " << br.tested << "\n";
      out << "gmp_steps " << br.gmp_steps << " fast_steps " << br.fast_steps << " fallbacks " << br.fallbacks
          << " corrections " << br.corrections << "\n";
      out << "sumX " << br.sumX << " sumR " << br.sumR << "\n";
      out << "final_X " << br.final_X << "\n";
      out << "hits " << br.hits.size() << "\n";
      for (const Hit& h : br.hits)
        out << "hit l " << h.l << " X " << h.X << " offset " << h.offset << " odd " << h.odd << " F_square "
            << h.square << " l_matches " << h.l_matches << " x " << h.x << "\n";
      out << "seconds " << secs << "\n";
      out << "end\n";
      write_atomic(path, out.str());
      u64 dc = ++done_count;
      if (dc % 8 == 0) {
        double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        fprintf(stderr, "l blocks done this run %llu, elapsed %.1f s\n", (unsigned long long)dc, el);
      }
    }
  };
  std::vector<std::thread> pool;
  for (int t = 0; t < threads; t++) pool.emplace_back(worker);
  for (auto& th : pool) th.join();
  double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  fprintf(stderr, "l loop finished blocks [%llu, %llu) in %.2f s with %d threads\n", (unsigned long long)bfirst,
          (unsigned long long)blast, el, threads);
  return 0;
}

static int run_xtest(const Params& P, const Options& o) {
  LoopSetup s = make_loop_setup(P, o);
  Mpz X(opt(o, "X", "0")), T;
  u64 l = std::stoull(opt(o, "l", "1"));
  mpz_mul(T.v, X.v, X.v);
  mpz_mul_ui(T.v, T.v, l);
  Hit h = exact_hit_test(s, l, X.v, T.v);
  printf("X %s odd %d F_square %d l_matches %d x %s\n", h.X.c_str(), h.odd, h.square, h.l_matches, h.x.c_str());
  return 0;
}

int main(int argc, char** argv) {
  if (argc < 2) {
    fprintf(stderr,
            "usage:\n"
            "  s388 sieve --k K --xa A --xb B --out DIR [--n2 N --n3 N --nwheel N --chunks N --plan-only]\n"
            "  s388 lloop --params FILE --out DIR [--l-begin A --l-end B --block N --lo V --hi V --gmp-only]\n"
            "  s388 xtest --params FILE --X X --l L\n"
            "THREADS sets the number of threads (default 20)\n");
    return 1;
  }
  std::string mode = argv[1];
  Options o = parse_options(argc, argv, 2);
  if (mode == "sieve") {
    int k = std::stoi(opt(o, "k", "0"));
    u64 xa = std::stoull(opt(o, "xa", "1"));
    u64 xb = std::stoull(opt(o, "xb", "0"));
    return run_sieve(k, xa, xb, opt(o, "out", "out/x"), o);
  }
  if (mode == "lloop") {
    Params P = read_params(opt(o, "params", ""));
    return run_lloop(P, opt(o, "out", "out/l"), o);
  }
  if (mode == "xtest") {
    Params P = read_params(opt(o, "params", ""));
    return run_xtest(P, o);
  }
  fail("unknown mode " + mode);
}
