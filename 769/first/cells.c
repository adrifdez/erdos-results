#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DIM 8

typedef __int128 wide;

static int readLong(FILE *f, long long *out) { return fscanf(f, "%lld", out) == 1; }

static int markRange(uint64_t *bits, uint64_t from, uint64_t length) {
    while (length > 0) {
        uint64_t word = from >> 6, offset = from & 63;
        uint64_t take = 64 - offset < length ? 64 - offset : length;
        uint64_t mask = take == 64 ? ~0ULL : ((1ULL << take) - 1) << offset;
        if (bits[word] & mask) return 0;
        bits[word] |= mask;
        from += take;
        length -= take;
    }
    return 1;
}

static int check(const char *path, long long statedResidue, double cellLimit) {
    FILE *f = fopen(path, "r");
    if (!f) {
        printf("%s: FAIL missing file\n", path);
        return 0;
    }
    static char buffer[1 << 20];
    setvbuf(f, buffer, _IOFBF, sizeof buffer);
    long long n, s, size;
    if (!readLong(f, &n) || !readLong(f, &s) || !readLong(f, &size) || n < 1 || n > MAX_DIM || s < 1 || s > (1 << 15) ||
        size < 1) {
        printf("%s: FAIL bad header\n", path);
        fclose(f);
        return 0;
    }
    long long modulus = (1LL << n) - 1;
    if (statedResidue >= 0 && size % modulus != statedResidue) {
        printf("%s: FAIL residue: size %lld is %lld mod %lld, stated %lld\n", path, size, size % modulus, modulus,
               statedResidue);
        fclose(f);
        return 0;
    }
    double cells = 1;
    for (int i = 0; i < n; i++) cells *= (double)s;
    int marking = cells <= cellLimit;
    uint64_t *bits = NULL;
    if (marking) {
        bits = calloc(((uint64_t)cells + 63) / 64 + 1, sizeof(uint64_t));
        if (!bits) marking = 0;
    }
    wide volume = 0, full = 1;
    for (int i = 0; i < n; i++) full *= s;
    long long cube[MAX_DIM + 1];
    int ok = 1;
    const char *reason = "";
    for (long long c = 0; c < size && ok; c++) {
        for (int i = 0; i <= n; i++)
            if (!readLong(f, &cube[i])) {
                ok = 0;
                reason = "size: fewer cube lines than stated";
            }
        if (!ok) break;
        long long t = cube[n];
        if (t < 1) {
            ok = 0;
            reason = "outside: nonpositive side";
            break;
        }
        for (int i = 0; i < n; i++)
            if (cube[i] < 0 || cube[i] + t > s) {
                ok = 0;
                reason = "outside: cube leaves [0, s)^n";
            }
        if (!ok) break;
        wide v = 1;
        for (int i = 0; i < n; i++) v *= t;
        volume += v;
        if (!marking) continue;
        long long prefix[MAX_DIM];
        for (int i = 0; i < n - 1; i++) prefix[i] = 0;
        for (;;) {
            uint64_t base = 0;
            for (int i = 0; i < n - 1; i++) base = base * (uint64_t)s + (uint64_t)(cube[i] + prefix[i]);
            base = base * (uint64_t)s + (uint64_t)cube[n - 1];
            if (!markRange(bits, base, (uint64_t)t)) {
                ok = 0;
                reason = "overlap: a cell is covered twice";
                break;
            }
            int i = n - 2;
            while (i >= 0 && ++prefix[i] == t) prefix[i--] = 0;
            if (i < 0) break;
        }
    }
    if (ok) {
        long long extra;
        if (readLong(f, &extra)) {
            ok = 0;
            reason = "size: more numbers than stated";
        }
    }
    fclose(f);
    if (ok && volume != full) {
        ok = 0;
        reason = "volume: the cubes' volumes do not sum to s^n";
    }
    if (ok && marking) {
        uint64_t covered = 0, words = ((uint64_t)cells + 63) / 64;
        for (uint64_t w = 0; w < words; w++) covered += (uint64_t)__builtin_popcountll(bits[w]);
        if (covered != (uint64_t)cells) {
            ok = 0;
            reason = "gap: some cell is not covered";
        }
    }
    free(bits);
    if (!ok)
        printf("%s: FAIL %s\n", path, reason);
    else if (marking)
        printf("%s: OK cell by cell, dimension %lld side %lld size %lld\n", path, n, s, size);
    else
        printf("%s: SKIPPED cells (grid too large), inside and volume OK, dimension %lld side %lld size %lld\n", path, n,
               s, size);
    return ok ? (marking ? 1 : 2) : 0;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: cells DIMENSION DIRECTORY [MAX_CELLS] | cells file PATH RESIDUE [MAX_CELLS]\n");
        return 2;
    }
    if (strcmp(argv[1], "file") == 0) {
        if (argc < 4) return 2;
        double limit = argc > 4 ? atof(argv[4]) : 3e10;
        return check(argv[2], atoll(argv[3]), limit) == 1 ? 0 : 1;
    }
    int n = atoi(argv[1]);
    const char *directory = argv[2];
    double limit = argc > 3 ? atof(argv[3]) : 3e10;
    long long modulus = (1LL << n) - 1;
    char path[4200];
    snprintf(path, sizeof path, "%s/summary.txt", directory);
    FILE *f = fopen(path, "r");
    if (!f) {
        printf("%s: FAIL missing summary\n", path);
        return 1;
    }
    long long *stated = malloc(sizeof(long long) * modulus);
    for (long long r = 0; r < modulus; r++) stated[r] = -1;
    long long r, k, s;
    int failures = 0, skipped = 0;
    while (fscanf(f, "%lld %lld %lld", &r, &k, &s) == 3) {
        if (r < 0 || r >= modulus || stated[r] >= 0) {
            printf("%s: FAIL summary: class %lld out of range or repeated\n", path, r);
            failures++;
            continue;
        }
        stated[r] = k;
    }
    fclose(f);
    long long worst = 0;
    for (long long c = 0; c < modulus; c++) {
        if (stated[c] < 0) {
            printf("%s: FAIL missing class %lld\n", directory, c);
            failures++;
            continue;
        }
        snprintf(path, sizeof path, "%s/r%lld.txt", directory, c);
        FILE *g = fopen(path, "r");
        long long hn = 0, hs = 0, hk = -1;
        if (g) {
            if (fscanf(g, "%lld %lld %lld", &hn, &hs, &hk) != 3) hk = -1;
            fclose(g);
        }
        if (hn != n || hk != stated[c]) {
            printf("%s: FAIL header does not match the summary\n", path);
            failures++;
            continue;
        }
        int result = check(path, c, limit);
        if (result == 0) failures++;
        if (result == 2) skipped++;
        if (stated[c] > worst) worst = stated[c];
    }
    free(stated);
    if (failures)
        printf("FAILED: %d classes rejected\n", failures);
    else
        printf("ALL OK: dimension %d, %lld classes (%d without the cell check), worst size %lld, c(%d) <= %lld\n", n,
               modulus, skipped, worst, n, worst - modulus + 1);
    return failures ? 1 : 0;
}
