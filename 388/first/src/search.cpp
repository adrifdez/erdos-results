#include <gmpxx.h>
#include <immintrin.h>

#include <algorithm>
#include <cerrno>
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
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef BROKEN
#define BROKEN 0
#endif

namespace {

constexpr int kBroken = BROKEN;
constexpr double kUnitRoundoff = 0x1p-53;
constexpr uint32_t kBlockWords = 2048;
constexpr uint32_t kPad = 8;
constexpr uint64_t kThetaBlock = 4096;

[[noreturn]] void fail(const std::string& message) {
    std::fprintf(stderr, "FATAL: %s\n", message.c_str());
    std::exit(2);
}

void require(bool condition, const std::string& message) {
    if (!condition) fail(message);
}

uint64_t env_u64(const char* name, uint64_t fallback) {
    const char* value = std::getenv(name);
    return value && *value ? std::strtoull(value, nullptr, 10) : fallback;
}

uint64_t to_u64(const mpz_class& value) {
    require(value >= 0 && mpz_sizeinbase(value.get_mpz_t(), 2) <= 64, "value does not fit in 64 bits");
    return mpz_get_ui(value.get_mpz_t());
}

struct Parameters {
    int k = 0;
    int m = 0;
    bool ell_enabled = false;
    bool full_range = false;
    mpz_class D, x1, X1, abs_c, abs_c1, eps_num, eps_den, M_num, M_den, L, U, W;
    uint64_t ell_lo = 0, ell_hi = 0, ell_max = 0, ell_dd_min = 0;
    uint64_t sieve_lo = 0, sieve_hi = 0, sieve_chunk = 0, ell_chunk = 0;
    double Lh = 0, Ll = 0;
    uint64_t K_eta = 0, K_sl = 0;
    std::string text;
};

Parameters read_parameters(const std::string& path) {
    std::ifstream input(path);
    require(input.good(), "cannot read parameter file " + path);
    std::map<std::string, std::string> values;
    std::string line;
    std::ostringstream text;
    while (std::getline(input, line)) {
        text << line << "\n";
        std::istringstream fields(line);
        std::string key, value;
        if (fields >> key >> value) values[key] = value;
    }
    auto get = [&](const std::string& key) -> const std::string& {
        auto it = values.find(key);
        require(it != values.end(), "missing parameter " + key);
        return it->second;
    };
    auto big = [&](const std::string& key) { return mpz_class(get(key), 10); };
    auto u64 = [&](const std::string& key) { return to_u64(big(key)); };
    Parameters p;
    p.text = text.str();
    p.k = static_cast<int>(u64("k"));
    p.ell_enabled = u64("ell_enabled") != 0;
    p.full_range = u64("full_range") != 0;
    p.x1 = big("x1");
    p.sieve_lo = u64("sieve_lo");
    p.sieve_hi = u64("sieve_hi");
    p.sieve_chunk = u64("sieve_chunk");
    if (!p.ell_enabled) return p;
    p.m = static_cast<int>(u64("m"));
    p.D = big("D");
    p.X1 = big("X1");
    p.abs_c = big("abs_c");
    p.abs_c1 = big("abs_c1");
    p.eps_num = big("eps_num");
    p.eps_den = big("eps_den");
    p.M_num = big("M_num");
    p.M_den = big("M_den");
    p.L = big("L");
    p.U = big("U");
    p.W = p.U - p.L;
    p.ell_lo = u64("ell_lo");
    p.ell_hi = u64("ell_hi");
    p.ell_max = u64("ell_max");
    p.ell_dd_min = u64("ell_dd_min");
    p.ell_chunk = u64("ell_chunk");
    p.Lh = std::strtod(get("Lh").c_str(), nullptr);
    p.Ll = std::strtod(get("Ll").c_str(), nullptr);
    p.K_eta = u64("K_eta");
    p.K_sl = u64("K_sl");
    return p;
}

mpz_class floor_div(const mpz_class& a, const mpz_class& b) {
    mpz_class q;
    mpz_fdiv_q(q.get_mpz_t(), a.get_mpz_t(), b.get_mpz_t());
    return q;
}

mpz_class ceil_div(const mpz_class& a, const mpz_class& b) {
    mpz_class q;
    mpz_cdiv_q(q.get_mpz_t(), a.get_mpz_t(), b.get_mpz_t());
    return q;
}

void validate(const Parameters& p) {
    require(p.k >= 4 && p.k % 2 == 0, "k must be even and >= 4");
    require(p.sieve_lo >= 1 && p.sieve_lo <= p.sieve_hi, "bad sieve range");
    require(p.sieve_hi < (uint64_t{1} << 62), "sieve range too large");
    require(p.sieve_chunk > 0, "bad sieve chunk");
    if (p.full_range) require(p.sieve_lo == 1 && mpz_class(p.sieve_hi) == p.x1, "full range needs sieve range [1, x1]");
    if (!p.ell_enabled) return;
    require(p.k % 4 == 0 && p.k >= 8 && p.m * 2 == p.k, "ell loop needs k divisible by 4, k >= 8");
    require(p.X1 == 2 * p.x1 + p.k - 1, "X1 != 2 x1 + k - 1");
    require(p.M_den > 0 && p.eps_den > 0 && p.D >= 1, "bad rationals");
    mpz_class expected_L = floor_div(p.M_num, p.M_den) + 1;
    require(p.L == expected_L, "L != floor(M) + 1");
    mpz_class upper_num = p.M_num * p.eps_den + p.D * p.eps_num * p.M_den;
    mpz_class upper_den = p.M_den * p.eps_den;
    require(p.U == ceil_div(upper_num, upper_den) - 1, "U != ceil(M + D eps) - 1");
    mpz_class expected_eps_num = 2 * p.abs_c1;
    mpz_class expected_eps_den = p.X1 * p.X1;
    if (p.full_range) {
        require(p.M_den == 1 && p.M_num == p.D * p.abs_c, "full range needs M = D |c|");
        require(p.eps_num * expected_eps_den == expected_eps_num * p.eps_den, "full range needs eps = 2|c'|/X1^2");
        require(p.ell_lo == 1, "full range needs ell_lo = 1");
        require(mpz_class(p.ell_hi) == floor_div(p.U, p.X1 * p.X1), "full range needs ell_hi = floor(U / X1^2)");
    }
    require(mpz_class(p.ell_max) == floor_div(p.U, p.X1 * p.X1), "ell_max != floor(U / X1^2)");
    require(p.W >= 0, "empty window");
    require(4 * p.L > p.W * p.W, "4L > W^2 fails: more than one X per ell possible");
    require(p.ell_lo >= 1 && p.ell_lo <= p.ell_hi, "bad ell range");
    require(p.ell_hi < (uint64_t{1} << 52), "ell too large for exact doubles");
    require(mpz_class(p.ell_hi) <= p.L, "ell_hi > L");
    mpz_class two120 = mpz_class(1) << 120;
    require(p.ell_dd_min >= 1 && mpz_class(p.ell_dd_min) * two120 >= p.L, "ell_dd_min too small");
    require(p.ell_dd_min == 1 || mpz_class(p.ell_dd_min - 1) * two120 < p.L, "ell_dd_min not minimal");
    mpq_class split_error = mpq_class(p.L) - mpq_class(p.Lh) - mpq_class(p.Ll);
    if (split_error < 0) split_error = -split_error;
    require(split_error * (mpz_class(1) << 106) <= p.L, "double-double split of L not within 2^-106 L");
    mpq_class high_error = mpq_class(p.L) - mpq_class(p.Lh);
    if (high_error < 0) high_error = -high_error;
    require(high_error * (mpz_class(1) << 53) <= p.L, "|L - Lh| > u L");
    mpq_class low_abs = mpq_class(p.Ll) < 0 ? mpq_class(-p.Ll) : mpq_class(p.Ll);
    require(low_abs * (mpz_class(1) << 106) <= mpq_class(p.L) * ((mpz_class(1) << 53) + 1), "|Ll| > u (1 + u) L");
    require(mpq_class(p.Lh) == mpq_class(mpz_class(p.Lh)), "Lh not an integer");
    require(p.K_eta >= 33 && p.K_sl >= 3, "prefilter constants below the proved values");
    require(p.ell_chunk > 0, "bad ell chunk");
}

mpz_class F_value(const Parameters& p, const mpz_class& X) {
    mpz_class X2 = X * X;
    mpz_class product = 1;
    for (int i = 1; i <= p.m; ++i) product *= X2 - (2 * i - 1) * (2 * i - 1);
    return product + (mpz_class(1) << (2 * p.m));
}

mpz_class P_plus_one(int k, uint64_t x) {
    mpz_class product = 1;
    mpz_class base(static_cast<unsigned long>(x));
    for (int i = 0; i < k; ++i) product *= base + i;
    return product + 1;
}

bool is_square(const mpz_class& value) {
    return value >= 0 && mpz_perfect_square_p(value.get_mpz_t()) != 0;
}

struct WindowResult {
    bool hit = false;
    mpz_class X;
};

WindowResult window_check(const Parameters& p, uint64_t ell) {
    WindowResult result;
    mpz_class q;
    mpz_cdiv_q_ui(q.get_mpz_t(), p.L.get_mpz_t(), ell);
    mpz_class root, remainder;
    mpz_sqrtrem(root.get_mpz_t(), remainder.get_mpz_t(), q.get_mpz_t());
    if (kBroken == 6) {
        result.X = root;
    } else {
        result.X = remainder == 0 ? root : root + 1;
    }
    mpz_class value = result.X * result.X * static_cast<unsigned long>(ell);
    if (kBroken != 6) {
        require(value >= p.L, "window_check: ell X^2 < L");
        mpz_class below = (result.X - 1) * (result.X - 1) * static_cast<unsigned long>(ell);
        require(below < p.L, "window_check: X not minimal");
    }
    result.hit = value >= p.L && value <= p.U;
    return result;
}

struct Hit {
    uint64_t ell;
    std::string X;
    bool odd;
    bool at_least_X1;
    bool F_square;
    bool P_square;
};

Hit describe_hit(const Parameters& p, uint64_t ell, const mpz_class& X) {
    Hit hit;
    hit.ell = ell;
    hit.X = X.get_str();
    hit.odd = mpz_odd_p(X.get_mpz_t()) != 0;
    hit.at_least_X1 = X >= p.X1;
    hit.F_square = is_square(F_value(p, X));
    hit.P_square = false;
    if (hit.F_square && hit.odd && X >= p.k + 1) {
        mpz_class x = (X - (p.k - 1)) / 2;
        if (mpz_sizeinbase(x.get_mpz_t(), 2) <= 63) hit.P_square = is_square(P_plus_one(p.k, to_u64(x)));
    }
    return hit;
}

struct DoubleDouble {
    double Lh, Ll, C3;
};

inline double dd_distance_scalar(double ell, const DoubleDouble& c) {
    double inv = 1.0 / ell;
    double qh = c.Lh * inv;
    double r = std::fma(-qh, ell, c.Lh);
    double t1 = kBroken == 3 ? r : r + c.Ll;
    double ql = t1 * inv;
    double sh = std::sqrt(qh);
    double e = std::fma(-sh, sh, qh);
    double t2 = e + ql;
    double w = ell * c.C3;
    double y = sh * w;
    double sl = t2 * y;
    double n = std::floor(sh);
    double g = (sh - n) + sl;
    double d = g - std::nearbyint(g);
    return std::fabs(d);
}

inline __m256d dd_distance_vector(__m256d ell, __m256d Lh, __m256d Ll, __m256d C3) {
    const __m256d one = _mm256_set1_pd(1.0);
    const __m256d sign = _mm256_set1_pd(-0.0);
    __m256d inv = _mm256_div_pd(one, ell);
    __m256d qh = _mm256_mul_pd(Lh, inv);
    __m256d r = _mm256_fnmadd_pd(qh, ell, Lh);
    __m256d t1 = kBroken == 3 ? r : _mm256_add_pd(r, Ll);
    __m256d ql = _mm256_mul_pd(t1, inv);
    __m256d sh = _mm256_sqrt_pd(qh);
    __m256d e = _mm256_fnmadd_pd(sh, sh, qh);
    __m256d t2 = _mm256_add_pd(e, ql);
    __m256d w = _mm256_mul_pd(ell, C3);
    __m256d y = _mm256_mul_pd(sh, w);
    __m256d sl = _mm256_mul_pd(t2, y);
    __m256d n = _mm256_round_pd(sh, _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC);
    __m256d g = _mm256_add_pd(_mm256_sub_pd(sh, n), sl);
    __m256d nearest = _mm256_round_pd(g, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
    return _mm256_andnot_pd(sign, _mm256_sub_pd(g, nearest));
}

double theta_for_block(const Parameters& p, uint64_t ell_start) {
    double ell = static_cast<double>(ell_start);
    double width = mpz_get_d(p.W.get_mpz_t());
    double window_part = width / (2.0 * std::sqrt(ell * p.Lh));
    if (kBroken == 2) return 0.5 * window_part;
    double a_max = std::sqrt(p.Lh / ell);
    double rounding_part = static_cast<double>(p.K_eta + p.K_sl) * kUnitRoundoff * kUnitRoundoff * a_max;
    double theta = 1.25 * (window_part + rounding_part) + 4.0 * kUnitRoundoff;
    require(theta < 0.25, "theta >= 1/4");
    return theta;
}

struct EllStats {
    uint64_t tested = 0;
    uint64_t exact = 0;
    uint64_t prefiltered = 0;
    uint64_t passes = 0;
    std::vector<Hit> hits;
};

void exact_ell(const Parameters& p, uint64_t ell, EllStats& stats) {
    WindowResult window = window_check(p, ell);
    if (window.hit) stats.hits.push_back(describe_hit(p, ell, window.X));
}

void dd_range(const Parameters& p, uint64_t lo, uint64_t hi, EllStats& stats) {
    DoubleDouble c{p.Lh, p.Ll, 1.0 / (2.0 * p.Lh)};
    const __m256d Lh = _mm256_set1_pd(c.Lh);
    const __m256d Ll = _mm256_set1_pd(c.Ll);
    const __m256d C3 = _mm256_set1_pd(c.C3);
    const __m256d step = _mm256_set1_pd(4.0);
    for (uint64_t block = lo; block <= hi; block += kThetaBlock) {
        uint64_t block_end = std::min(hi, block + kThetaBlock - 1);
        double theta = theta_for_block(p, block);
        const __m256d theta_v = _mm256_set1_pd(theta);
        uint64_t ell = block;
        __m256d ell_v = _mm256_set_pd(double(ell + 3), double(ell + 2), double(ell + 1), double(ell));
        for (; ell + 3 <= block_end; ell += 4) {
            __m256d d = dd_distance_vector(ell_v, Lh, Ll, C3);
            int mask = _mm256_movemask_pd(_mm256_cmp_pd(d, theta_v, _CMP_LE_OQ));
            if (mask) {
                for (int lane = 0; lane < 4; ++lane) {
                    if (mask & (1 << lane)) {
                        ++stats.passes;
                        exact_ell(p, ell + lane, stats);
                    }
                }
            }
            ell_v = _mm256_add_pd(ell_v, step);
        }
        for (; ell <= block_end; ++ell) {
            if (dd_distance_scalar(double(ell), c) <= theta) {
                ++stats.passes;
                exact_ell(p, ell, stats);
            }
        }
        stats.prefiltered += block_end - block + 1;
    }
}

EllStats run_ell_chunk(const Parameters& p, uint64_t lo, uint64_t hi) {
    EllStats stats;
    bool force_exact = env_u64("FORCE_EXACT", 0) != 0;
    uint64_t exact_end = force_exact ? hi : std::min(hi, p.ell_dd_min - 1);
    for (uint64_t ell = lo; ell <= exact_end && ell >= lo; ++ell) {
        exact_ell(p, ell, stats);
        ++stats.exact;
    }
    uint64_t dd_start = std::max(lo, force_exact ? hi + 1 : p.ell_dd_min);
    if (dd_start <= hi) dd_range(p, dd_start, hi, stats);
    stats.tested = stats.exact + stats.prefiltered;
    return stats;
}

uint64_t powmod(uint64_t base, uint64_t exponent, uint64_t modulus) {
    uint64_t result = 1 % modulus;
    base %= modulus;
    while (exponent) {
        if (exponent & 1) result = result * base % modulus;
        base = base * base % modulus;
        exponent >>= 1;
    }
    return result;
}

std::vector<uint8_t> residue_pattern(int k, uint32_t prime) {
    std::vector<uint8_t> ok(prime);
    for (uint32_t r = 0; r < prime; ++r) {
        uint64_t product = 1;
        for (int i = 0; i < k; ++i) product = product * ((r + i) % prime) % prime;
        uint64_t value = (product + 1) % prime;
        bool residue = powmod(value, (prime - 1) / 2, prime) == 1;
        ok[r] = kBroken == 4 ? residue : (value == 0 || residue);
    }
    return ok;
}

struct SievePrime {
    uint32_t prime = 0;
    uint32_t inverse64 = 0;
    uint32_t kept = 0;
    std::vector<uint64_t> words;
};

SievePrime count_sieve_prime(int k, uint32_t prime) {
    SievePrime sp;
    sp.prime = prime;
    for (uint8_t v : residue_pattern(k, prime)) sp.kept += v;
    return sp;
}

void build_sieve_words(int k, SievePrime& sp) {
    const uint32_t prime = sp.prime;
    std::vector<uint8_t> ok = residue_pattern(k, prime);
    std::vector<uint64_t> by_residue(prime, 0);
    for (uint32_t r = 0; r < prime; ++r) {
        uint64_t word = 0;
        for (uint32_t b = 0; b < 64; ++b)
            if (ok[(r + b) % prime]) word |= uint64_t{1} << b;
        by_residue[r] = word;
    }
    sp.words.resize(prime + kBlockWords + kPad);
    for (size_t i = 0; i < sp.words.size(); ++i) sp.words[i] = by_residue[(64 * i) % prime];
    sp.inverse64 = static_cast<uint32_t>(powmod(64 % prime, prime - 2, prime));
    require(uint64_t{sp.inverse64} * 64 % prime == 1, "bad inverse of 64");
}

bool is_prime_u32(uint32_t n) {
    if (n < 2) return false;
    for (uint32_t d = 2; d * d <= n; ++d)
        if (n % d == 0) return false;
    return true;
}

struct SieveConfig {
    std::vector<SievePrime> dense;
    std::vector<SievePrime> sparse;
    std::string description;
};

SieveConfig make_sieve_config(int k) {
    uint32_t dense_count = static_cast<uint32_t>(env_u64("SIEVE_DENSE", 14));
    uint32_t sparse_count = static_cast<uint32_t>(env_u64("SIEVE_SPARSE", 52));
    uint32_t dense_cap = static_cast<uint32_t>(env_u64("SIEVE_DENSE_CAP", 2048));
    uint32_t sparse_cap = static_cast<uint32_t>(env_u64("SIEVE_SPARSE_CAP", 8192));
    std::vector<SievePrime> candidates;
    for (uint32_t n = static_cast<uint32_t>(k) + 1; n <= sparse_cap; ++n)
        if (is_prime_u32(n)) candidates.push_back(count_sieve_prime(k, n));
    auto removal_order = [](const SievePrime& a, const SievePrime& b) {
        uint64_t left = uint64_t{a.prime - a.kept} * b.prime;
        uint64_t right = uint64_t{b.prime - b.kept} * a.prime;
        return left != right ? left > right : a.prime < b.prime;
    };
    std::sort(candidates.begin(), candidates.end(), removal_order);
    SieveConfig config;
    std::vector<bool> used(candidates.size(), false);
    for (size_t i = 0; i < candidates.size() && config.dense.size() < dense_count; ++i) {
        if (candidates[i].prime <= dense_cap) {
            config.dense.push_back(candidates[i]);
            used[i] = true;
        }
    }
    for (size_t i = 0; i < candidates.size() && config.sparse.size() < sparse_count; ++i) {
        if (!used[i]) config.sparse.push_back(candidates[i]);
    }
    require(!config.dense.empty(), "no dense sieve primes");
    for (auto* group : {&config.dense, &config.sparse})
        for (SievePrime& sp : *group) build_sieve_words(k, sp);
    std::ostringstream text;
    text << "dense";
    for (auto& sp : config.dense) text << " " << sp.prime << ":" << sp.kept;
    text << " | sparse";
    for (auto& sp : config.sparse) text << " " << sp.prime << ":" << sp.kept;
    config.description = text.str();
    return config;
}

struct SieveStats {
    uint64_t numbers = 0;
    uint64_t dense_survivor_words = 0;
    std::vector<std::pair<uint64_t, bool>> survivors;
};

uint32_t block_offset(const SievePrime& sp, uint64_t x_start) {
    uint64_t residue = (kBroken == 5 ? x_start + 1 : x_start) % sp.prime;
    return static_cast<uint32_t>(residue * sp.inverse64 % sp.prime);
}

SieveStats run_sieve_chunk(const Parameters& p, const SieveConfig& config, uint64_t lo, uint64_t hi) {
    SieveStats stats;
    alignas(32) static thread_local uint64_t out[kBlockWords + kPad];
    static thread_local uint32_t nonzero_groups[kBlockWords / 4 + 1];
    const size_t dense_count = config.dense.size();
    const size_t sparse_count = config.sparse.size();
    const size_t total = dense_count + sparse_count;
    std::vector<const SievePrime*> primes;
    for (const SievePrime& sp : config.dense) primes.push_back(&sp);
    for (const SievePrime& sp : config.sparse) primes.push_back(&sp);
    std::vector<uint32_t> offset(total), advance(total), modulus(total);
    std::vector<const uint64_t*> base(total);
    for (size_t t = 0; t < total; ++t) {
        offset[t] = block_offset(*primes[t], lo);
        advance[t] = kBlockWords % primes[t]->prime;
        modulus[t] = primes[t]->prime;
    }
    const uint64_t* const* dense_base = base.data();
    const uint64_t* const* sparse_base = base.data() + dense_count;
    for (uint64_t x_start = lo; x_start <= hi; x_start += 64 * uint64_t{kBlockWords}) {
        uint64_t span = std::min<uint64_t>(64 * uint64_t{kBlockWords}, hi - x_start + 1);
        uint32_t words = static_cast<uint32_t>((span + 63) / 64);
        uint32_t vector_words = (words + 3) & ~uint32_t{3};
        for (size_t t = 0; t < total; ++t) base[t] = primes[t]->words.data() + offset[t];
        uint32_t group_count = 0;
        for (uint32_t i = 0; i < vector_words; i += 4) {
            __m256i v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(dense_base[0] + i));
            for (size_t t = 1; t < dense_count; ++t)
                v = _mm256_and_si256(v, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(dense_base[t] + i)));
            _mm256_store_si256(reinterpret_cast<__m256i*>(out + i), v);
            if (!_mm256_testz_si256(v, v)) nonzero_groups[group_count++] = i;
        }
        if (span % 64) out[words - 1] &= (uint64_t{1} << (span % 64)) - 1;
        for (uint32_t g = 0; g < group_count; ++g) {
            uint32_t group_end = std::min(words, nonzero_groups[g] + 4);
            for (uint32_t i = nonzero_groups[g]; i < group_end; ++i) {
                uint64_t w = out[i];
                if (!w) continue;
                ++stats.dense_survivor_words;
                for (size_t t = 0; t < sparse_count && w; ++t) w &= sparse_base[t][i];
                while (w) {
                    int bit = __builtin_ctzll(w);
                    w &= w - 1;
                    uint64_t x = x_start + 64 * uint64_t{i} + static_cast<uint64_t>(bit);
                    stats.survivors.emplace_back(x, is_square(P_plus_one(p.k, x)));
                }
            }
        }
        for (size_t t = 0; t < total; ++t) {
            offset[t] += advance[t];
            if (offset[t] >= modulus[t]) offset[t] -= modulus[t];
        }
        stats.numbers += span;
    }
    return stats;
}

