#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <thread>
#include <vector>

using u64 = std::uint64_t;
using u128 = unsigned __int128;

static double now_seconds() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static u64 isqrt(u64 n) {
    u64 r = static_cast<u64>(std::sqrt(static_cast<long double>(n)));
    while (r * r > n) r--;
    while ((r + 1) * (r + 1) <= n) r++;
    return r;
}

struct Montgomery {
    u64 n;
    u64 inv;
    u64 one;
    explicit Montgomery(u64 modulus) : n(modulus), inv(modulus), one((0 - modulus) % modulus) {
        for (int i = 0; i < 6; i++) inv *= 2 - modulus * inv;
    }
    u64 reduce(u128 t) const {
        u64 m = static_cast<u64>(t) * inv;
        u64 h = static_cast<u64>((static_cast<u128>(m) * n) >> 64);
        u64 hi = static_cast<u64>(t >> 64);
        return hi >= h ? hi - h : hi - h + n;
    }
    u64 mul(u64 a, u64 b) const { return reduce(static_cast<u128>(a) * b); }
    u64 to_form(u64 a) const {
        if (a == 2) {
            u64 doubled = one << 1;
            return doubled >= n ? doubled - n : doubled;
        }
        return static_cast<u64>((static_cast<u128>(a % n) * one) % n);
    }
};

static bool strong_probable_prime(const Montgomery& mont, u64 d, int s, u64 base) {
    if (base % mont.n == 0) return true;
    u64 x = mont.one;
    u64 power = mont.to_form(base);
    for (u64 e = d; e; e >>= 1) {
        if (e & 1) x = mont.mul(x, power);
        power = mont.mul(power, power);
    }
    u64 minus_one = mont.n - mont.one;
    if (x == mont.one || x == minus_one) return true;
    for (int r = 1; r < s; r++) {
        x = mont.mul(x, x);
        if (x == minus_one) return true;
        if (x == mont.one) return false;
    }
    return false;
}

static const u64 kWitnessBases[] = {2, 3, 5, 7, 11, 13, 17, 19, 23};
static const u64 kDeterministicLimit = 3825123056546413051ULL;

static bool is_prime(u64 n) {
    if (n < 2) return false;
    for (u64 p : kWitnessBases) {
        if (n == p) return true;
        if (n % p == 0) return false;
    }
    if (n >= kDeterministicLimit) {
        std::fprintf(stderr, "is_prime called beyond the deterministic range: %llu\n", static_cast<unsigned long long>(n));
        std::exit(2);
    }
    u64 d = n - 1;
    int s = 0;
    while ((d & 1) == 0) {
        d >>= 1;
        s++;
    }
    Montgomery mont(n);
    for (u64 base : kWitnessBases)
        if (!strong_probable_prime(mont, d, s, base)) return false;
    return true;
}

struct Bitmap {
    std::vector<u64> words;
    u64 bits = 0;
    Bitmap() = default;
    explicit Bitmap(u64 nbits) : words((nbits + 63) / 64, 0), bits(nbits) {}
    bool get(u64 i) const { return (words[i >> 6] >> (i & 63)) & 1; }
    void set(u64 i) { words[i >> 6] |= u64(1) << (i & 63); }
    void clear(u64 i) { words[i >> 6] &= ~(u64(1) << (i & 63)); }
    void set_atomic(u64 i) { __atomic_fetch_or(&words[i >> 6], u64(1) << (i & 63), __ATOMIC_RELAXED); }
    void mask_tail() {
        if (bits % 64) words.back() &= (u64(1) << (bits % 64)) - 1;
    }
    u64 count() const {
        u64 total = 0;
        for (u64 w : words) total += static_cast<u64>(__builtin_popcountll(w));
        return total;
    }
    u64 first_set() const {
        for (u64 w = 0; w < words.size(); w++)
            if (words[w]) return w * 64 + static_cast<u64>(__builtin_ctzll(words[w]));
        return bits;
    }
};

static u64 odd_bit_count(u64 limit) { return limit >= 1 ? (limit - 1) / 2 + 1 : 0; }

