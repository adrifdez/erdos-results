#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DIM 8

typedef __int128 wide;

typedef struct {
    int dim;
    int64_t side;
    int64_t size;
    int64_t *cubes;
    char problem[256];
} Dissection;

typedef struct {
    const Dissection *d;
    int64_t *keys;
    int64_t nodes;
    int64_t maxDepth;
    int64_t work;
} Checker;

typedef struct {
    const char *at;
    const char *end;
} Cursor;

static int readLine(Cursor *cur, int64_t *numbers, int expected, int *count) {
    *count = 0;
    for (;;) {
        while (cur->at < cur->end && (*cur->at == ' ' || *cur->at == '\t' || *cur->at == '\r')) cur->at++;
        if (cur->at == cur->end) return *count > 0 ? 1 : 0;
        if (*cur->at == '\n') {
            cur->at++;
            return 1;
        }
        int negative = 0;
        if (*cur->at == '-') {
            negative = 1;
            cur->at++;
        }
        if (cur->at == cur->end || *cur->at < '0' || *cur->at > '9') return -1;
        int64_t value = 0;
        while (cur->at < cur->end && *cur->at >= '0' && *cur->at <= '9') {
            if (value > (INT64_MAX - 9) / 10) return -1;
            value = value * 10 + (*cur->at++ - '0');
        }
        if (cur->at < cur->end && *cur->at != ' ' && *cur->at != '\t' && *cur->at != '\r' && *cur->at != '\n')
            return -1;
        if (*count < expected) numbers[*count] = negative ? -value : value;
        (*count)++;
    }
}

static char *slurp(const char *path, size_t *length) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    size_t capacity = 1 << 20, used = 0;
    char *data = malloc(capacity);
    for (;;) {
        if (used == capacity) {
            capacity *= 2;
            data = realloc(data, capacity);
        }
        size_t got = fread(data + used, 1, capacity - used, f);
        if (got == 0) break;
        used += got;
    }
    fclose(f);
    *length = used;
    return data;
}

static int load(const char *path, Dissection *d) {
    memset(d, 0, sizeof *d);
    size_t length;
    char *data = slurp(path, &length);
    if (!data) {
        snprintf(d->problem, sizeof d->problem, "missing file");
        return 0;
    }
    Cursor cur = {data, data + length};
    int64_t header[4];
    int count, ok = 1;
    if (readLine(&cur, header, 3, &count) != 1 || count != 3) {
        snprintf(d->problem, sizeof d->problem, "bad header");
        ok = 0;
    } else if (header[0] < 1 || header[0] > MAX_DIM || header[1] < 1 || header[1] > (1 << 15) || header[2] < 1) {
        snprintf(d->problem, sizeof d->problem, "bad header values");
        ok = 0;
    }
    if (ok) {
        d->dim = (int)header[0];
        d->side = header[1];
        d->size = header[2];
        d->cubes = malloc(sizeof(int64_t) * (d->dim + 1) * d->size);
        if (!d->cubes) {
            snprintf(d->problem, sizeof d->problem, "out of memory");
            ok = 0;
        }
    }
    int64_t line[MAX_DIM + 2];
    for (int64_t c = 0; ok && c < d->size; c++) {
        int status = readLine(&cur, line, d->dim + 1, &count);
        if (status != 1 || count != d->dim + 1) {
            snprintf(d->problem, sizeof d->problem, "size: line %lld of cubes is missing or malformed",
                     (long long)(c + 1));
            ok = 0;
            break;
        }
        memcpy(d->cubes + c * (d->dim + 1), line, sizeof(int64_t) * (d->dim + 1));
    }
    while (ok) {
        int status = readLine(&cur, line, d->dim + 1, &count);
        if (status == 0) break;
        if (status < 0 || count > 0) {
            snprintf(d->problem, sizeof d->problem, "size: more cube lines than the header states");
            ok = 0;
        }
    }
    free(data);
    return ok;
}

static int insideAndVolume(Dissection *d) {
    const int n = d->dim;
    wide total = 0, full = 1;
    for (int i = 0; i < n; i++) full *= d->side;
    for (int64_t c = 0; c < d->size; c++) {
        const int64_t *cube = d->cubes + c * (n + 1);
        int64_t t = cube[n];
        if (t < 1) {
            snprintf(d->problem, sizeof d->problem, "outside: cube %lld has side %lld", (long long)c, (long long)t);
            return 0;
        }
        for (int i = 0; i < n; i++)
            if (cube[i] < 0 || cube[i] > d->side - t) {
                snprintf(d->problem, sizeof d->problem, "outside: cube %lld leaves [0, s)^n", (long long)c);
                return 0;
            }
        wide v = 1;
        for (int i = 0; i < n; i++) v *= t;
        total += v;
    }
    if (total != full) {
        snprintf(d->problem, sizeof d->problem, "volume: the cubes' volumes do not sum to s^n");
        return 0;
    }
    return 1;
}

