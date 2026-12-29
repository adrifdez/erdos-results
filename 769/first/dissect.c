#include <errno.h>
#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define MAX_DIM 7
#define MAX_SIDE 64
#define MAX_PADDED 128
#define BINOMIAL_ROWS 96
#define INF (1 << 28)
#define LIMIT ((1 << 30) + (1 << 29))

enum { KIND_NONE, KIND_UNIT, KIND_SCALE, KIND_CUT, KIND_PIN };

typedef struct {
    uint8_t kind;
    uint8_t axisA;
    uint8_t axisB;
    uint8_t first;
    uint8_t second;
    uint8_t third;
} Choice;

typedef struct {
    uint8_t done;
    uint8_t row;
    uint8_t parts[5];
} Resolution;

typedef struct {
    int64_t num;
    int64_t den;
} Ratio;

typedef struct {
    int collecting;
    int64_t denominatorLcm;
    int64_t *cubes;
    int64_t cubeCount;
    int64_t cubeCapacity;
} Emitter;

typedef struct {
    int64_t pieceBox[MAX_SIDE + 1][MAX_SIDE + 1];
    int32_t lower[MAX_SIDE + 1][MAX_PADDED];
    int32_t upper[MAX_SIDE + 1][2 * MAX_PADDED];
} Workspace;

typedef void (*Convolver)(const int32_t *restrict, const int32_t *restrict, int32_t *restrict, int);

static int dim, maxSide, pinSide, scaleAll, modulus, padded, stride;
static int64_t boxCount;
static int64_t binomial[BINOMIAL_ROWS][MAX_DIM + 2];
static uint8_t *boxSides;
static int64_t *shapeBox;
static int32_t *values;
static int32_t *shapeValues;
static Choice *choices;
static Resolution *resolutions;
static Convolver minConvolve;

#define DEFINE_MIN_CONVOLVE(width)                                                                       \
    static void minConvolve##width(const int32_t *restrict a, const int32_t *restrict b2,               \
                                   int32_t *restrict acc, int m) {                                      \
        int32_t local[width];                                                                            \
        for (int k = 0; k < width; k++) local[k] = acc[k];                                               \
        for (int i = 0; i < m; i++) {                                                                    \
            const int32_t shift = a[i];                                                                  \
            const int32_t *source = b2 + m - i;                                                          \
            for (int k = 0; k < width; k++) {                                                            \
                const int32_t candidate = shift + source[k];                                             \
                local[k] = candidate < local[k] ? candidate : local[k];                                  \
            }                                                                                            \
        }                                                                                                \
        for (int k = 0; k < width; k++) acc[k] = local[k];                                               \
    }

DEFINE_MIN_CONVOLVE(8)
DEFINE_MIN_CONVOLVE(16)
DEFINE_MIN_CONVOLVE(32)
DEFINE_MIN_CONVOLVE(64)
DEFINE_MIN_CONVOLVE(128)