template <typename Body>
static void parallel_for(int threads, u64 count, Body body) {
    std::atomic<u64> next{0};
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; t++)
        pool.emplace_back([&, t] {
            for (u64 item = next.fetch_add(1); item < count; item = next.fetch_add(1)) body(item, t);
        });
    for (auto& worker : pool) worker.join();
}

static std::vector<u64> small_odd_primes(u64 limit) {
    std::vector<char> composite(limit + 1, 0);
    std::vector<u64> primes;
    for (u64 i = 3; i <= limit; i += 2) {
        if (composite[i]) continue;
        primes.push_back(i);
        for (u64 j = i * i; j <= limit; j += 2 * i) composite[j] = 1;
    }
    return primes;
}

static Bitmap sieve_odd_primes(u64 limit, int threads) {
    Bitmap prime(odd_bit_count(limit));
    std::fill(prime.words.begin(), prime.words.end(), ~u64(0));
    prime.mask_tail();
    std::vector<u64> base = small_odd_primes(isqrt(limit) + 1);
    const u64 segment_bits = u64(1) << 23;
    u64 segments = (prime.bits + segment_bits - 1) / segment_bits;
    parallel_for(threads, segments, [&](u64 segment, int) {
        u64 lo = segment * segment_bits;
        u64 hi = std::min(prime.bits, lo + segment_bits);
        for (u64 r : base) {
            u64 start = (r * r - 1) / 2;
            if (start >= hi) break;
            if (start < lo) start += (lo - start + r - 1) / r * r;
            for (u64 i = start; i < hi; i += r) prime.clear(i);
        }
    });
    prime.clear(0);
    return prime;
}

static Bitmap next_level_by_marking(const Bitmap& prime, const Bitmap& current, u64 next_limit, int threads, u64 small_limit) {
    u64 next_bits = odd_bit_count(next_limit);
    Bitmap marks(next_bits);
    std::vector<u64> small_q;
    for (u64 i = 0; i < current.bits && 2 * i + 1 < small_limit; i++)
        if (current.get(i)) small_q.push_back(2 * i + 1);
    const u64 block_bits = u64(1) << 24;
    u64 blocks = (next_bits + block_bits - 1) / block_bits;
    parallel_for(threads, blocks, [&](u64 block, int) {
        u64 lo = block * block_bits;
        u64 hi = std::min(next_bits, lo + block_bits);
        for (u64 q : small_q) {
            u64 start = std::max(q, (lo + q - 1) / q * q);
            for (u64 i = start; i < hi; i += q) marks.set(i);
        }
    });
    const u64 chunk_words = 4096;
    u64 first_large_word = ((small_limit - 1) / 2) / 64;
    u64 word_count = current.words.size();
    u64 chunks = word_count > first_large_word ? (word_count - first_large_word + chunk_words - 1) / chunk_words : 0;
    parallel_for(threads, chunks, [&](u64 chunk, int) {
        u64 w0 = first_large_word + chunk * chunk_words;
        u64 w1 = std::min(word_count, w0 + chunk_words);
        for (u64 w = w0; w < w1; w++) {
            u64 word = current.words[w];
            while (word) {
                u64 i = w * 64 + static_cast<u64>(__builtin_ctzll(word));
                word &= word - 1;
                u64 q = 2 * i + 1;
                if (q < small_limit) continue;
                for (u64 m = q; m < next_bits; m += q) marks.set_atomic(m);
            }
        }
    });
    Bitmap next(next_bits);
    for (u64 w = 0; w < next.words.size(); w++) next.words[w] = prime.words[w] & marks.words[w];
    next.mask_tail();
    return next;
}

static Bitmap all_odd_primes_up_to(const Bitmap& prime, u64 limit) {
    Bitmap level(odd_bit_count(limit));
    for (u64 w = 0; w < level.words.size(); w++) level.words[w] = prime.words[w];
    level.mask_tail();
    return level;
}

static const u64 kWheelPrimes[] = {3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61};
static const int kWheelSize = sizeof(kWheelPrimes) / sizeof(kWheelPrimes[0]);

struct GenerationCounters {
    u64 candidates = 0;
    u64 primality_tests = 0;
};

