#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXT = 127, MAXP = 40, MAXPAT = 8192 };

typedef struct {
  int count;
  uint8_t pos[MAXT + 1];
  uint16_t mult[MAXT + 1];
  long residue;
} Pattern;

typedef struct {
  uint8_t pos;
  uint8_t old;
} Change;

static int t, ub, nprimes, use_reflection = 1, use_pure = 1, use_lookahead = 1, stop_at_first = 1;
static int prime[MAXP], cap[MAXP];
static long modulus[MAXP];
static Pattern *patterns[MAXP];
static int npatterns[MAXP];

static uint8_t value[MAXT + 2];
static int multiplicity[MAXT + 1];
static int distinct, unique_count;
static Change changes[(MAXP + 2) * (MAXT + 1)];
static int nchanges;
static long long nodes, leaves;
static int chosen[MAXP];
static int found;

static int classes(void) { return distinct + unique_count; }

static void set_value(int pos, int nv) {
  int ov = value[pos];
  changes[nchanges++] = (Change){(uint8_t)pos, (uint8_t)ov};
  if (--multiplicity[ov] == 0) distinct--;
  value[pos] = (uint8_t)nv;
  if (nv == 0)
    unique_count++;
  else if (multiplicity[nv]++ == 0)
    distinct++;
}

static void undo_to(int mark) {
  while (nchanges > mark) {
    Change c = changes[--nchanges];
    int nv = value[c.pos];
    if (nv == 0)
      unique_count--;
    else if (--multiplicity[nv] == 0)
      distinct--;
    value[c.pos] = c.old;
    if (multiplicity[c.old]++ == 0) distinct++;
  }
}

static void apply(const Pattern *pt) {
  for (int k = 0; k < pt->count; k++) {
    int pos = pt->pos[k];
    int ov = value[pos];
    if (ov == 0) continue;
    long nv = pt->mult[k] ? (long)ov * pt->mult[k] : t;
    set_value(pos, nv >= t ? 0 : (int)nv);
  }
}

static int is_prime(int x) {
  if (x < 2) return 0;
  for (int d = 2; d * d <= x; d++)
    if (x % d == 0) return 0;
  return 1;
}

static int same_pattern(const Pattern *a, const Pattern *b) {
  if (a->count != b->count) return 0;
  return memcmp(a->pos, b->pos, (size_t)a->count) == 0 &&
         memcmp(a->mult, b->mult, sizeof(uint16_t) * (size_t)a->count) == 0;
}

static long reflect_residue(long r, long m) { return (((-r - t - 1) % m) + m) % m; }

static void build_patterns(int d) {
  int p = prime[d], a = cap[d];
  long m = modulus[d];
  int pure_only = use_pure && a == 2 && (t + p - 1) / p < p;
  Pattern *list = malloc(sizeof(Pattern) * MAXPAT);
  int n = 0;
  for (long r = 0; r < m; r++) {
    if (d == 0 && use_reflection && reflect_residue(r, m) < r) continue;
    Pattern pt;
    pt.count = 0;
    pt.residue = r;
    int too_high = 0;
    for (int i = 1; i <= t; i++) {
      long x = r + i;
      int v = 0;
      while (v < a && x % p == 0) {
        x /= p;
        v++;
      }
      if (v == 0) continue;
      if (v >= 2) too_high = 1;
      long mult = 1;
      for (int e = 0; e < v; e++) mult *= p;
      pt.pos[pt.count] = (uint8_t)i;
      pt.mult[pt.count] = v == a ? 0 : (uint16_t)mult;
      pt.count++;
    }
    if (pure_only && too_high) continue;
    int duplicate = 0;
    for (int k = 0; k < n && !duplicate; k++) duplicate = same_pattern(&list[k], &pt);
    if (duplicate) continue;
    if (n >= MAXPAT) {
      fprintf(stderr, "too many patterns for p=%d\n", p);
      exit(2);
    }
    list[n++] = pt;
  }
  if (pure_only && n != p) {
    fprintf(stderr, "pure offsets for p=%d: %d, expected %d\n", p, n, p);
    exit(2);
  }
  patterns[d] = list;
  npatterns[d] = n;
}

