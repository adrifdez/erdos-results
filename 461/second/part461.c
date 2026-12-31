#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define T_MAX 120
#define PRIMES_MAX 32
#define VECTORS_MAX 8192

typedef struct {
  long residue;
  uint8_t val[T_MAX];
} Vector;

static int t, bound, nprime, lookahead_enabled = 1, dedupe_enabled = 1, coarsest_enabled = 1;
static int pr[PRIMES_MAX], ex[PRIMES_MAX];
static long md[PRIMES_MAX];
static Vector *vecs[PRIMES_MAX];
static int nvec[PRIMES_MAX];
static int path[PRIMES_MAX];
static long long visited;
static int witness_found;

static uint8_t child_cls[PRIMES_MAX][VECTORS_MAX][T_MAX];
static int child_count[PRIMES_MAX][VECTORS_MAX];
static int child_vector[PRIMES_MAX][VECTORS_MAX];
static int child_order[PRIMES_MAX][VECTORS_MAX];

static unsigned stamp_gen;
static unsigned stamp[T_MAX * 8];
static int label[T_MAX * 8];

static int refine(const uint8_t *cls, const uint8_t *val, uint8_t *out) {
  stamp_gen++;
  int n = 0;
  for (int i = 0; i < t; i++) {
    int key = cls[i] * 8 + val[i];
    if (stamp[key] != stamp_gen) {
      stamp[key] = stamp_gen;
      label[key] = n++;
    }
    if (out) out[i] = (uint8_t)label[key];
  }
  return n;
}

static int prime_test(int x) {
  for (int d = 2; d * d <= x; d++)
    if (x % d == 0) return 0;
  return x >= 2;
}

static void make_vectors(int k) {
  int p = pr[k], a = ex[k];
  long m = md[k];
  Vector *list = malloc(sizeof(Vector) * (size_t)(m < VECTORS_MAX ? m : VECTORS_MAX));
  int n = 0;
  for (long r = 0; r < m; r++) {
    Vector v;
    memset(&v, 0, sizeof v);
    v.residue = r;
    for (int i = 0; i < t; i++) {
      long x = r + i + 1;
      int e = 0;
      while (e < a && x % p == 0) {
        x /= p;
        e++;
      }
      v.val[i] = (uint8_t)e;
    }
    int seen = 0;
    for (int j = 0; j < n && !seen; j++) seen = memcmp(list[j].val, v.val, (size_t)t) == 0;
    if (seen) continue;
    if (n >= VECTORS_MAX) {
      fprintf(stderr, "vector overflow at p=%d\n", p);
      exit(3);
    }
    list[n++] = v;
  }
  vecs[k] = list;
  nvec[k] = n;
}

static int future_feasible(int from, const uint8_t *cls) {
  if (!lookahead_enabled) return 1;
  for (int q = from; q < nprime; q++) {
    int ok = 0;
    for (int j = 0; j < nvec[q] && !ok; j++) ok = refine(cls, vecs[q][j].val, NULL) <= bound;
    if (!ok) return 0;
  }
  return 1;
}

static int sort_depth;

static int compare_children(const void *pa, const void *pb) {
  int a = *(const int *)pa, b = *(const int *)pb;
  int ca = child_count[sort_depth][a], cb = child_count[sort_depth][b];
  if (ca != cb) return ca < cb ? -1 : 1;
  int c = memcmp(child_cls[sort_depth][a], child_cls[sort_depth][b], (size_t)t);
  if (c) return c;
  return a < b ? -1 : (a > b);
}

static void print_witness(void) {
  printf("FOUND t=%d ub=%d residues=[", t, bound);
  for (int k = 0; k < nprime; k++) printf("%s%ld", k ? ", " : "", vecs[k][path[k]].residue);
  printf("] moduli=[");
  for (int k = 0; k < nprime; k++) printf("%s%ld", k ? ", " : "", md[k]);
  printf("]\n");
  fflush(stdout);
}