static void extend_from_q(u64 q, u64 next_limit, std::vector<u64>& found, GenerationCounters& counters) {
    if (next_limit < 1 + 2 * q) return;
    u64 t_max = (next_limit - 1) / (2 * q);
    u64 step = 2 * q;
    u64 residue[kWheelSize];
    u64 increment[kWheelSize];
    u64 p = 1 + step;
    for (int k = 0; k < kWheelSize; k++) {
        residue[k] = p % kWheelPrimes[k];
        increment[k] = step % kWheelPrimes[k];
    }
    for (u64 t = 1; t <= t_max; t++, p += step) {
        bool survives = true;
        for (int k = 0; k < kWheelSize; k++) {
            if (residue[k] == 0 && p != kWheelPrimes[k]) survives = false;
            residue[k] += increment[k];
            if (residue[k] >= kWheelPrimes[k]) residue[k] -= kWheelPrimes[k];
        }
        counters.candidates++;
        if (!survives) continue;
        counters.primality_tests++;
        if (is_prime(p)) found.push_back(p);
    }
}

struct SourceChunk {
    u64 begin;
    u64 end;
};

static std::vector<SourceChunk> balanced_chunks(u64 count, const std::vector<double>& weight_prefix, u64 pieces) {
    std::vector<SourceChunk> chunks;
    double total = weight_prefix.back();
    double target = total / static_cast<double>(pieces);
    u64 begin = 0;
    for (u64 i = 1; i <= count; i++) {
        if (weight_prefix[i] - weight_prefix[begin] >= target || i == count) {
            chunks.push_back({begin, i});
            begin = i;
        }
    }
    return chunks;
}

static std::vector<u64> merge_sorted_unique(std::vector<std::vector<u64>>& parts, int threads) {
    parallel_for(threads, parts.size(), [&](u64 i, int) {
        std::sort(parts[i].begin(), parts[i].end());
        parts[i].erase(std::unique(parts[i].begin(), parts[i].end()), parts[i].end());
    });
    while (parts.size() > 1) {
        std::vector<std::vector<u64>> merged((parts.size() + 1) / 2);
        parallel_for(threads, merged.size(), [&](u64 i, int) {
            if (2 * i + 1 >= parts.size()) {
                merged[i] = std::move(parts[2 * i]);
                return;
            }
            std::vector<u64> out;
            out.reserve(parts[2 * i].size() + parts[2 * i + 1].size());
            std::merge(parts[2 * i].begin(), parts[2 * i].end(), parts[2 * i + 1].begin(), parts[2 * i + 1].end(), std::back_inserter(out));
            out.erase(std::unique(out.begin(), out.end()), out.end());
            std::vector<u64>().swap(parts[2 * i]);
            std::vector<u64>().swap(parts[2 * i + 1]);
            merged[i] = std::move(out);
        });
        parts = std::move(merged);
    }
    return parts.empty() ? std::vector<u64>() : std::move(parts[0]);
}

static std::vector<u64> extend_level(const std::vector<u64>& qs, u64 next_limit, int threads, GenerationCounters& totals) {
    std::vector<double> prefix(qs.size() + 1, 0.0);
    for (u64 i = 0; i < qs.size(); i++) prefix[i + 1] = prefix[i] + 8.0 + static_cast<double>(next_limit / (2 * qs[i]));
    std::vector<SourceChunk> chunks = qs.empty() ? std::vector<SourceChunk>() : balanced_chunks(qs.size(), prefix, static_cast<u64>(threads) * 512);
    std::vector<std::vector<u64>> found(threads);
    std::vector<GenerationCounters> counters(threads);
    parallel_for(threads, chunks.size(), [&](u64 c, int t) {
        for (u64 i = chunks[c].begin; i < chunks[c].end; i++) extend_from_q(qs[i], next_limit, found[t], counters[t]);
    });
    for (const auto& c : counters) {
        totals.candidates += c.candidates;
        totals.primality_tests += c.primality_tests;
    }
    return merge_sorted_unique(found, threads);
}