struct Chunk {
    char kind;
    uint64_t index;
    uint64_t lo;
    uint64_t hi;
};

std::string chunk_name(const Chunk& c) {
    char name[64];
    std::snprintf(name, sizeof name, "%c_%07llu", c.kind, static_cast<unsigned long long>(c.index));
    return name;
}

std::vector<Chunk> build_chunks(const Parameters& p, bool want_sieve, bool want_ell) {
    std::vector<Chunk> chunks;
    if (want_ell && p.ell_enabled) {
        uint64_t last = p.ell_hi - (kBroken == 1 ? 1 : 0);
        uint64_t index = 0;
        for (uint64_t lo = p.ell_lo; lo <= last; lo += p.ell_chunk) {
            uint64_t hi = std::min(last, lo + p.ell_chunk - 1);
            chunks.push_back({'l', index++, lo, hi});
            if (hi == last) break;
        }
    }
    if (want_sieve) {
        uint64_t index = 0;
        for (uint64_t lo = p.sieve_lo; lo <= p.sieve_hi; lo += p.sieve_chunk) {
            uint64_t hi = std::min(p.sieve_hi, lo + p.sieve_chunk - 1);
            chunks.push_back({'s', index++, lo, hi});
            if (hi == p.sieve_hi) break;
        }
    }
    return chunks;
}