static void fail(const char *message) {
    fprintf(stderr, "error: %s\n", message);
    exit(1);
}

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static int64_t gcd64(int64_t a, int64_t b) {
    while (b) {
        int64_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static Ratio reduced(int64_t num, int64_t den) {
    int64_t g = gcd64(num, den);
    return (Ratio){num / g, den / g};
}

static void sortWithOrder(const int *sides, int *sorted, int *order) {
    for (int i = 0; i < dim; i++) order[i] = i;
    for (int i = 1; i < dim; i++) {
        int current = order[i], j = i - 1;
        while (j >= 0 && sides[order[j]] > sides[current]) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = current;
    }
    for (int i = 0; i < dim; i++) sorted[i] = sides[order[i]];
}

static int64_t rankSorted(const int *sorted) {
    int64_t rank = 0;
    for (int i = 0; i < dim; i++) rank += binomial[sorted[i] - 1 + i][i + 1];
    return rank;
}

static int64_t boxOf(const int *sides) {
    int sorted[MAX_DIM], order[MAX_DIM];
    sortWithOrder(sides, sorted, order);
    return rankSorted(sorted);
}

static int32_t *rowOf(int64_t box) { return values + box * stride; }

static Choice *choiceOf(int64_t box) { return choices + box * modulus; }

static int32_t *shapeRowOf(int64_t box) { return shapeValues + shapeBox[box] * modulus; }

static void loadSides(int64_t box, int *sides) {
    for (int i = 0; i < dim; i++) sides[i] = boxSides[box * dim + i];
}

static int isCube(const int *sides) {
    for (int i = 1; i < dim; i++)
        if (sides[i] != sides[0]) return 0;
    return 1;
}

static int sidesGcd(const int *sides) {
    int g = 0;
    for (int i = 0; i < dim; i++) g = (int)gcd64(g, sides[i]);
    return g;
}

static int usesShape(int64_t box) {
    int sides[MAX_DIM];
    loadSides(box, sides);
    return scaleAll || isCube(sides);
}

static void fillLimit(int32_t *acc, int width) {
    for (int k = 0; k < width; k++) acc[k] = LIMIT;
}

static void doubleInto(const int32_t *plain, int32_t *doubled) {
    for (int j = 0; j < stride; j++) doubled[j] = plain[j % modulus];
}

static void enumerateBoxes(int position, int lowest, int *sides) {
    if (position == dim) {
        int64_t rank = rankSorted(sides);
        for (int i = 0; i < dim; i++) boxSides[rank * dim + i] = (uint8_t)sides[i];
        int g = sidesGcd(sides), primitive[MAX_DIM];
        for (int i = 0; i < dim; i++) primitive[i] = sides[i] / g;
        shapeBox[rank] = rankSorted(primitive);
        return;
    }
    for (int side = lowest; side <= maxSide; side++) {
        sides[position] = side;
        enumerateBoxes(position + 1, side, sides);
    }
}

static void improve(int32_t *best, Choice *bestChoice, const int32_t *candidate, Choice choice) {
    for (int r = 0; r < modulus; r++)
        if (candidate[r] < best[r]) {
            best[r] = candidate[r];
            bestChoice[r] = choice;
        }
}

static void guillotineCuts(const int *sides, int32_t *best, Choice *bestChoice) {
    int32_t acc[MAX_PADDED];
    int pieceSides[MAX_DIM];
    for (int axis = 0; axis < dim; axis++) {
        if (axis > 0 && sides[axis] == sides[axis - 1]) continue;
        for (int cut = 1; cut <= sides[axis] / 2; cut++) {
            memcpy(pieceSides, sides, sizeof(int) * dim);
            pieceSides[axis] = cut;
            int64_t first = boxOf(pieceSides);
            pieceSides[axis] = sides[axis] - cut;
            int64_t second = boxOf(pieceSides);
            fillLimit(acc, padded);
            minConvolve(rowOf(first), rowOf(second), acc, modulus);
            improve(best, bestChoice, acc, (Choice){KIND_CUT, (uint8_t)axis, 0, (uint8_t)cut, 0, 0});
        }
    }
}

static void pinwheelsForPair(const int *sides, int axisA, int axisB, int32_t *best, Choice *bestChoice,
                             Workspace *ws) {
    const int width = sides[axisA], height = sides[axisB];
    int pieceSides[MAX_DIM];
    memcpy(pieceSides, sides, sizeof(int) * dim);
    for (int w = 1; w <= width; w++)
        for (int h = 1; h <= height; h++) {
            pieceSides[axisA] = w;
            pieceSides[axisB] = h;
            ws->pieceBox[w][h] = boxOf(pieceSides);
        }
    int32_t plain[MAX_PADDED], merged[MAX_PADDED], result[MAX_PADDED];
    for (int x1 = 1; x1 <= width - 2; x1++)
        for (int x2 = x1 + 1; x2 <= width - 1 && x1 + x2 <= width; x2++) {
            const int balanced = x1 + x2 == width;
            for (int y = 1; y <= height - 1; y++) {
                fillLimit(ws->lower[y], padded);
                minConvolve(rowOf(ws->pieceBox[x2][y]), rowOf(ws->pieceBox[x1][height - y]), ws->lower[y], modulus);
                fillLimit(plain, padded);
                minConvolve(rowOf(ws->pieceBox[width - x2][y]), rowOf(ws->pieceBox[width - x1][height - y]), plain,
                            modulus);
                doubleInto(plain, ws->upper[y]);
            }
            for (int gap = 1; gap <= height - 2; gap++) {
                fillLimit(merged, padded);
                for (int y1 = 1; y1 + gap <= height - 1; y1++) {
                    if (balanced && 2 * y1 + gap > height) break;
                    minConvolve(ws->lower[y1], ws->upper[y1 + gap], merged, modulus);
                }
                fillLimit(result, padded);
                minConvolve(merged, rowOf(ws->pieceBox[x2 - x1][gap]), result, modulus);
                improve(best, bestChoice, result,
                        (Choice){KIND_PIN, (uint8_t)axisA, (uint8_t)axisB, (uint8_t)x1, (uint8_t)x2, (uint8_t)gap});
            }
        }
}

static int processBox(int64_t box, Workspace *ws) {
    int sides[MAX_DIM];
    loadSides(box, sides);
    int32_t best[MAX_PADDED];
    Choice bestChoice[MAX_PADDED];
    for (int r = 0; r < padded; r++) {
        best[r] = INF;
        bestChoice[r] = (Choice){KIND_NONE, 0, 0, 0, 0, 0};
    }
    if (isCube(sides) && sides[0] == 1) {
        best[1 % modulus] = 1;
        bestChoice[1 % modulus] = (Choice){KIND_UNIT, 0, 0, 0, 0, 0};
    }
    guillotineCuts(sides, best, bestChoice);
    if (pinSide > 0 && sides[dim - 1] <= pinSide)
        for (int axisA = 0; axisA < dim; axisA++) {
            if (sides[axisA] < 3 || (axisA > 0 && sides[axisA] == sides[axisA - 1])) continue;
            for (int axisB = axisA + 1; axisB < dim; axisB++) {
                if (axisB > axisA + 1 && sides[axisB] == sides[axisB - 1]) continue;
                pinwheelsForPair(sides, axisA, axisB, best, bestChoice, ws);
            }
        }
    int changed = 0;
    if (usesShape(box)) {
        int32_t *shapeRow = shapeRowOf(box);
        for (int r = 0; r < modulus; r++) {
            if (shapeRow[r] < best[r]) {
                best[r] = shapeRow[r];
                bestChoice[r] = (Choice){KIND_SCALE, 0, 0, 0, 0, 0};
            } else if (best[r] < shapeRow[r]) {
                shapeRow[r] = best[r];
                changed = 1;
            }
        }
    }
    doubleInto(best, rowOf(box));
    memcpy(choiceOf(box), bestChoice, sizeof(Choice) * modulus);
    return changed;
}

static int32_t *cubeShapeRow(void) { return shapeValues; }

static int worstClass(void) {
    const int32_t *row = cubeShapeRow();
    int worst = 0;
    for (int r = 1; r < modulus; r++)
        if (row[r] > row[worst]) worst = r;
    return worst;
}

static void saveState(const char *path, int pass) {
    char temporary[4300];
    snprintf(temporary, sizeof temporary, "%s.tmp", path);
    FILE *f = fopen(temporary, "wb");
    if (!f) fail("cannot write state");
    int header[6] = {dim, maxSide, pinSide, scaleAll, pass, (int)boxCount};
    fwrite(header, sizeof header, 1, f);
    fwrite(shapeValues, sizeof(int32_t), (size_t)boxCount * modulus, f);
    if (fclose(f) != 0) fail("cannot write state");
    if (rename(temporary, path) != 0) fail("cannot rename state");
}

static int loadState(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int header[6];
    if (fread(header, sizeof header, 1, f) != 1 || header[0] != dim || header[1] != maxSide || header[2] != pinSide ||
        header[3] != scaleAll || header[5] != (int)boxCount) {
        fclose(f);
        return 0;
    }
    if (fread(shapeValues, sizeof(int32_t), (size_t)boxCount * modulus, f) != (size_t)boxCount * modulus)
        fail("truncated state");
    fclose(f);
    return header[4];
}

static void loadSeed(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) fail("cannot read seed");
    int header[6];
    if (fread(header, sizeof header, 1, f) != 1) fail("truncated seed");
    if (header[0] != dim || header[1] > maxSide || header[2] > pinSide || header[3] != scaleAll ||
        (int64_t)header[5] != binomial[header[1] + dim - 1][dim])
        fail("seed comes from a search that is not contained in this one");
    if (fread(shapeValues, sizeof(int32_t), (size_t)header[5] * modulus, f) != (size_t)header[5] * modulus)
        fail("truncated seed");
    fclose(f);
    fprintf(stderr, "seeded from a search with max side %d and pinwheels up to side %d\n", header[1], header[2]);
}

static void runPasses(const char *statePath, const char *seedPath) {
    int64_t levelCount = (int64_t)dim * maxSide + 1;
    int64_t *levelStart = calloc(levelCount + 1, sizeof(int64_t));
    int64_t *ordered = malloc(sizeof(int64_t) * boxCount);
    for (int64_t box = 0; box < boxCount; box++) {
        int level = 0;
        for (int i = 0; i < dim; i++) level += boxSides[box * dim + i];
        levelStart[level + 1]++;
    }
    for (int64_t level = 0; level < levelCount; level++) levelStart[level + 1] += levelStart[level];
    int64_t *fill = malloc(sizeof(int64_t) * (levelCount + 1));
    memcpy(fill, levelStart, sizeof(int64_t) * (levelCount + 1));
    for (int64_t box = 0; box < boxCount; box++) {
        int level = 0;
        for (int i = 0; i < dim; i++) level += boxSides[box * dim + i];
        ordered[fill[level]++] = box;
    }
    free(fill);
    for (int64_t k = 0; k < boxCount * modulus; k++) shapeValues[k] = INF;
    int pass = loadState(statePath);
    if (pass == 0 && seedPath) loadSeed(seedPath);
    if (pass > 0) fprintf(stderr, "resuming after pass %d, worst %d\n", pass, cubeShapeRow()[worstClass()]);
    int threads = omp_get_max_threads();
    Workspace **spaces = malloc(sizeof(Workspace *) * threads);
    for (int t = 0; t < threads; t++) spaces[t] = malloc(sizeof(Workspace));
    for (;;) {
        pass++;
        double started = now();
        int changed = 0;
        for (int64_t level = dim; level < levelCount; level++) {
            int64_t from = levelStart[level], to = levelStart[level + 1];
#pragma omp parallel for schedule(dynamic, 1) reduction(| : changed)
            for (int64_t k = from; k < to; k++) changed |= processBox(ordered[k], spaces[omp_get_thread_num()]);
        }
        int worst = worstClass();
        fprintf(stderr, "pass %d: %.1f s, worst class %d with %d cubes, bound %d%s\n", pass, now() - started, worst,
                cubeShapeRow()[worst], cubeShapeRow()[worst] - modulus + 1, changed ? "" : ", stable");
        saveState(statePath, pass);
        if (!changed) break;
    }
    for (int t = 0; t < threads; t++) free(spaces[t]);
    free(spaces);
    free(levelStart);
    free(ordered);
}

static int64_t pieceBox(const int *sortedSides, int axisA, int lengthA, int axisB, int lengthB) {
    int pieceSides[MAX_DIM];
    memcpy(pieceSides, sortedSides, sizeof(int) * dim);
    pieceSides[axisA] = lengthA;
    if (axisB >= 0) pieceSides[axisB] = lengthB;
    return boxOf(pieceSides);
}

static int splitPair(const int32_t *left, const int32_t *right, int cls, int32_t target, int *leftClass,
                     int *rightClass) {
    for (int i = 0; i < modulus; i++) {
        int j = ((cls - i) % modulus + modulus) % modulus;
        if (left[i] < INF && right[j] < INF && left[i] + right[j] == target) {
            *leftClass = i;
            *rightClass = j;
            return 1;
        }
    }
    return 0;
}

static void plainProduct(const int32_t *a, const int32_t *b, int32_t *out) {
    for (int r = 0; r < modulus; r++) out[r] = LIMIT;
    for (int i = 0; i < modulus; i++)
        for (int j = 0; j < modulus; j++) {
            int64_t sum = (int64_t)a[i] + b[j];
            int r = (i + j) % modulus;
            if (sum < out[r]) out[r] = (int32_t)sum;
        }
}

static void resolveCut(const int *sorted, int cls, Choice choice, int32_t target, Resolution *res) {
    const int32_t *left = rowOf(pieceBox(sorted, choice.axisA, choice.first, -1, 0));
    const int32_t *right = rowOf(pieceBox(sorted, choice.axisA, sorted[choice.axisA] - choice.first, -1, 0));
    int a, b;
    if (!splitPair(left, right, cls, target, &a, &b)) fail("cut does not reproduce its value");
    res->parts[0] = (uint8_t)a;
    res->parts[1] = (uint8_t)b;
    res->done = 1;
}

static void resolvePin(const int *sorted, int cls, Choice choice, int32_t target, Resolution *res) {
    const int width = sorted[choice.axisA], height = sorted[choice.axisB];
    const int x1 = choice.first, x2 = choice.second;
    int32_t ad[MAX_PADDED], bc[MAX_PADDED], f[MAX_PADDED], g[MAX_PADDED];
    for (int y1 = 1; y1 + choice.third <= height - 1; y1++) {
        const int y2 = y1 + choice.third;
        const int dims[5][2] = {{x2, y1}, {width - x2, y2}, {width - x1, height - y2}, {x1, height - y1},
                                {x2 - x1, y2 - y1}};
        const int32_t *piece[5];
        for (int k = 0; k < 5; k++) piece[k] = rowOf(pieceBox(sorted, choice.axisA, dims[k][0], choice.axisB, dims[k][1]));
        plainProduct(piece[0], piece[3], ad);
        plainProduct(piece[1], piece[2], bc);
        plainProduct(ad, bc, f);
        plainProduct(f, piece[4], g);
        if (g[cls] != target) continue;
        int classF, classE, classAD, classBC, classA, classD, classB, classC;
        if (!splitPair(f, piece[4], cls, target, &classF, &classE)) fail("pinwheel stage E");
        if (!splitPair(ad, bc, classF, f[classF], &classAD, &classBC)) fail("pinwheel stage F");
        if (!splitPair(piece[0], piece[3], classAD, ad[classAD], &classA, &classD)) fail("pinwheel stage AD");
        if (!splitPair(piece[1], piece[2], classBC, bc[classBC], &classB, &classC)) fail("pinwheel stage BC");
        res->row = (uint8_t)y1;
        res->parts[0] = (uint8_t)classA;
        res->parts[1] = (uint8_t)classB;
        res->parts[2] = (uint8_t)classC;
        res->parts[3] = (uint8_t)classD;
        res->parts[4] = (uint8_t)classE;
        res->done = 1;
        return;
    }
    fail("pinwheel does not reproduce its value");
}

static int chooseMultiplier(const int *primitive, int cls, int32_t target, Ratio unit, int factor) {
    int largest = 0;
    for (int i = 0; i < dim; i++)
        if (primitive[i] > largest) largest = primitive[i];
    int chosen = 0;
    int64_t chosenDen = 0;
    for (int m = 1; m * largest <= maxSide; m++) {
        int sides[MAX_DIM];
        for (int i = 0; i < dim; i++) sides[i] = m * primitive[i];
        int64_t box = boxOf(sides);
        if (rowOf(box)[cls] != target || choiceOf(box)[cls].kind == KIND_SCALE) continue;
        int64_t den = reduced(unit.num * factor, unit.den * m).den;
        if (!chosen || den < chosenDen) {
            chosen = m;
            chosenDen = den;
        }
    }
    if (!chosen) fail("inconsistent table: a shape has no source box");
    return chosen;
}

static void emitCube(Emitter *em, const int64_t *origin, int64_t side) {
    if (em->cubeCount == em->cubeCapacity) {
        em->cubeCapacity = em->cubeCapacity ? 2 * em->cubeCapacity : 1024;
        em->cubes = realloc(em->cubes, sizeof(int64_t) * (dim + 1) * em->cubeCapacity);
        if (!em->cubes) fail("out of memory");
    }
    int64_t *slot = em->cubes + em->cubeCount * (dim + 1);
    for (int i = 0; i < dim; i++) slot[i] = origin[i];
    slot[dim] = side;
    em->cubeCount++;
}

static void expand(const int *sides, int cls, Ratio unit, const int64_t *origin, Emitter *em) {
    int sorted[MAX_DIM], order[MAX_DIM];
    sortWithOrder(sides, sorted, order);
    int64_t box = rankSorted(sorted);
    const int32_t target = rowOf(box)[cls];
    const Choice choice = choiceOf(box)[cls];
    const int64_t grid = em->collecting ? 0 : unit.num * (em->denominatorLcm / unit.den);
    if (target >= INF) fail("expanding an unreachable class");
    if (em->collecting) em->denominatorLcm = em->denominatorLcm / gcd64(em->denominatorLcm, unit.den) * unit.den;
    switch (choice.kind) {
    case KIND_UNIT:
        if (em->collecting)
            em->cubeCount++;
        else
            emitCube(em, origin, grid);
        return;
    case KIND_SCALE: {
        int factor = sidesGcd(sides), primitive[MAX_DIM], sourceSides[MAX_DIM];
        for (int i = 0; i < dim; i++) primitive[i] = sides[i] / factor;
        int m = chooseMultiplier(primitive, cls, target, unit, factor);
        for (int i = 0; i < dim; i++) sourceSides[i] = m * primitive[i];
        expand(sourceSides, cls, reduced(unit.num * factor, unit.den * m), origin, em);
        return;
    }
    case KIND_CUT: {
        Resolution *res = resolutions + box * modulus + cls;
        if (!res->done) resolveCut(sorted, cls, choice, target, res);
        int axis = order[choice.axisA];
        int pieceSides[MAX_DIM];
        int64_t pieceOrigin[MAX_DIM];
        memcpy(pieceSides, sides, sizeof(int) * dim);
        memcpy(pieceOrigin, origin, sizeof(int64_t) * dim);
        pieceSides[axis] = choice.first;
        expand(pieceSides, res->parts[0], unit, pieceOrigin, em);
        pieceSides[axis] = sides[axis] - choice.first;
        pieceOrigin[axis] = origin[axis] + (int64_t)choice.first * grid;
        expand(pieceSides, res->parts[1], unit, pieceOrigin, em);
        return;
    }
    case KIND_PIN: {
        Resolution *res = resolutions + box * modulus + cls;
        if (!res->done) resolvePin(sorted, cls, choice, target, res);
        int axisX = order[choice.axisA], axisY = order[choice.axisB];
        int width = sides[axisX], height = sides[axisY];
        int x1 = choice.first, x2 = choice.second, y1 = res->row, y2 = res->row + choice.third;
        const int rects[5][4] = {{0, x2, 0, y1}, {x2, width, 0, y2}, {x1, width, y2, height}, {0, x1, y1, height},
                                 {x1, x2, y1, y2}};
        for (int k = 0; k < 5; k++) {
            int pieceSides[MAX_DIM];
            int64_t pieceOrigin[MAX_DIM];
            memcpy(pieceSides, sides, sizeof(int) * dim);
            memcpy(pieceOrigin, origin, sizeof(int64_t) * dim);
            pieceSides[axisX] = rects[k][1] - rects[k][0];
            pieceSides[axisY] = rects[k][3] - rects[k][2];
            pieceOrigin[axisX] = origin[axisX] + (int64_t)rects[k][0] * grid;
            pieceOrigin[axisY] = origin[axisY] + (int64_t)rects[k][2] * grid;
            expand(pieceSides, res->parts[k], unit, pieceOrigin, em);
        }
        return;
    }
    default:
        fail("expanding an entry without a construction");
    }
}

static int rootSide(int cls) {
    for (int side = 1; side <= maxSide; side++) {
        int sides[MAX_DIM];
        for (int i = 0; i < dim; i++) sides[i] = side;
        int64_t box = boxOf(sides);
        if (rowOf(box)[cls] == cubeShapeRow()[cls] && choiceOf(box)[cls].kind != KIND_SCALE) return side;
    }
    fail("inconsistent table: a class has no source cube");
    return 0;
}

static void writeDissection(const char *directory, int cls, int64_t *gridSide, int64_t *size) {
    if (cubeShapeRow()[cls] >= INF) fail("a class has no dissection; increase the maximum side");
    int root = rootSide(cls);
    int rootSides[MAX_DIM];
    int64_t origin[MAX_DIM] = {0};
    for (int i = 0; i < dim; i++) rootSides[i] = root;
    Emitter em = {1, 1, NULL, 0, 0};
    expand(rootSides, cls, (Ratio){1, 1}, origin, &em);
    int64_t expected = em.cubeCount;
    em.collecting = 0;
    em.cubeCount = 0;
    expand(rootSides, cls, (Ratio){1, 1}, origin, &em);
    if (em.cubeCount != expected || em.cubeCount != cubeShapeRow()[cls]) fail("cube count mismatch");
    int64_t side = (int64_t)root * em.denominatorLcm;
    char path[4200];
    snprintf(path, sizeof path, "%s/r%d.txt", directory, cls);
    FILE *f = fopen(path, "w");
    if (!f) fail("cannot write dissection");
    static char buffer[1 << 20];
    setvbuf(f, buffer, _IOFBF, sizeof buffer);
    fprintf(f, "%d %lld %lld\n", dim, (long long)side, (long long)em.cubeCount);
    for (int64_t c = 0; c < em.cubeCount; c++) {
        const int64_t *cube = em.cubes + c * (dim + 1);
        for (int i = 0; i <= dim; i++) fprintf(f, i ? " %lld" : "%lld", (long long)cube[i]);
        fputc('\n', f);
    }
    if (fclose(f) != 0) fail("error writing dissection");
    free(em.cubes);
    *gridSide = side;
    *size = expected;
}

int main(int argc, char **argv) {
    if (argc != 6 && argc != 7) {
        fprintf(stderr, "usage: dissect DIMENSION MAX_SIDE PINWHEEL_SIDE SCALE_ALL OUTPUT_DIRECTORY [SEED_STATE]\n");
        return 2;
    }
    dim = atoi(argv[1]);
    maxSide = atoi(argv[2]);
    pinSide = atoi(argv[3]);
    scaleAll = atoi(argv[4]);
    const char *directory = argv[5];
    if (dim < 2 || dim > MAX_DIM || maxSide < 2 || maxSide > MAX_SIDE || pinSide < 0 || scaleAll < 0 || scaleAll > 1)
        fail("bad arguments");
    if (pinSide > maxSide) pinSide = maxSide;
    modulus = (1 << dim) - 1;
    padded = 8;
    while (padded < modulus) padded *= 2;
    stride = 2 * padded;
    minConvolve = padded == 8 ? minConvolve8
                : padded == 16 ? minConvolve16
                : padded == 32 ? minConvolve32
                : padded == 64 ? minConvolve64
                               : minConvolve128;
    for (int x = 0; x < BINOMIAL_ROWS; x++) {
        binomial[x][0] = 1;
        for (int k = 1; k <= MAX_DIM + 1; k++)
            binomial[x][k] = x == 0 ? 0 : binomial[x - 1][k - 1] + binomial[x - 1][k];
    }
    boxCount = binomial[maxSide + dim - 1][dim];
    if (mkdir(directory, 0755) != 0 && errno != EEXIST) fail("cannot create output directory");
    boxSides = malloc((size_t)boxCount * dim);
    shapeBox = malloc(sizeof(int64_t) * (size_t)boxCount);
    values = malloc(sizeof(int32_t) * (size_t)boxCount * stride);
    shapeValues = malloc(sizeof(int32_t) * (size_t)boxCount * modulus);
    choices = malloc(sizeof(Choice) * (size_t)boxCount * modulus);
    if (!boxSides || !shapeBox || !values || !shapeValues || !choices) fail("out of memory");
    int scratch[MAX_DIM];
    enumerateBoxes(0, 1, scratch);
    fprintf(stderr,
            "dimension %d, modulus %d, max side %d, pinwheels up to side %d, %s, %lld boxes, %d threads\n", dim,
            modulus, maxSide, pinSide, scaleAll ? "proportional boxes share dissections" : "cubes share dissections",
            (long long)boxCount, omp_get_max_threads());
    char statePath[4200];
    snprintf(statePath, sizeof statePath, "%s/state.bin", directory);
    double started = now();
    runPasses(statePath, argc == 7 ? argv[6] : NULL);
    fprintf(stderr, "table done in %.1f s\n", now() - started);
    resolutions = calloc((size_t)boxCount * modulus, sizeof(Resolution));
    if (!resolutions) fail("out of memory");
    started = now();
    char summaryPath[4200], finalSummaryPath[4200];
    snprintf(summaryPath, sizeof summaryPath, "%s/summary.tmp", directory);
    snprintf(finalSummaryPath, sizeof finalSummaryPath, "%s/summary.txt", directory);
    FILE *summary = fopen(summaryPath, "w");
    if (!summary) fail("cannot write summary");
    int64_t worst = 0;
    for (int r = 0; r < modulus; r++) {
        int64_t side, size;
        writeDissection(directory, r, &side, &size);
        fprintf(summary, "%d %lld %lld\n", r, (long long)size, (long long)side);
        if (size > worst) worst = size;
    }
    if (fclose(summary) != 0 || rename(summaryPath, finalSummaryPath) != 0) fail("cannot write summary");
    fprintf(stderr, "dissections written in %.1f s; worst size %lld, bound c(%d) <= %lld\n", now() - started,
            (long long)worst, dim, (long long)(worst - modulus + 1));
    return 0;
}