static std::vector<u64> extend_level_from_bitmap(const Bitmap& level, u64 next_limit, int threads, GenerationCounters& totals) {
    u64 word_count = level.words.size();
    std::vector<double> prefix(word_count + 1, 0.0);
    for (u64 w = 0; w < word_count; w++) {
        u64 q_estimate = 2 * (w * 64) + 1;
        double per_q = 8.0 + static_cast<double>(next_limit / (2 * q_estimate));
        prefix[w + 1] = prefix[w] + per_q * __builtin_popcountll(level.words[w]);
    }
    std::vector<SourceChunk> chunks = balanced_chunks(word_count, prefix, static_cast<u64>(threads) * 512);
    std::vector<std::vector<u64>> found(threads);
    std::vector<GenerationCounters> counters(threads);
    parallel_for(threads, chunks.size(), [&](u64 c, int t) {
        for (u64 w = chunks[c].begin; w < chunks[c].end; w++) {
            u64 word = level.words[w];
            while (word) {
                u64 i = w * 64 + static_cast<u64>(__builtin_ctzll(word));
                word &= word - 1;
                extend_from_q(2 * i + 1, next_limit, found[t], counters[t]);
            }
        }
    });
    for (const auto& c : counters) {
        totals.candidates += c.candidates;
        totals.primality_tests += c.primality_tests;
    }
    return merge_sorted_unique(found, threads);
}

static std::vector<u64> prime_factors(u64 n, const std::vector<u64>& odd_primes) {
    std::vector<u64> factors;
    if (n % 2 == 0) {
        factors.push_back(2);
        while (n % 2 == 0) n /= 2;
    }
    for (u64 p : odd_primes) {
        if (p * p > n) break;
        if (n % p == 0) {
            factors.push_back(p);
            while (n % p == 0) n /= p;
        }
    }
    if (n > 1) factors.push_back(n);
    return factors;
}

static int height_by_factoring(u64 p, const std::vector<u64>& odd_primes, std::map<u64, int>& memo) {
    if (p == 2) return 1;
    auto it = memo.find(p);
    if (it != memo.end()) return it->second;
    int best = 0;
    for (u64 r : prime_factors(p - 1, odd_primes)) best = std::max(best, height_by_factoring(r, odd_primes, memo));
    memo[p] = best + 1;
    return best + 1;
}

static void print_level(int j, u64 limit, u64 count, u64 least, const char* stage, const GenerationCounters* counters, double seconds) {
    std::printf("level j=%d Y=%llu count=%llu min=%llu stage=%s", j, static_cast<unsigned long long>(limit), static_cast<unsigned long long>(count),
                static_cast<unsigned long long>(least), stage);
    if (counters)
        std::printf(" candidates=%llu primality_tests=%llu", static_cast<unsigned long long>(counters->candidates),
                    static_cast<unsigned long long>(counters->primality_tests));
    std::printf(" seconds=%.1f\n", seconds);
    std::fflush(stdout);
}