static int lookahead_ok(int from) {
  if (!use_lookahead) return 1;
  for (int q = from; q < nprimes; q++) {
    int can_fit = 0;
    for (int j = 0; j < npatterns[q] && !can_fit; j++) {
      int mark = nchanges;
      apply(&patterns[q][j]);
      can_fit = classes() <= ub;
      undo_to(mark);
    }
    if (!can_fit) return 0;
  }
  return 1;
}

static void report(void) {
  printf("FOUND t=%d ub=%d classes=%d residues=[", t, ub, classes());
  for (int d = 0; d < nprimes; d++) printf("%s%ld", d ? ", " : "", patterns[d][chosen[d]].residue);
  printf("] moduli=[");
  for (int d = 0; d < nprimes; d++) printf("%s%ld", d ? ", " : "", modulus[d]);
  printf("]\n");
  fflush(stdout);
}

static void dfs(int d) {
  nodes++;
  if (d == nprimes) {
    leaves++;
    if (leaves == 1) report();
    if (stop_at_first) found = 1;
    return;
  }
  for (int j = 0; j < npatterns[d] && !found; j++) {
    int mark = nchanges;
    apply(&patterns[d][j]);
    if (classes() <= ub && lookahead_ok(d + 1)) {
      chosen[d] = j;
      dfs(d + 1);
    }
    undo_to(mark);
  }
}

static void reset_state(void) {
  for (int i = 1; i <= t; i++) value[i] = 1;
  memset(multiplicity, 0, sizeof multiplicity);
  multiplicity[1] = t;
  distinct = 1;
  unique_count = 0;
  nchanges = 0;
}

int main(int argc, char **argv) {
  if (argc < 5) {
    fprintf(stderr, "usage: %s t ub lo hi [reflection pure lookahead stop_at_first]\n", argv[0]);
    return 1;
  }
  t = atoi(argv[1]);
  ub = atoi(argv[2]);
  long lo = atol(argv[3]), hi = atol(argv[4]);
  if (argc > 5) use_reflection = atoi(argv[5]);
  if (argc > 6) use_pure = atoi(argv[6]);
  if (argc > 7) use_lookahead = atoi(argv[7]);
  if (argc > 8) stop_at_first = atoi(argv[8]);
  if (t < 4 || t > MAXT) return 1;
  nprimes = 0;
  for (int p = 2; p < t; p++) {
    if (!is_prime(p)) continue;
    int a = 1;
    long pw = p;
    while (pw < t) {
      pw *= p;
      a++;
    }
    prime[nprimes] = p;
    cap[nprimes] = a;
    modulus[nprimes] = pw;
    nprimes++;
  }
  for (int d = 0; d < nprimes; d++) build_patterns(d);
  long npairs = (long)npatterns[0] * npatterns[1];
  if (hi > npairs) hi = npairs;
  printf("t=%d ub=%d primes=%d patterns2=%d patterns3=%d pairs=%ld range=[%ld,%ld) reflection=%d pure=%d lookahead=%d\n",
         t, ub, nprimes, npatterns[0], npatterns[1], npairs, lo, hi, use_reflection, use_pure, use_lookahead);
  long long total_nodes = 0, total_leaves = 0;
  int any_found = 0;
  for (long k = lo; k < hi; k++) {
    int j2 = (int)(k / npatterns[1]), j3 = (int)(k % npatterns[1]);
    reset_state();
    nodes = 0;
    leaves = 0;
    found = 0;
    apply(&patterns[0][j2]);
    apply(&patterns[1][j3]);
    chosen[0] = j2;
    chosen[1] = j3;
    if (classes() <= ub && lookahead_ok(2)) dfs(2);
    printf("PAIR %ld nodes %lld leaves %lld\n", k, nodes, leaves);
    total_nodes += nodes;
    total_leaves += leaves;
    if (leaves) any_found = 1;
    if (any_found && stop_at_first) break;
  }
  printf("DONE t=%d ub=%d range=[%ld,%ld) nodes %lld leaves %lld verdict %s\n", t, ub, lo, hi, total_nodes,
         total_leaves, any_found ? "FOUND" : "NONE");
  return 0;
}
