#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Cube {
    std::vector<long long> corner;
    long long side;
};

struct Outcome {
    bool ok = true;
    std::string reasons;
    void flag(const std::string &why) {
        ok = false;
        reasons += " " + why;
    }
};

static bool parse_strict_line(const std::string &line, std::vector<long long> &out) {
    out.clear();
    std::size_t i = 0;
    const std::size_t len = line.size();
    while (i < len) {
        const char ch = line[i];
        if (ch == ' ' || ch == '\t' || ch == '\r') {
            ++i;
            continue;
        }
        bool negative = false;
        if (ch == '-') {
            negative = true;
            ++i;
        }
        if (i >= len || line[i] < '0' || line[i] > '9') return false;
        long long value = 0;
        int digits = 0;
        while (i < len && line[i] >= '0' && line[i] <= '9') {
            value = value * 10 + (line[i] - '0');
            if (++digits > 15) return false;
            ++i;
        }
        if (i < len && line[i] != ' ' && line[i] != '\t' && line[i] != '\r') return false;
        out.push_back(negative ? -value : value);
    }
    return true;
}

static bool interiors_meet(const Cube &a, const Cube &b, int dim) {
    for (int i = 0; i < dim; ++i) {
        const long long lo = std::max(a.corner[i], b.corner[i]);
        const long long hi = std::min(a.corner[i] + a.side, b.corner[i] + b.side);
        if (lo >= hi) return false;
    }
    return true;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        std::cerr << "usage: " << argv[0] << " <file> <n> <expected_residue>\n";
        return 2;
    }
    const std::string path = argv[1];
    const int dim = std::stoi(argv[2]);
    const long long expected_residue = std::stoll(argv[3]);
    const long long modulus = (1LL << dim) - 1;

    std::ifstream in(path);
    if (!in) {
        std::cout << "FAIL " << path << " cannot open\n";
        return 1;
    }
    std::string line;
    std::vector<long long> fields;
    if (!std::getline(in, line) || !parse_strict_line(line, fields) || fields.size() != 3) {
        std::cout << "FAIL " << path << " bad header\n";
        return 1;
    }
    const long long header_dim = fields[0];
    const long long box = fields[1];
    const long long header_size = fields[2];
    if (header_dim != dim || box < 1 || header_size < 1) {
        std::cout << "FAIL " << path << " invalid header values\n";
        return 1;
    }

    Outcome outcome;
    std::vector<Cube> cubes;
    long long line_no = 1;
    bool seen_blank = false;
    while (std::getline(in, line)) {
        ++line_no;
        if (!parse_strict_line(line, fields)) {
            outcome.flag("unparsable_line_" + std::to_string(line_no));
            break;
        }
        if (fields.empty()) {
            seen_blank = true;
            continue;
        }
        if (seen_blank) {
            outcome.flag("content_after_blank_line_" + std::to_string(line_no));
            break;
        }
        if (static_cast<int>(fields.size()) != dim + 1) {
            outcome.flag("wrong_field_count_line_" + std::to_string(line_no));
            break;
        }
        Cube cube;
        cube.corner.assign(fields.begin(), fields.begin() + dim);
        cube.side = fields[dim];
        cubes.push_back(cube);
    }
    if (!outcome.ok) {
        std::cout << "FAIL " << path << outcome.reasons << "\n";
        return 1;
    }

    const long long count = static_cast<long long>(cubes.size());
    if (count != header_size) outcome.flag("count_mismatch");
    if (header_size % modulus != expected_residue) outcome.flag("residue_mismatch");

    __int128 volume = 0;
    __int128 box_volume = 1;
    for (int i = 0; i < dim; ++i) box_volume *= box;
    long long outside = 0;
    for (const Cube &cube : cubes) {
        bool inside = cube.side >= 1;
        for (int i = 0; i < dim && inside; ++i) {
            if (cube.corner[i] < 0 || cube.corner[i] + cube.side > box) inside = false;
        }
        if (!inside) ++outside;
        __int128 vol = 1;
        for (int i = 0; i < dim; ++i) vol *= cube.side;
        volume += vol;
    }
    if (outside) outcome.flag("outside=" + std::to_string(outside));
    if (volume != box_volume) outcome.flag("volume_mismatch");

    const long long bucket = 2;
    const long long per_axis = (box + bucket - 1) / bucket;
    long long bucket_total = 1;
    for (int i = 0; i < dim; ++i) bucket_total *= per_axis;
    std::vector<std::vector<int>> buckets(static_cast<std::size_t>(bucket_total));
    if (outside == 0) {
        for (int idx = 0; idx < static_cast<int>(cubes.size()); ++idx) {
            const Cube &cube = cubes[idx];
            std::vector<long long> lo(dim), hi(dim), cur(dim);
            for (int i = 0; i < dim; ++i) {
                lo[i] = cube.corner[i] / bucket;
                hi[i] = (cube.corner[i] + cube.side - 1) / bucket;
                cur[i] = lo[i];
            }
            for (;;) {
                long long key = 0;
                for (int i = 0; i < dim; ++i) key = key * per_axis + cur[i];
                buckets[static_cast<std::size_t>(key)].push_back(idx);
                int j = dim - 1;
                while (j >= 0) {
                    if (++cur[j] <= hi[j]) break;
                    cur[j] = lo[j];
                    --j;
                }
                if (j < 0) break;
            }
        }
    }
    long long overlapping_pairs = 0;
    long long pair_tests = 0;
    std::size_t largest_bucket = 0;
    for (const auto &members : buckets) {
        largest_bucket = std::max(largest_bucket, members.size());
        for (std::size_t a = 0; a < members.size(); ++a) {
            for (std::size_t b = a + 1; b < members.size(); ++b) {
                ++pair_tests;
                if (interiors_meet(cubes[members[a]], cubes[members[b]], dim)) ++overlapping_pairs;
            }
        }
    }
    if (overlapping_pairs) outcome.flag("overlapping_pairs=" + std::to_string(overlapping_pairs));

    std::cout << (outcome.ok ? "PASS " : "FAIL ") << path << " n=" << dim << " s=" << box
              << " header_size=" << header_size << " cubes=" << count
              << " residue=" << header_size % modulus << " expected=" << expected_residue
              << " volume_ok=" << (volume == box_volume ? 1 : 0) << " pair_tests=" << pair_tests
              << " largest_bucket=" << largest_bucket << outcome.reasons << "\n";
    return outcome.ok ? 0 : 1;
}