int main(int argc, char** argv) {
    if (argc < 5) {
        std::fprintf(stderr, "usage: chain695 H B k0 threads [small_q_limit]\n");
        return 1;
    }
    int height = std::atoi(argv[1]);
    u64 bound = std::strtoull(argv[2], nullptr, 10);
    int k0 = std::atoi(argv[3]);
    int threads = std::atoi(argv[4]);
    u64 small_q_limit = argc > 5 ? std::strtoull(argv[5], nullptr, 10) : (u64(1) << 22);
    if (height < 2 || k0 < 2 || k0 > height || threads < 1 || small_q_limit < 3 || bound >= kDeterministicLimit / 2) {
        std::fprintf(stderr, "bad parameters\n");
        return 1;
    }
    std::printf("params H=%d B=%llu k0=%d threads=%d small_q_limit=%llu\n", height, static_cast<unsigned long long>(bound), k0, threads,
                static_cast<unsigned long long>(small_q_limit));
    std::vector<u64> limit(height + 1, 0);
    for (int j = 1; j <= height; j++) limit[j] = bound >> (height - j);
    double start = now_seconds();
    if (limit[1] < 2) {
        std::printf("result H=%d B=%llu M=none\n", height, static_cast<unsigned long long>(bound));
        return 0;
    }
    Bitmap prime = sieve_odd_primes(std::max<u64>(limit[k0], 3), threads);
    std::printf("sieve limit=%llu seconds=%.1f\n", static_cast<unsigned long long>(limit[k0]), now_seconds() - start);
    print_level(1, limit[1], 1 + all_odd_primes_up_to(prime, limit[1]).count(), 2, "sieve", nullptr, now_seconds() - start);
    Bitmap level = all_odd_primes_up_to(prime, limit[2]);
    {
        u64 count = level.count();
        u64 least = count ? 2 * level.first_set() + 1 : 0;
        print_level(2, limit[2], count, least, "sieve", nullptr, now_seconds() - start);
    }
    for (int j = 3; j <= k0; j++) {
        double t0 = now_seconds();
        Bitmap next = next_level_by_marking(prime, level, limit[j], threads, small_q_limit);
        level = std::move(next);
        u64 count = level.count();
        u64 least = count ? 2 * level.first_set() + 1 : 0;
        print_level(j, limit[j], count, least, "sieve", nullptr, now_seconds() - t0);
    }
    Bitmap().words.swap(prime.words);
    std::vector<std::vector<u64>> lists(height + 1);
    GenerationCounters grand_total;
    for (int j = k0 + 1; j <= height; j++) {
        double t0 = now_seconds();
        GenerationCounters counters;
        if (j == k0 + 1)
            lists[j] = extend_level_from_bitmap(level, limit[j], threads, counters);
        else
            lists[j] = extend_level(lists[j - 1], limit[j], threads, counters);
        grand_total.candidates += counters.candidates;
        grand_total.primality_tests += counters.primality_tests;
        print_level(j, limit[j], lists[j].size(), lists[j].empty() ? 0 : lists[j].front(), "mr", &counters, now_seconds() - t0);
    }
    std::printf("totals candidates=%llu primality_tests=%llu seconds=%.1f\n", static_cast<unsigned long long>(grand_total.candidates),
                static_cast<unsigned long long>(grand_total.primality_tests), now_seconds() - start);
    u64 answer = 0;
    if (height == k0) {
        answer = level.count() ? 2 * level.first_set() + 1 : 0;
    } else if (!lists[height].empty()) {
        answer = lists[height].front();
        if (lists[height].size() <= 100) {
            std::printf("top_list");
            for (u64 p : lists[height]) std::printf(" %llu", static_cast<unsigned long long>(p));
            std::printf("\n");
        }
    }
    if (answer == 0) {
        std::printf("result H=%d B=%llu M=none\n", height, static_cast<unsigned long long>(bound));
        return 0;
    }
    std::printf("result H=%d B=%llu M=%llu\n", height, static_cast<unsigned long long>(bound), static_cast<unsigned long long>(answer));
    std::vector<u64> odd_primes = small_odd_primes(isqrt(answer) + 2);
    std::map<u64, int> memo;
    std::vector<u64> chain{answer};
    for (int j = height; j >= 2; j--) {
        u64 p = chain.back();
        u64 chosen = 0;
        for (u64 r : prime_factors(p - 1, odd_primes)) {
            bool member = j - 1 > k0 ? std::binary_search(lists[j - 1].begin(), lists[j - 1].end(), r)
                                     : (r <= limit[j - 1] && height_by_factoring(r, odd_primes, memo) >= j - 1);
            if (member) {
                chosen = r;
                break;
            }
        }
        if (chosen == 0) {
            std::printf("chain_check FAIL no predecessor at level %d for %llu\n", j, static_cast<unsigned long long>(p));
            return 3;
        }
        chain.push_back(chosen);
    }
    std::reverse(chain.begin(), chain.end());
    bool ok = static_cast<int>(chain.size()) == height;
    for (size_t i = 0; i < chain.size(); i++) {
        ok = ok && is_prime(chain[i]);
        if (i > 0) ok = ok && chain[i] > chain[i - 1] && chain[i] % chain[i - 1] == 1;
    }
    std::printf("chain");
    for (u64 p : chain) std::printf(" %llu", static_cast<unsigned long long>(p));
    std::printf("\n");
    int answer_height = height_by_factoring(answer, odd_primes, memo);
    std::printf("chain_check %s\n", ok ? "ok" : "FAIL");
    std::printf("height_by_factoring=%d\n", answer_height);
    return ok && answer_height >= height ? 0 : 3;
}
