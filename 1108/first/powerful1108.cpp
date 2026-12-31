#include <gmp.h>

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

using u32 = uint32_t;
using u64 = uint64_t;

constexpr u32 TRIAL_LIMIT = 50;
constexpr int HASH_BITS = 19;
constexpr u32 DENSE_LIMIT = 1u << 18;

struct Config {
    int max_index = 0;
    int low_count = 0;
    int high_count = 0;
    int threads = 1;
    int bound_exponent = 5;
    bool skip_low_filter = false;
};

struct Shared {
    Config config;
    std::vector<u32> primes;
    std::vector<u64> low_values;
    std::vector<uint8_t> low_alive;
    std::atomic<u64>* dead = nullptr;
    u64 dead_words = 0;
    std::atomic<size_t> next_prime{0};
    std::mutex event_lock;
    std::vector<u64> events;
    std::atomic<u64> matched_pairs{0};
};

static double seconds_since(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

static std::vector<u32> primes_up_to(u64 limit) {
    std::vector<uint8_t> composite(limit + 1, 0);
    std::vector<u32> result;
    for (u64 i = 2; i <= limit; ++i) {
        if (composite[i]) continue;
        result.push_back(static_cast<u32>(i));
        for (u64 j = i * i; j <= limit; j += i) composite[j] = 1;
    }
    return result;
}

static int legendre(int n, u32 p) {
    int total = 0;
    for (u64 power = p; power <= static_cast<u64>(n); power *= p) total += n / power;
    return total;
}

static void factorial_residues(int max_index, u64 modulus, std::vector<u64>& out) {
    out.assign(max_index + 1, 0);
    u64 value = 1 % modulus;
    out[0] = value;
    for (int n = 1; n <= max_index; ++n) {
        value = static_cast<u64>((static_cast<unsigned __int128>(value) * n) % modulus);
        out[n] = value;
    }
}

static inline void mark_dead(Shared& shared, u64 pair) {
    shared.dead[pair >> 6].fetch_or(1ull << (pair & 63), std::memory_order_relaxed);
}

static void sieve_worker(Shared& shared) {
    const Config& config = shared.config;
    const int a = config.low_count;
    const int b = config.high_count;
    const u64 low_size = 1ull << a;
    const u64 high_size = 1ull << b;
    std::vector<u32> low_mod_p(low_size);
    std::vector<u64> low_mod_p2(low_size);
    std::vector<u32> bucket_start(DENSE_LIMIT + 2);
    std::vector<u32> bucket_items(low_size);
    std::vector<int32_t> hash_head(1u << HASH_BITS, -1);
    std::vector<int32_t> hash_next(low_size);
    std::vector<u32> inserted_slots;
    inserted_slots.reserve(low_size);
    std::vector<u64> fact_p, fact_p2;
    std::vector<u64> local_events;
    u64 local_matches = 0;
    const size_t chunk = 16;
    while (true) {
        size_t begin = shared.next_prime.fetch_add(chunk);
        if (begin >= shared.primes.size()) break;
        size_t end = std::min(begin + chunk, shared.primes.size());
        for (size_t prime_index = begin; prime_index < end; ++prime_index) {
            const u32 p = shared.primes[prime_index];
            if (!config.skip_low_filter && legendre(a + 1, p) >= 2) continue;
            const u64 p2 = static_cast<u64>(p) * p;
            factorial_residues(config.max_index, p, fact_p);
            factorial_residues(config.max_index, p2, fact_p2);
            u32 rp = 0;
            u64 rp2 = 0;
            low_mod_p[0] = 0;
            low_mod_p2[0] = 0;
            for (u64 i = 1; i < low_size; ++i) {
                int bit = __builtin_ctzll(i);
                u64 gray = i ^ (i >> 1);
                u32 fp = static_cast<u32>(fact_p[bit + 1]);
                u64 fp2 = fact_p2[bit + 1];
                if (gray >> bit & 1) {
                    rp = rp + fp >= p ? rp + fp - p : rp + fp;
                    rp2 = rp2 + fp2 >= p2 ? rp2 + fp2 - p2 : rp2 + fp2;
                } else {
                    rp = rp >= fp ? rp - fp : rp + p - fp;
                    rp2 = rp2 >= fp2 ? rp2 - fp2 : rp2 + p2 - fp2;
                }
                low_mod_p[gray] = rp;
                low_mod_p2[gray] = rp2;
            }
            const bool dense = p <= DENSE_LIMIT;
            if (dense) {
                std::fill(bucket_start.begin(), bucket_start.begin() + p + 2, 0);
                for (u64 g = 0; g < low_size; ++g)
                    if (shared.low_alive[g]) ++bucket_start[low_mod_p[g] + 1];
                for (u32 r = 0; r <= p; ++r) bucket_start[r + 1] += bucket_start[r];
                std::vector<u32> fill(bucket_start.begin(), bucket_start.begin() + p + 1);
                for (u64 g = 0; g < low_size; ++g)
                    if (shared.low_alive[g]) bucket_items[fill[low_mod_p[g]]++] = static_cast<u32>(g);
            } else {
                inserted_slots.clear();
                for (u64 g = 0; g < low_size; ++g) {
                    if (!shared.low_alive[g]) continue;
                    u32 slot = (low_mod_p[g] * 2654435761u) >> (32 - HASH_BITS);
                    if (hash_head[slot] < 0) inserted_slots.push_back(slot);
                    hash_next[g] = hash_head[slot];
                    hash_head[slot] = static_cast<int32_t>(g);
                }
            }
            u64 hp = fact_p[config.max_index];
            u64 hp2 = fact_p2[config.max_index];
            for (u64 k = 0; k < high_size; ++k) {
                u64 gray_high = k ^ (k >> 1);
                if (k > 0) {
                    int bit = __builtin_ctzll(k);
                    u64 fp = fact_p[a + 1 + bit];
                    u64 fp2 = fact_p2[a + 1 + bit];
                    if (gray_high >> bit & 1) {
                        hp = hp + fp >= p ? hp + fp - p : hp + fp;
                        hp2 = hp2 + fp2 >= p2 ? hp2 + fp2 - p2 : hp2 + fp2;
                    } else {
                        hp = hp >= fp ? hp - fp : hp + p - fp;
                        hp2 = hp2 >= fp2 ? hp2 - fp2 : hp2 + p2 - fp2;
                    }
                }
                u32 target = hp == 0 ? 0 : static_cast<u32>(p - hp);
                u64 row = gray_high << a;
                auto handle = [&](u32 g) {
                    ++local_matches;
                    u64 sum = low_mod_p2[g] + hp2;
                    if (sum != 0 && sum != p2) {
                        mark_dead(shared, row | g);
                    } else if (p > TRIAL_LIMIT) {
                        local_events.push_back(((row | g) << 28) | p);
                    }
                };
                if (dense) {
                    for (u32 t = bucket_start[target]; t < bucket_start[target + 1]; ++t) handle(bucket_items[t]);
                } else {
                    u32 slot = (target * 2654435761u) >> (32 - HASH_BITS);
                    for (int32_t g = hash_head[slot]; g >= 0; g = hash_next[g])
                        if (low_mod_p[g] == target) handle(static_cast<u32>(g));
                }
            }
            if (!dense)
                for (u32 slot : inserted_slots) hash_head[slot] = -1;
        }
    }
    shared.matched_pairs.fetch_add(local_matches);
    std::lock_guard<std::mutex> guard(shared.event_lock);
    shared.events.insert(shared.events.end(), local_events.begin(), local_events.end());
}

struct Hit {
    std::string value;
    std::vector<int> indices;
};

constexpr u32 CUBE_MODULI[] = {7, 9, 13, 19, 37};
constexpr u64 CUBE_PRODUCT = 7ull * 9 * 13 * 19 * 37;

struct CubeTables {
    std::vector<std::vector<uint8_t>> is_residue;
    CubeTables() {
        for (u32 modulus : CUBE_MODULI) {
            std::vector<uint8_t> table(modulus, 0);
            for (u64 x = 0; x < modulus; ++x) table[(x * x * x) % modulus] = 1;
            is_residue.push_back(table);
        }
    }
};

static bool is_cube(const mpz_t value, mpz_t scratch, const CubeTables& tables) {
    u64 residue = mpz_fdiv_ui(value, CUBE_PRODUCT);
    for (size_t i = 0; i < tables.is_residue.size(); ++i)
        if (!tables.is_residue[i][residue % CUBE_MODULI[i]]) return false;
    return mpz_root(scratch, value, 3) != 0;
}

struct SurvivorStats {
    u64 survivors = 0;
    u64 inconsistent = 0;
    std::vector<Hit> hits;
};

static void survivor_worker(Shared& shared, u64 high_begin, u64 high_end, SurvivorStats& stats) {
    const Config& config = shared.config;
    const int a = config.low_count;
    const int b = config.high_count;
    const u64 low_size = 1ull << a;
    std::vector<u32> trial_primes;
    u64 trial_product = 1;
    for (u32 p : shared.primes)
        if (p <= TRIAL_LIMIT) {
            trial_primes.push_back(p);
            trial_product *= p;
        }
    const CubeTables cube_tables;
    mpz_t high, value, rest, scratch, factorial;
    mpz_inits(high, value, rest, scratch, factorial, nullptr);
    std::vector<u64> event_primes;
    auto event_cursor = std::lower_bound(shared.events.begin(), shared.events.end(), (high_begin << a) << 28);
    for (u64 gray_high = high_begin; gray_high < high_end; ++gray_high) {
        mpz_fac_ui(high, config.max_index);
        for (int j = 0; j < b; ++j)
            if (gray_high >> j & 1) {
                mpz_fac_ui(factorial, a + 1 + j);
                mpz_add(high, high, factorial);
            }
        u64 row = gray_high << a;
        for (u64 g = 0; g < low_size; ++g) {
            if (!shared.low_alive[g]) continue;
            u64 pair = row | g;
            u64 word = shared.dead[pair >> 6].load(std::memory_order_relaxed);
            if (word >> (pair & 63) & 1) continue;
            ++stats.survivors;
            event_primes.clear();
            while (event_cursor != shared.events.end() && (*event_cursor >> 28) < pair) ++event_cursor;
            while (event_cursor != shared.events.end() && (*event_cursor >> 28) == pair) {
                event_primes.push_back(*event_cursor & ((1u << 28) - 1));
                ++event_cursor;
            }
            mpz_set_ui(value, shared.low_values[g]);
            mpz_add(value, value, high);
            mpz_set(rest, value);
            bool consistent = true;
            auto strip = [&](u32 p) {
                int exponent = 0;
                while (mpz_divisible_ui_p(rest, p)) {
                    mpz_divexact_ui(rest, rest, p);
                    ++exponent;
                }
                if (exponent == 1) consistent = false;
            };
            u64 trial_residue = mpz_fdiv_ui(rest, trial_product);
            for (u32 p : trial_primes)
                if (trial_residue % p == 0) strip(p);
            for (u64 p : event_primes) strip(static_cast<u32>(p));
            if (!consistent) {
                ++stats.inconsistent;
                continue;
            }
            bool powerful = mpz_cmp_ui(rest, 1) == 0 || mpz_perfect_square_p(rest) || is_cube(rest, scratch, cube_tables);
            if (!powerful) continue;
            Hit hit;
            char* text = mpz_get_str(nullptr, 10, value);
            hit.value = text;
            free(text);
            for (int j = 0; j < a; ++j)
                if (g >> j & 1) hit.indices.push_back(j + 1);
            for (int j = 0; j < b; ++j)
                if (gray_high >> j & 1) hit.indices.push_back(a + 1 + j);
            hit.indices.push_back(config.max_index);
            stats.hits.push_back(hit);
        }
    }
    mpz_clears(high, value, rest, scratch, factorial, nullptr);
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s N threads [skip_low_filter]\n", argv[0]);
        return 2;
    }
    auto start = std::chrono::steady_clock::now();
    Shared shared;
    Config& config = shared.config;
    config.max_index = atoi(argv[1]);
    config.threads = atoi(argv[2]);
    if (argc > 3) config.skip_low_filter = atoi(argv[3]) != 0;
    if (config.max_index < 1 || config.max_index > 40) return 2;
    config.low_count = std::min(20, config.max_index / 2);
    config.high_count = config.max_index - 1 - config.low_count;
    if (config.high_count > 20) return 2;
    const int a = config.low_count;
    const int b = config.high_count;

    mpz_t total, factorial, root, power;
    mpz_inits(total, factorial, root, power, nullptr);
    mpz_set_ui(total, 0);
    for (int n = 1; n <= config.max_index; ++n) {
        mpz_fac_ui(factorial, n);
        mpz_add(total, total, factorial);
    }
    mpz_root(root, total, config.bound_exponent);
    mpz_add_ui(root, root, 1);
    mpz_pow_ui(power, root, config.bound_exponent);
    if (mpz_cmp(power, total) <= 0) {
        fprintf(stderr, "bound check failed\n");
        return 1;
    }
    u64 bound = mpz_get_ui(root);
    if (std::max<u64>(bound, TRIAL_LIMIT) >= (1ull << 28)) {
        fprintf(stderr, "bound too large for the event encoding\n");
        return 1;
    }
    mpz_clears(total, factorial, root, power, nullptr);

    shared.primes = primes_up_to(std::max<u64>(bound, TRIAL_LIMIT));
    while (!shared.primes.empty() && shared.primes.back() > std::max<u64>(bound, TRIAL_LIMIT)) shared.primes.pop_back();

    const u64 low_size = 1ull << a;
    shared.low_values.assign(low_size, 0);
    for (u64 g = 0; g < low_size; ++g) {
        u64 sum = 0;
        u64 f = 1;
        for (int j = 0; j < a; ++j) {
            f *= static_cast<u64>(j + 1);
            if (g >> j & 1) sum += f;
        }
        shared.low_values[g] = sum;
    }
    shared.low_alive.assign(low_size, 1);
    int low_filter_primes = 0;
    if (!config.skip_low_filter) {
        for (u32 p : shared.primes) {
            if (legendre(a + 1, p) < 2) continue;
            ++low_filter_primes;
            u64 p2 = static_cast<u64>(p) * p;
            for (u64 g = 0; g < low_size; ++g)
                if (shared.low_values[g] % p == 0 && shared.low_values[g] % p2 != 0) shared.low_alive[g] = 0;
        }
    }
    u64 alive_count = 0;
    for (uint8_t flag : shared.low_alive) alive_count += flag;

    const u64 pair_count = 1ull << (a + b);
    shared.dead_words = (pair_count + 63) / 64;
    shared.dead = static_cast<std::atomic<u64>*>(calloc(shared.dead_words, sizeof(u64)));
    if (!shared.dead) {
        fprintf(stderr, "allocation failed\n");
        return 1;
    }
    printf("SETUP N=%d a=%d b=%d bound=%llu exponent=%d primes=%zu low_filter_primes=%d low_alive=%llu pairs=%llu seconds=%.1f\n",
           config.max_index, a, b, static_cast<unsigned long long>(bound), config.bound_exponent, shared.primes.size(),
           low_filter_primes, static_cast<unsigned long long>(alive_count), static_cast<unsigned long long>(pair_count),
           seconds_since(start));
    fflush(stdout);

    std::vector<std::thread> workers;
    for (int t = 0; t < config.threads; ++t) workers.emplace_back(sieve_worker, std::ref(shared));
    for (auto& worker : workers) worker.join();
    workers.clear();
    std::sort(shared.events.begin(), shared.events.end());
    printf("SIEVE matched=%llu events=%zu seconds=%.1f\n", static_cast<unsigned long long>(shared.matched_pairs.load()),
           shared.events.size(), seconds_since(start));
    fflush(stdout);

    const u64 high_size = 1ull << b;
    int pieces = std::max(1, config.threads * 8);
    std::vector<SurvivorStats> stats(pieces);
    std::atomic<int> next_piece{0};
    for (int t = 0; t < config.threads; ++t) {
        workers.emplace_back([&]() {
            while (true) {
                int piece = next_piece.fetch_add(1);
                if (piece >= pieces) break;
                u64 begin = high_size * piece / pieces;
                u64 end = high_size * (piece + 1) / pieces;
                survivor_worker(shared, begin, end, stats[piece]);
            }
        });
    }
    for (auto& worker : workers) worker.join();

    u64 survivors = 0, inconsistent = 0;
    std::vector<Hit> hits;
    for (auto& s : stats) {
        survivors += s.survivors;
        inconsistent += s.inconsistent;
        hits.insert(hits.end(), s.hits.begin(), s.hits.end());
    }
    std::sort(hits.begin(), hits.end(), [](const Hit& x, const Hit& y) {
        return x.value.size() != y.value.size() ? x.value.size() < y.value.size() : x.value < y.value;
    });
    for (const Hit& hit : hits) {
        printf("HIT N=%d m=%s S=", config.max_index, hit.value.c_str());
        for (size_t i = 0; i < hit.indices.size(); ++i) printf(i ? ",%d" : "%d", hit.indices[i]);
        printf("\n");
    }
    printf("RESULT N=%d bound=%llu survivors=%llu inconsistent=%llu hits=%zu seconds=%.1f\n", config.max_index,
           static_cast<unsigned long long>(bound), static_cast<unsigned long long>(survivors),
           static_cast<unsigned long long>(inconsistent), hits.size(), seconds_since(start));
    free(shared.dead);
    return 0;
}
