#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using u128 = unsigned __int128;

struct Dissection {
    int dimension = 0;
    int64_t side = 0;
    int64_t declaredSize = 0;
    std::vector<int64_t> lo;
    std::vector<int64_t> hi;
};

static std::string readAll(const std::string& path, bool& ok) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    ok = f != nullptr;
    if (!ok) return {};
    std::string data;
    char buffer[1 << 16];
    size_t got;
    while ((got = std::fread(buffer, 1, sizeof(buffer), f)) > 0) data.append(buffer, got);
    std::fclose(f);
    return data;
}

struct LineReader {
    const std::string& text;
    size_t pos = 0;

    explicit LineReader(const std::string& t) : text(t) {}

    bool nextLine(std::vector<int64_t>& numbers, bool& malformed) {
        numbers.clear();
        malformed = false;
        while (pos < text.size()) {
            size_t end = text.find('\n', pos);
            if (end == std::string::npos) end = text.size();
            size_t i = pos;
            pos = end + 1;
            bool any = false;
            while (i < end) {
                const char c = text[i];
                if (c == ' ' || c == '\t' || c == '\r') {
                    i++;
                    continue;
                }
                bool negative = false;
                if (c == '-') {
                    negative = true;
                    i++;
                }
                if (i >= end || text[i] < '0' || text[i] > '9') {
                    malformed = true;
                    return true;
                }
                int64_t value = 0;
                int digits = 0;
                while (i < end && text[i] >= '0' && text[i] <= '9') {
                    value = value * 10 + (text[i] - '0');
                    if (++digits > 17) {
                        malformed = true;
                        return true;
                    }
                    i++;
                }
                if (i < end && text[i] != ' ' && text[i] != '\t' && text[i] != '\r') {
                    malformed = true;
                    return true;
                }
                numbers.push_back(negative ? -value : value);
                any = true;
            }
            if (any) return true;
        }
        return false;
    }
};

static bool powerFits(int64_t base, int exponent, u128& result) {
    result = 1;
    for (int i = 0; i < exponent; i++) {
        if (base != 0 && result > (~static_cast<u128>(0)) / static_cast<u128>(base)) return false;
        result *= static_cast<u128>(base);
    }
    return true;
}

struct Task {
    std::vector<int64_t> regionLo;
    std::vector<int64_t> regionHi;
    std::vector<int> ids;
};

static bool pairwiseDisjoint(const Dissection& d, std::string& reason) {
    const int n = d.dimension;
    const size_t count = d.lo.size() / n;
    std::vector<Task> stack;
    Task root;
    root.regionLo.assign(n, 0);
    root.regionHi.assign(n, d.side);
    root.ids.resize(count);
    for (size_t i = 0; i < count; i++) root.ids[i] = static_cast<int>(i);
    stack.push_back(std::move(root));
    std::vector<int64_t> candidates;
    while (!stack.empty()) {
        Task task = std::move(stack.back());
        stack.pop_back();
        if (task.ids.size() <= 1) continue;
        std::vector<int64_t> lo(n), hi(n);
        for (int a = 0; a < n; a++) {
            lo[a] = INT64_MAX;
            hi[a] = INT64_MIN;
        }
        for (int id : task.ids)
            for (int a = 0; a < n; a++) {
                lo[a] = std::min(lo[a], std::max(d.lo[id * n + a], task.regionLo[a]));
                hi[a] = std::max(hi[a], std::min(d.hi[id * n + a], task.regionHi[a]));
            }
        int bestAxis = -1;
        int64_t bestCut = 0;
        size_t bestCost = SIZE_MAX;
        for (int a = 0; a < n; a++) {
            candidates.clear();
            for (int id : task.ids) {
                const int64_t l = d.lo[id * n + a], h = d.hi[id * n + a];
                if (l > lo[a] && l < hi[a]) candidates.push_back(l);
                if (h > lo[a] && h < hi[a]) candidates.push_back(h);
            }
            if (candidates.empty()) continue;
            std::nth_element(candidates.begin(), candidates.begin() + candidates.size() / 2, candidates.end());
            const int64_t cut = candidates[candidates.size() / 2];
            size_t left = 0, right = 0;
            for (int id : task.ids) {
                if (d.lo[id * n + a] < cut) left++;
                if (d.hi[id * n + a] > cut) right++;
            }
            const size_t cost = std::max(left, right);
            if (cost < bestCost) {
                bestCost = cost;
                bestAxis = a;
                bestCut = cut;
            }
        }
        if (bestAxis < 0) {
            char text[160];
            std::snprintf(text, sizeof(text), "overlap: cubes %d and %d share a region", task.ids[0], task.ids[1]);
            reason = text;
            return false;
        }
        Task left, right;
        left.regionLo = lo;
        left.regionHi = hi;
        right.regionLo = lo;
        right.regionHi = hi;
        left.regionHi[bestAxis] = bestCut;
        right.regionLo[bestAxis] = bestCut;
        for (int id : task.ids) {
            if (d.lo[id * n + bestAxis] < bestCut) left.ids.push_back(id);
            if (d.hi[id * n + bestAxis] > bestCut) right.ids.push_back(id);
        }
        task.ids.clear();
        task.ids.shrink_to_fit();
        stack.push_back(std::move(left));
        stack.push_back(std::move(right));
    }
    return true;
}