static int compareInt64(const void *a, const void *b) {
    int64_t x = *(const int64_t *)a, y = *(const int64_t *)b;
    return (x > y) - (x < y);
}

static int checkRegion(Checker *ck, int64_t *lo, int64_t *hi, int64_t *items, int64_t count, int64_t depth) {
    const Dissection *d = ck->d;
    const int n = d->dim;
    ck->nodes++;
    ck->work += count;
    if (depth > ck->maxDepth) ck->maxDepth = depth;
    if (count == 0) return 0;
    wide regionVolume = 1, covered = 0;
    for (int i = 0; i < n; i++) regionVolume *= hi[i] - lo[i];
    for (int64_t k = 0; k < count; k++) {
        const int64_t *cube = d->cubes + items[k] * (n + 1);
        wide v = 1;
        for (int i = 0; i < n; i++) {
            int64_t a = cube[i] > lo[i] ? cube[i] : lo[i];
            int64_t b = cube[i] + cube[n] < hi[i] ? cube[i] + cube[n] : hi[i];
            v *= b - a;
        }
        covered += v;
    }
    if (covered != regionVolume) return 0;
    if (count == 1) return 1;
    int bestAxis = -1;
    int64_t bestCut = 0, bestCrossing = INT64_MAX, bestLarger = INT64_MAX;
    int64_t *starts = ck->keys, *ends = ck->keys + count;
    for (int axis = 0; axis < n; axis++) {
        int64_t interior = 0;
        for (int64_t k = 0; k < count; k++) {
            const int64_t *cube = d->cubes + items[k] * (n + 1);
            starts[k] = cube[axis];
            ends[k] = cube[axis] + cube[n];
            if (starts[k] > lo[axis] || ends[k] < hi[axis]) interior = 1;
        }
        if (!interior) continue;
        qsort(starts, count, sizeof(int64_t), compareInt64);
        qsort(ends, count, sizeof(int64_t), compareInt64);
        int64_t s = 0, e = 0;
        while (s < count || e < count) {
            int64_t cut;
            if (e >= count || (s < count && starts[s] <= ends[e]))
                cut = starts[s];
            else
                cut = ends[e];
            while (s < count && starts[s] < cut) s++;
            while (e < count && ends[e] <= cut) e++;
            if (cut > lo[axis] && cut < hi[axis]) {
                int64_t left = s, right = count - e, crossing = left + right - count;
                int64_t larger = left > right ? left : right;
                if (crossing < bestCrossing || (crossing == bestCrossing && larger < bestLarger)) {
                    bestAxis = axis;
                    bestCut = cut;
                    bestCrossing = crossing;
                    bestLarger = larger;
                }
            }
            while (s < count && starts[s] == cut) s++;
            while (e < count && ends[e] == cut) e++;
        }
    }
    if (bestAxis < 0) return 0;
    int64_t leftCount = 0;
    for (int64_t k = 0; k < count; k++)
        if (d->cubes[items[k] * (n + 1) + bestAxis] < bestCut) {
            int64_t swap = items[k];
            items[k] = items[leftCount];
            items[leftCount++] = swap;
        }
    int64_t savedHi = hi[bestAxis], savedLo = lo[bestAxis];
    hi[bestAxis] = bestCut;
    int ok = checkRegion(ck, lo, hi, items, leftCount, depth + 1);
    hi[bestAxis] = savedHi;
    if (!ok) return 0;
    int64_t rightStart = count;
    for (int64_t k = count - 1; k >= 0; k--) {
        const int64_t *cube = d->cubes + items[k] * (n + 1);
        if (cube[bestAxis] + cube[n] > bestCut) {
            int64_t swap = items[k];
            items[k] = items[--rightStart];
            items[rightStart] = swap;
        }
    }
    lo[bestAxis] = bestCut;
    ok = checkRegion(ck, lo, hi, items + rightStart, count - rightStart, depth + 1);
    lo[bestAxis] = savedLo;
    return ok;
}

static int checkTiling(Dissection *d, int64_t *nodes, int64_t *work, int64_t *depth) {
    Checker ck = {d, malloc(sizeof(int64_t) * 2 * d->size), 0, 0, 0};
    int64_t *items = malloc(sizeof(int64_t) * d->size);
    for (int64_t k = 0; k < d->size; k++) items[k] = k;
    int64_t lo[MAX_DIM], hi[MAX_DIM];
    for (int i = 0; i < d->dim; i++) {
        lo[i] = 0;
        hi[i] = d->side;
    }
    int ok = checkRegion(&ck, lo, hi, items, d->size, 0);
    free(items);
    free(ck.keys);
    *nodes = ck.nodes;
    *work = ck.work;
    *depth = ck.maxDepth;
    if (!ok) snprintf(d->problem, sizeof d->problem, "overlap: two cubes share interior points (or a gap)");
    return ok;
}

