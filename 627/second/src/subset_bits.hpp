#pragma once

#include <bit>
#include <cstdint>
#include <immintrin.h>

constexpr int subsetBitCount = 1024;

struct alignas(32) SubsetBits {
    std::uint64_t words[16];

    static SubsetBits none() { return SubsetBits{}; }

    static SubsetBits firstBits(int count) {
        SubsetBits result{};
        for (int i = 0; i < count; ++i) result.insert(i);
        return result;
    }

    void insert(int index) { words[index >> 6] |= std::uint64_t{1} << (index & 63); }
    void erase(int index) { words[index >> 6] &= ~(std::uint64_t{1} << (index & 63)); }
    bool contains(int index) const { return (words[index >> 6] >> (index & 63)) & 1; }

    __m256i lane(int i) const { return _mm256_load_si256(reinterpret_cast<const __m256i*>(words) + i); }
    void setLane(int i, __m256i value) { _mm256_store_si256(reinterpret_cast<__m256i*>(words) + i, value); }

    SubsetBits& operator&=(const SubsetBits& other) {
        for (int i = 0; i < 4; ++i) setLane(i, _mm256_and_si256(lane(i), other.lane(i)));
        return *this;
    }

    SubsetBits& operator|=(const SubsetBits& other) {
        for (int i = 0; i < 4; ++i) setLane(i, _mm256_or_si256(lane(i), other.lane(i)));
        return *this;
    }

    SubsetBits& subtract(const SubsetBits& other) {
        for (int i = 0; i < 4; ++i) setLane(i, _mm256_andnot_si256(other.lane(i), lane(i)));
        return *this;
    }

    friend SubsetBits operator&(SubsetBits left, const SubsetBits& right) { return left &= right; }

    bool operator==(const SubsetBits& other) const {
        for (int i = 0; i < 16; ++i) {
            if (words[i] != other.words[i]) return false;
        }
        return true;
    }

    bool empty() const {
        const __m256i low = _mm256_or_si256(lane(0), lane(1));
        const __m256i high = _mm256_or_si256(lane(2), lane(3));
        const __m256i all = _mm256_or_si256(low, high);
        return _mm256_testz_si256(all, all);
    }

    bool isSubsetOf(const SubsetBits& other) const {
        for (int i = 0; i < 4; ++i) {
            if (!_mm256_testc_si256(other.lane(i), lane(i))) return false;
        }
        return true;
    }

    int count() const {
        int total = 0;
        for (const std::uint64_t word : words) total += std::popcount(word);
        return total;
    }

    template <typename Visitor>
    void forEach(Visitor&& visit) const {
        for (int i = 0; i < 16; ++i) {
            for (std::uint64_t rest = words[i]; rest; rest &= rest - 1) visit(i * 64 + std::countr_zero(rest));
        }
    }
};

inline SubsetBits setsWhoseExtensionBelongs(const SubsetBits& family, int element) {
    static constexpr std::uint64_t withoutElement[6] = {0x5555555555555555u, 0x3333333333333333u, 0x0f0f0f0f0f0f0f0fu,
                                                        0x00ff00ff00ff00ffu, 0x0000ffff0000ffffu, 0x00000000ffffffffu};
    SubsetBits result;
    if (element < 6) {
        const __m256i pattern = _mm256_set1_epi64x(static_cast<long long>(withoutElement[element]));
        const __m128i shift = _mm_cvtsi32_si128(1 << element);
        for (int i = 0; i < 4; ++i) result.setLane(i, _mm256_and_si256(_mm256_srl_epi64(family.lane(i), shift), pattern));
        return result;
    }
    if (element == 6) {
        for (int i = 0; i < 4; ++i) result.setLane(i, _mm256_srli_si256(family.lane(i), 8));
        return result;
    }
    if (element == 7) {
        for (int i = 0; i < 4; ++i) result.setLane(i, _mm256_permute2x128_si256(family.lane(i), family.lane(i), 0x81));
        return result;
    }
    const __m256i zero = _mm256_setzero_si256();
    if (element == 8) {
        result.setLane(0, family.lane(1));
        result.setLane(1, zero);
        result.setLane(2, family.lane(3));
        result.setLane(3, zero);
        return result;
    }
    result.setLane(0, family.lane(2));
    result.setLane(1, family.lane(3));
    result.setLane(2, zero);
    result.setLane(3, zero);
    return result;
}