bool file_complete(const std::string& path, const Chunk& c) {
    std::ifstream input(path);
    if (!input.good()) return false;
    std::string first, line, last;
    std::getline(input, first);
    last = first;
    while (std::getline(input, line))
        if (!line.empty()) last = line;
    std::ostringstream expected;
    expected << "chunk " << c.kind << " " << c.index << " " << c.lo << " " << c.hi;
    if (first != expected.str()) fail("existing chunk file " + path + " has a different range; refusing to mix runs");
    return last == "END";
}

void write_atomically(const std::string& dir, const std::string& name, const std::string& content) {
    std::string final_path = dir + "/" + name + ".txt";
    std::string temp_path = dir + "/." + name + ".tmp." + std::to_string(getpid());
    int fd = ::open(temp_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    require(fd >= 0, "cannot create " + temp_path);
    size_t done = 0;
    while (done < content.size()) {
        ssize_t n = ::write(fd, content.data() + done, content.size() - done);
        require(n > 0, "write failed for " + temp_path);
        done += static_cast<size_t>(n);
    }
    require(::fsync(fd) == 0, "fsync failed for " + temp_path);
    require(::close(fd) == 0, "close failed for " + temp_path);
    require(std::rename(temp_path.c_str(), final_path.c_str()) == 0, "rename failed for " + final_path);
}

std::string run_chunk(const Parameters& p, const SieveConfig& config, const Chunk& c) {
    auto start = std::chrono::steady_clock::now();
    std::ostringstream text;
    text << "chunk " << c.kind << " " << c.index << " " << c.lo << " " << c.hi << "\n";
    if (c.kind == 'l') {
        EllStats stats = run_ell_chunk(p, c.lo, c.hi);
        for (const Hit& h : stats.hits)
            text << "hit ell=" << h.ell << " X=" << h.X << " odd=" << h.odd << " geX1=" << h.at_least_X1
                 << " Fsquare=" << h.F_square << " Psquare=" << h.P_square << "\n";
        double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        text << "stats tested=" << stats.tested << " exact=" << stats.exact << " prefiltered=" << stats.prefiltered
             << " passes=" << stats.passes << " hits=" << stats.hits.size() << " seconds=" << seconds << "\n";
    } else {
        SieveStats stats = run_sieve_chunk(p, config, c.lo, c.hi);
        for (const auto& s : stats.survivors) text << "survivor x=" << s.first << " square=" << s.second << "\n";
        double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        text << "stats numbers=" << stats.numbers << " dense_words=" << stats.dense_survivor_words
             << " survivors=" << stats.survivors.size() << " seconds=" << seconds << "\n";
    }
    text << "END\n";
    return text.str();
}

void ensure_directory(const std::string& path) {
    if (::mkdir(path.c_str(), 0755) != 0 && errno != EEXIST) fail("cannot create directory " + path);
}

void write_or_check_config(const std::string& outdir, const std::string& content) {
    std::string path = outdir + "/config.txt";
    std::ifstream input(path);
    if (input.good()) {
        std::stringstream existing;
        existing << input.rdbuf();
        if (existing.str() != content) fail("config.txt in " + outdir + " differs from this run; refusing to resume");
        return;
    }
    write_atomically(outdir, "config", content);
}

int run_search(const std::string& parameter_path, const std::string& outdir, const std::string& mode) {
    Parameters p = read_parameters(parameter_path);
    validate(p);
    bool want_sieve = mode == "all" || mode == "sieve";
    bool want_ell = mode == "all" || mode == "ell";
    require(want_sieve || want_ell, "mode must be all, sieve or ell");
    SieveConfig config = make_sieve_config(p.k);
    ensure_directory(outdir);
    std::string chunk_dir = outdir + "/chunks";
    ensure_directory(chunk_dir);
    std::ostringstream config_text;
    config_text << p.text << "broken " << kBroken << "\nblock_words " << kBlockWords << "\ntheta_block " << kThetaBlock
                << "\nforce_exact " << env_u64("FORCE_EXACT", 0) << "\nsieve_primes " << config.description << "\n";
    write_or_check_config(outdir, config_text.str());
    std::vector<Chunk> all_chunks = build_chunks(p, want_sieve, want_ell);
    std::vector<Chunk> pending;
    for (const Chunk& c : all_chunks)
        if (!file_complete(chunk_dir + "/" + chunk_name(c) + ".txt", c)) pending.push_back(c);
    unsigned threads = static_cast<unsigned>(env_u64("THREADS", 20));
    if (threads == 0) threads = 1;
    std::fprintf(stderr, "chunks total=%zu pending=%zu threads=%u\n", all_chunks.size(), pending.size(), threads);
    std::atomic<size_t> next{0};
    std::atomic<size_t> finished{0};
    std::mutex log_mutex;
    auto worker = [&]() {
        for (;;) {
            size_t index = next.fetch_add(1);
            if (index >= pending.size()) return;
            const Chunk& c = pending[index];
            auto start = std::chrono::steady_clock::now();
            std::string content = run_chunk(p, config, c);
            write_atomically(chunk_dir, chunk_name(c), content);
            double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            size_t count = ++finished;
            std::lock_guard<std::mutex> lock(log_mutex);
            std::fprintf(stderr, "done %s [%llu, %llu] %.2fs (%zu/%zu)\n", chunk_name(c).c_str(),
                         static_cast<unsigned long long>(c.lo), static_cast<unsigned long long>(c.hi), seconds, count,
                         pending.size());
        }
    };
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < threads; ++t) pool.emplace_back(worker);
    for (auto& t : pool) t.join();
    std::fprintf(stderr, "all chunks complete\n");
    return 0;
}