static int verifyFile(const char *path, int expectedDim, int64_t expectedResidue, int64_t expectedSize,
                      int64_t expectedSide, int64_t *sizeOut, int64_t *sideOut) {
    Dissection d;
    int ok = load(path, &d);
    int64_t nodes = 0, work = 0, depth = 0;
    if (ok && expectedDim > 0 && d.dim != expectedDim) {
        snprintf(d.problem, sizeof d.problem, "dimension: header says %d", d.dim);
        ok = 0;
    }
    if (ok) {
        int64_t modulus = ((int64_t)1 << d.dim) - 1;
        if (expectedResidue >= 0 && d.size % modulus != expectedResidue) {
            snprintf(d.problem, sizeof d.problem, "residue: size %lld is %lld mod %lld, stated %lld",
                     (long long)d.size, (long long)(d.size % modulus), (long long)modulus, (long long)expectedResidue);
            ok = 0;
        } else if (expectedSize >= 0 && (d.size != expectedSize || d.side != expectedSide)) {
            snprintf(d.problem, sizeof d.problem, "summary: file has size %lld side %lld, summary %lld %lld",
                     (long long)d.size, (long long)d.side, (long long)expectedSize, (long long)expectedSide);
            ok = 0;
        }
    }
    if (ok) ok = insideAndVolume(&d);
    if (ok) ok = checkTiling(&d, &nodes, &work, &depth);
    if (ok)
        printf("%s: OK dimension %d side %lld size %lld (nodes %lld, work %lld, depth %lld)\n", path, d.dim,
               (long long)d.side, (long long)d.size, (long long)nodes, (long long)work, (long long)depth);
    else
        printf("%s: FAIL %s\n", path, d.problem);
    if (sizeOut) *sizeOut = d.size;
    if (sideOut) *sideOut = d.side;
    free(d.cubes);
    return ok;
}

static int verifyDirectory(int dim, const char *directory) {
    const int64_t modulus = ((int64_t)1 << dim) - 1;
    char path[4096];
    snprintf(path, sizeof path, "%s/summary.txt", directory);
    FILE *f = fopen(path, "r");
    if (!f) {
        printf("%s: FAIL missing summary\n", path);
        return 0;
    }
    int64_t *size = malloc(sizeof(int64_t) * modulus), *side = malloc(sizeof(int64_t) * modulus);
    int *seen = calloc(modulus, sizeof(int));
    int ok = 1;
    long long r, k, s;
    int fields;
    while ((fields = fscanf(f, "%lld %lld %lld", &r, &k, &s)) == 3) {
        if (r < 0 || r >= modulus || seen[r]) {
            printf("%s: FAIL summary: class %lld out of range or repeated\n", path, r);
            ok = 0;
            continue;
        }
        seen[r] = 1;
        size[r] = k;
        side[r] = s;
    }
    if (fields != EOF) {
        printf("%s: FAIL summary: malformed line\n", path);
        ok = 0;
    }
    fclose(f);
    int64_t worst = 0;
    int failures = 0;
    for (int64_t c = 0; c < modulus; c++) {
        if (!seen[c]) {
            printf("%s: FAIL missing class %lld\n", directory, (long long)c);
            ok = 0;
            failures++;
            continue;
        }
        snprintf(path, sizeof path, "%s/r%lld.txt", directory, (long long)c);
        if (!verifyFile(path, dim, c, size[c], side[c], NULL, NULL)) {
            ok = 0;
            failures++;
            continue;
        }
        if (size[c] > worst) worst = size[c];
    }
    if (ok)
        printf("ALL OK: dimension %d, %lld classes, worst size %lld, every k >= %lld is a size, c(%d) <= %lld\n", dim,
               (long long)modulus, (long long)worst, (long long)(worst - modulus + 1), dim,
               (long long)(worst - modulus + 1));
    else
        printf("FAILED: %d classes rejected\n", failures);
    free(size);
    free(side);
    free(seen);
    return ok;
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "file") != 0) return verifyDirectory(atoi(argv[1]), argv[2]) ? 0 : 1;
    if (argc == 4 && strcmp(argv[1], "file") == 0) {
        int64_t size, side;
        return verifyFile(argv[2], 0, atoll(argv[3]), -1, -1, &size, &side) ? 0 : 1;
    }
    fprintf(stderr, "usage: verify DIMENSION DIRECTORY | verify file PATH RESIDUE\n");
    return 2;
}
