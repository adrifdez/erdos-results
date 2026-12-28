#include <cstdint>
#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

static vector<int> primesUpTo(int n) {
    vector<char> composite(n + 1, 0);
    vector<int> primes;
    for (int i = 2; i <= n; ++i) {
        if (composite[i]) continue;
        primes.push_back(i);
        for (int j = 2 * i; j <= n; j += i) composite[j] = 1;
    }
    return primes;
}

static uint64_t supportMask(int a, const vector<int>& primes) {
    uint64_t mask = 0;
    for (size_t i = 0; i < primes.size(); ++i)
        if (a % primes[i] == 0) mask |= uint64_t(1) << i;
    return mask;
}

static uint64_t nextSameWeight(uint64_t x) {
    uint64_t smallest = x & (~x + 1);
    uint64_t ripple = x + smallest;
    uint64_t ones = x ^ ripple;
    ones = (ones >> 2) / smallest;
    return ripple | ones;
}

int main() {
    string line;
    long long total = 0, bad = 0;
    while (getline(cin, line)) {
        istringstream in(line);
        string tag;
        int n, r, M, size;
        if (!(in >> tag >> n >> r >> M >> size)) continue;
        vector<int> witness(size);
        for (int i = 0; i < size; ++i) in >> witness[i];
        ++total;
        string verdict = "GOOD";
        vector<char> seen(n + 1, 0);
        for (int a : witness) {
            if (a < 1 || a > n) { verdict = "RANGE"; break; }
            if (seen[a]) { verdict = "DUPLICATE"; break; }
            seen[a] = 1;
        }
        if (verdict == "GOOD" && size != M) verdict = "SIZE";
        int worst = -1;
        uint64_t worstSet = 0;
        if (verdict == "GOOD") {
            vector<int> primes = primesUpTo(n);
            int count = static_cast<int>(primes.size());
            if (count > 63) { verdict = "TOO-MANY-PRIMES"; }
            else {
                vector<uint64_t> masks;
                for (int a : witness) masks.push_back(supportMask(a, primes));
                int choose = r < count ? r : count;
                uint64_t limit = uint64_t(1) << count;
                uint64_t set = choose == 0 ? 0 : (uint64_t(1) << choose) - 1;
                while (true) {
                    int covered = 0;
                    for (uint64_t m : masks)
                        if ((m & ~set) == 0) ++covered;
                    if (covered > worst) { worst = covered; worstSet = set; }
                    if (choose == 0) break;
                    set = nextSameWeight(set);
                    if (set >= limit) break;
                }
                if (worst > r) verdict = "VIOLATED";
                if (verdict != "GOOD") {
                    string primesText;
                    for (int i = 0; i < count; ++i)
                        if (worstSet >> i & 1) primesText += " " + to_string(primes[i]);
                    verdict += " by" + primesText;
                }
            }
        }
        if (verdict.rfind("GOOD", 0) != 0) ++bad;
        printf("%s n=%d r=%d M=%d maxcover=%d %s\n", tag.c_str(), n, r, M, worst, verdict.c_str());
    }
    fprintf(stderr, "checked %lld witnesses, %lld bad\n", total, bad);
    return bad ? 1 : 0;
}