int run_selfcheck(const std::string& parameter_path) {
    Parameters p = read_parameters(parameter_path);
    validate(p);
    SieveConfig config = make_sieve_config(p.k);
    std::mt19937_64 rng(12345);
    uint64_t direct_checked = 0;
    for (int trial = 0; trial < 60; ++trial) {
        uint64_t lo = p.sieve_lo + rng() % (p.sieve_hi - p.sieve_lo + 1);
        uint64_t hi = std::min(p.sieve_hi, lo + 64 * 20 + rng() % 2000);
        SieveStats stats = run_sieve_chunk(p, config, lo, hi);
        std::vector<uint64_t> expected;
        for (uint64_t x = lo; x <= hi; ++x) {
            bool keep = true;
            for (const auto* group : {&config.dense, &config.sparse}) {
                for (const SievePrime& sp : *group) {
                    uint64_t product = 1;
                    for (int i = 0; i < p.k; ++i) product = product * ((x + i) % sp.prime) % sp.prime;
                    uint64_t value = (product + 1) % sp.prime;
                    keep = keep && (value == 0 || powmod(value, (sp.prime - 1) / 2, sp.prime) == 1);
                }
            }
            if (keep) expected.push_back(x);
        }
        std::vector<uint64_t> got;
        for (const auto& s : stats.survivors) got.push_back(s.first);
        require(got == expected, "selfcheck: sieve block machinery disagrees with the direct product test");
        direct_checked += hi - lo + 1;
    }
    std::vector<std::vector<uint8_t>> dense_ok, sparse_ok;
    for (const SievePrime& sp : config.dense) dense_ok.push_back(residue_pattern(p.k, sp.prime));
    for (const SievePrime& sp : config.sparse) sparse_ok.push_back(residue_pattern(p.k, sp.prime));
    uint64_t table_checked = 0;
    for (int trial = 0; trial < 6; ++trial) {
        uint64_t lo = p.sieve_lo + rng() % (p.sieve_hi - p.sieve_lo + 1);
        uint64_t hi = std::min(p.sieve_hi, lo + 3 * 64 * uint64_t{kBlockWords} + rng() % 100000);
        SieveStats stats = run_sieve_chunk(p, config, lo, hi);
        std::vector<uint64_t> expected;
        for (uint64_t x = lo; x <= hi; ++x) {
            bool keep = true;
            for (size_t t = 0; t < config.dense.size() && keep; ++t) keep = dense_ok[t][x % config.dense[t].prime];
            for (size_t t = 0; t < config.sparse.size() && keep; ++t) keep = sparse_ok[t][x % config.sparse[t].prime];
            if (keep) expected.push_back(x);
        }
        std::vector<uint64_t> got;
        for (const auto& s : stats.survivors) got.push_back(s.first);
        require(got == expected, "selfcheck: sieve block machinery disagrees with per-x residue tables across blocks");
        table_checked += hi - lo + 1;
    }
    std::printf("selfcheck sieve: %llu numbers vs direct products, %llu numbers across block boundaries vs residue tables: agree\n",
                static_cast<unsigned long long>(direct_checked), static_cast<unsigned long long>(table_checked));
    if (p.ell_enabled) {
        DoubleDouble c{p.Lh, p.Ll, 1.0 / (2.0 * p.Lh)};
        uint64_t lo = std::max(p.ell_lo, p.ell_dd_min);
        uint64_t checked = 0;
        double worst_ratio = 0;
        double worst_absolute = 0;
        for (int trial = 0; trial < 100000 && lo + 3 <= p.ell_hi; ++trial) {
            uint64_t ell = lo + rng() % (p.ell_hi - 3 - lo + 1);
            __m256d v = dd_distance_vector(_mm256_set_pd(double(ell + 3), double(ell + 2), double(ell + 1), double(ell)),
                                           _mm256_set1_pd(c.Lh), _mm256_set1_pd(c.Ll), _mm256_set1_pd(c.C3));
            alignas(32) double lanes[4];
            _mm256_store_pd(lanes, v);
            for (int lane = 0; lane < 4; ++lane) {
                double scalar = dd_distance_scalar(double(ell + lane), c);
                require(std::memcmp(&scalar, &lanes[lane], sizeof scalar) == 0, "selfcheck: vector and scalar kernels differ");
                mpz_class q;
                mpz_class root;
                mpz_class scaled = p.L << 256;
                mpz_tdiv_q_ui(q.get_mpz_t(), scaled.get_mpz_t(), ell + lane);
                mpz_sqrt(root.get_mpz_t(), q.get_mpz_t());
                mpz_class one128 = mpz_class(1) << 128;
                mpz_class frac = root & (one128 - 1);
                mpz_class dist = frac <= (one128 >> 1) ? frac : one128 - frac;
                mpz_class scaled_d;
                mpz_set_d(scaled_d.get_mpz_t(), std::ldexp(scalar, 128));
                mpz_class diff = scaled_d - dist;
                if (diff < 0) diff = -diff;
                double error = mpz_get_d(diff.get_mpz_t()) * 0x1p-128;
                double a = std::sqrt(p.Lh / double(ell + lane));
                double bound = double(p.K_eta + p.K_sl) * kUnitRoundoff * kUnitRoundoff * a + kUnitRoundoff + 0x1p-120;
                require(error <= bound, "selfcheck: prefilter distance outside the proved error bound");
                worst_ratio = std::max(worst_ratio, error / (kUnitRoundoff * kUnitRoundoff * a));
                worst_absolute = std::max(worst_absolute, error);
            }
            checked += 4;
        }
        std::printf("selfcheck ell: %llu values, vector == scalar bitwise; max |d - exact distance| = %.3e = %.3f u^2 a "
                    "(proved bound %llu u^2 a + u)\n",
                    static_cast<unsigned long long>(checked), worst_absolute, worst_ratio,
                    static_cast<unsigned long long>(p.K_eta + p.K_sl));
    }
    return 0;
}

}

int main(int argc, char** argv) {
    if (argc >= 3 && std::string(argv[1]) == "selfcheck") return run_selfcheck(argv[2]);
    if (argc >= 4 && std::string(argv[1]) == "search")
        return run_search(argv[2], argv[3], argc >= 5 ? argv[4] : "all");
    std::fprintf(stderr, "usage: search search <params> <outdir> [all|sieve|ell]\n       search selfcheck <params>\n");
    return 2;
}