static void search(int depth, const uint8_t *cls, int ncls) {
  visited++;
  if (depth == nprime) {
    print_witness();
    witness_found = 1;
    return;
  }
  int m = 0, unchanged = -1;
  for (int j = 0; j < nvec[depth]; j++) {
    int c = refine(cls, vecs[depth][j].val, child_cls[depth][m]);
    if (c > bound) continue;
    if (coarsest_enabled && c == ncls) {
      unchanged = j;
      break;
    }
    child_count[depth][m] = c;
    child_vector[depth][m] = j;
    m++;
  }
  if (unchanged >= 0) {
    path[depth] = unchanged;
    if (future_feasible(depth + 1, cls)) search(depth + 1, cls, ncls);
    return;
  }
  for (int i = 0; i < m; i++) child_order[depth][i] = i;
  if (dedupe_enabled) {
    sort_depth = depth;
    qsort(child_order[depth], (size_t)m, sizeof(int), compare_children);
  }
  for (int i = 0; i < m && !witness_found; i++) {
    int s = child_order[depth][i];
    if (dedupe_enabled && i > 0) {
      int prev = child_order[depth][i - 1];
      if (child_count[depth][prev] == child_count[depth][s] &&
          memcmp(child_cls[depth][prev], child_cls[depth][s], (size_t)t) == 0)
        continue;
    }
    path[depth] = child_vector[depth][s];
    if (future_feasible(depth + 1, child_cls[depth][s])) search(depth + 1, child_cls[depth][s], child_count[depth][s]);
  }
}

int main(int argc, char **argv) {
  if (argc < 5) {
    fprintf(stderr, "usage: %s t bound lo hi [lookahead dedupe coarsest]\n", argv[0]);
    return 1;
  }
  t = atoi(argv[1]);
  bound = atoi(argv[2]);
  long lo = atol(argv[3]), hi = atol(argv[4]);
  if (argc > 5) lookahead_enabled = atoi(argv[5]);
  if (argc > 6) dedupe_enabled = atoi(argv[6]);
  if (argc > 7) coarsest_enabled = atoi(argv[7]);
  if (t < 4 || t > T_MAX) return 1;
  for (int p = 2; p < t; p++) {
    if (!prime_test(p)) continue;
    long q = 1;
    int a = 0;
    while (q < t) {
      q *= p;
      a++;
    }
    if (a > 7) return 1;
    pr[nprime] = p;
    ex[nprime] = a;
    md[nprime] = q;
    nprime++;
  }
  for (int k = 0; k < nprime; k++) make_vectors(k);
  long pairs = (long)nvec[0] * nvec[1];
  if (hi > pairs) hi = pairs;
  printf("t=%d bound=%d primes=%d vectors2=%d vectors3=%d pairs=%ld range=[%ld,%ld) lookahead=%d dedupe=%d coarsest=%d\n", t,
         bound, nprime, nvec[0], nvec[1], pairs, lo, hi, lookahead_enabled, dedupe_enabled, coarsest_enabled);
  uint8_t start[T_MAX], after2[T_MAX], after3[T_MAX];
  memset(start, 0, sizeof start);
  long long total = 0;
  for (long k = lo; k < hi && !witness_found; k++) {
    int j2 = (int)(k / nvec[1]), j3 = (int)(k % nvec[1]);
    visited = 0;
    refine(start, vecs[0][j2].val, after2);
    int c = refine(after2, vecs[1][j3].val, after3);
    path[0] = j2;
    path[1] = j3;
    if (c <= bound && future_feasible(2, after3)) search(2, after3, c);
    printf("PAIR %ld nodes %lld\n", k, visited);
    total += visited;
  }
  printf("DONE t=%d bound=%d range=[%ld,%ld) nodes %lld verdict %s\n", t, bound, lo, hi, total,
         witness_found ? "FOUND" : "NONE");
  return 0;
}
