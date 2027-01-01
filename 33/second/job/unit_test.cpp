#define main sq2_main
#include SQ2_SOURCE
#undef main

#include <random>

int main() {
    int failures = 0;
    setup(20, 145);
    cache.init(12);
    std::mt19937_64 rng(12345);
    for (int trial = 0; trial < 2000; trial++) {
        uint64_t a[W] = {0, 0, 0, 0, 0};
        uint64_t b[W] = {0, 0, 0, 0, 0};
        for (int i = 0; i < NWORDS; i++) {
            a[i] = rng() & allMask[i];
            b[i] = a[i];
        }
        int flip = (int)(rng() % (M + 1));
        b[flip >> 6] ^= 1ULL << (flip & 63);
        int stored = 2 + (int)(rng() % 10);
        cache.store(a, stored);
        for (int r = 2; r <= 14; r++) {
            bool want = r <= stored;
            if (cache.fails(a, r) != want) failures++;
            if (cache.fails(b, r)) failures++;
        }
    }
    for (int trial = 0; trial < 20000; trial++) {
        int n = 1 + (int)(rng() % 300);
        int r = 1 + (int)(rng() % n);
        std::vector<int32_t> w(n);
        for (auto& x : w) x = (int32_t)(rng() % (trial % 2 ? 50 : 100000000));
        int top[MAXP];
        int32_t tau;
        int32_t guess = (int32_t)(rng() % 100000000);
        int64_t T = topSelect(w.data(), n, r, guess, top, tau);
        std::vector<int32_t> s = w;
        std::sort(s.begin(), s.end(), std::greater<int32_t>());
        int64_t want = 0;
        for (int i = 0; i < r; i++) want += s[i];
        if (T != want || tau != s[r - 1]) failures++;
        std::vector<int> idx(top, top + r);
        std::sort(idx.begin(), idx.end());
        if (std::adjacent_find(idx.begin(), idx.end()) != idx.end()) failures++;
        int64_t sumIdx = 0;
        for (int d : idx) sumIdx += w[d];
        if (sumIdx != T) failures++;
    }
    printf("unit test failures=%d\n", failures);
    return failures ? 1 : 0;
}