static bool verifyFile(const std::string& path, int dimension, int residue, int64_t size, int64_t side,
                       std::string& reason) {
    bool ok;
    const std::string text = readAll(path, ok);
    if (!ok) {
        reason = "cannot read file";
        return false;
    }
    LineReader reader(text);
    std::vector<int64_t> numbers;
    bool malformed;
    if (!reader.nextLine(numbers, malformed) || malformed || numbers.size() != 3) {
        reason = "bad header";
        return false;
    }
    Dissection d;
    d.dimension = static_cast<int>(numbers[0]);
    d.side = numbers[1];
    d.declaredSize = numbers[2];
    if (d.dimension != dimension) {
        reason = "dimension differs from expected";
        return false;
    }
    if (size < 0) size = d.declaredSize;
    if (side < 0) side = d.side;
    if (d.side != side || d.declaredSize != size) {
        reason = "header differs from summary";
        return false;
    }
    if (d.side < 1 || d.declaredSize < 1) {
        reason = "non-positive side or size";
        return false;
    }
    const int n = dimension;
    const int64_t modulus = (int64_t{1} << n) - 1;
    if (((size % modulus) + modulus) % modulus != residue) {
        reason = "size has the wrong residue";
        return false;
    }
    u128 target;
    if (!powerFits(d.side, n, target)) {
        reason = "side too large for exact volume";
        return false;
    }
    u128 volume = 0;
    int64_t lines = 0;
    while (reader.nextLine(numbers, malformed)) {
        if (malformed || static_cast<int>(numbers.size()) != n + 1) {
            reason = "malformed cube line";
            return false;
        }
        lines++;
        if (lines > d.declaredSize) {
            reason = "more cube lines than the declared size";
            return false;
        }
        const int64_t t = numbers[n];
        if (t < 1) {
            reason = "cube side below 1";
            return false;
        }
        for (int a = 0; a < n; a++) {
            const int64_t x = numbers[a];
            if (x < 0 || t > d.side || x > d.side - t) {
                reason = "cube outside the big cube";
                return false;
            }
            d.lo.push_back(x);
            d.hi.push_back(x + t);
        }
        u128 v;
        powerFits(t, n, v);
        volume += v;
        if (volume > target) {
            reason = "volume exceeds the big cube";
            return false;
        }
    }
    if (lines != d.declaredSize) {
        reason = "fewer cube lines than the declared size";
        return false;
    }
    if (volume != target) {
        reason = "total volume differs from side^n";
        return false;
    }
    return pairwiseDisjoint(d, reason);
}

int main(int argc, char** argv) {
    if (argc == 5 && std::string(argv[1]) == "--file") {
        const int n = std::atoi(argv[3]);
        const int residue = std::atoi(argv[4]);
        if (n < 1 || n > 12) return 2;
        std::string reason;
        if (verifyFile(argv[2], n, residue, -1, -1, reason)) {
            std::printf("OK %s\n", argv[2]);
            return 0;
        }
        std::printf("FAIL %s %s\n", argv[2], reason.c_str());
        return 1;
    }
    if (argc != 3) {
        std::fprintf(stderr, "usage: check <dir> <n> | check --file <path> <n> <residue>\n");
        return 2;
    }
    const std::string dir = argv[1];
    const int n = std::atoi(argv[2]);
    if (n < 1 || n > 12) return 2;
    const int64_t modulus = (int64_t{1} << n) - 1;
    bool ok;
    const std::string summary = readAll(dir + "/summary.txt", ok);
    if (!ok) {
        std::printf("FAIL cannot read summary\n");
        return 1;
    }
    LineReader reader(summary);
    std::vector<int64_t> numbers;
    bool malformed;
    std::map<int64_t, std::pair<int64_t, int64_t>> entries;
    bool failed = false;
    while (reader.nextLine(numbers, malformed)) {
        if (malformed || numbers.size() != 3 || numbers[0] < 0 || numbers[0] >= modulus ||
            entries.count(numbers[0])) {
            std::printf("FAIL malformed or repeated summary line\n");
            return 1;
        }
        entries[numbers[0]] = {numbers[1], numbers[2]};
    }
    if (static_cast<int64_t>(entries.size()) != modulus) {
        std::printf("FAIL summary does not list every residue\n");
        return 1;
    }
    int64_t worst = 0;
    for (const auto& [residue, info] : entries) {
        std::string reason;
        const std::string path = dir + "/r" + std::to_string(residue) + ".txt";
        if (verifyFile(path, n, static_cast<int>(residue), info.first, info.second, reason)) {
            std::printf("OK r=%lld size=%lld s=%lld\n", static_cast<long long>(residue),
                        static_cast<long long>(info.first), static_cast<long long>(info.second));
            worst = std::max(worst, info.first);
        } else {
            std::printf("FAIL r=%lld %s\n", static_cast<long long>(residue), reason.c_str());
            failed = true;
        }
    }
    if (failed) {
        std::printf("RESULT FAIL\n");
        return 1;
    }
    std::printf("RESULT OK n=%d worst=%lld bound=%lld\n", n, static_cast<long long>(worst),
                static_cast<long long>(worst - modulus + 1));
    return 0;
}
