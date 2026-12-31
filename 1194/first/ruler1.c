#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXN = 200, MAXL = 8192, MAXM = 160 };

static int N, strict_bound, candidates = 3, stop_at_first = 1;
static long P, Q;
static int T[MAXN + 1];
static int Lmax;
static unsigned char in_set[MAXL + 1], used[MAXL + 1];
static int marks[MAXM], nmarks;
static int uncovered;
static long long nodes, solutions;
static int found;
static int split_depth = -1, piece, pieces = 1;
static int split_path[64];
static long best_num, best_den;
static int best_marks[MAXM], best_nmarks;

static int set_bounds(void) {
  Lmax = 0;
  for (int d = 1; d <= N; d++) {
    long v = strict_bound ? (P * d - 1) / Q - 1 : (P * d) / Q - 1;
    if (v < d) return 0;
    if (v > MAXL) {
      fprintf(stderr, "bound too large\n");
      exit(2);
    }
    T[d] = (int)v;
    if (v > Lmax) Lmax = (int)v;
  }
  return 1;
}

static int try_add(int x) {
  if (x < 0 || x > Lmax || in_set[x] || nmarks >= MAXM) return 0;
  for (int i = 0; i < nmarks; i++) {
    int m = marks[i];
    int diff = x > m ? x - m : m - x;
    int top = x > m ? x : m;
    if (used[diff]) return 0;
    if (diff <= N && top > T[diff]) return 0;
  }
  int set_count = 0;
  for (; set_count < nmarks; set_count++) {
    int m = marks[set_count];
    int diff = x > m ? x - m : m - x;
    if (used[diff]) break;
    used[diff] = 1;
  }
  if (set_count < nmarks) {
    while (set_count-- > 0) {
      int m = marks[set_count];
      used[x > m ? x - m : m - x] = 0;
    }
    return 0;
  }
  for (int i = 0; i < nmarks; i++) {
    int m = marks[i];
    if ((x > m ? x - m : m - x) <= N) uncovered--;
  }
  marks[nmarks++] = x;
  in_set[x] = 1;
  return 1;
}

static void remove_last(void) {
  int x = marks[--nmarks];
  in_set[x] = 0;
  for (int i = 0; i < nmarks; i++) {
    int m = marks[i];
    int diff = x > m ? x - m : m - x;
    used[diff] = 0;
    if (diff <= N) uncovered++;
  }
}

static int place(int a, int b) {
  int added = 0;
  if (!in_set[a]) {
    if (!try_add(a)) return -1;
    added++;
  }
  if (!in_set[b]) {
    if (!try_add(b)) {
      while (added--) remove_last();
      return -1;
    }
    added++;
  }
  return added;
}

static void unplace(int added) {
  while (added-- > 0) remove_last();
}

static int count_placements(int d, int limit) {
  int count = 0;
  for (int y = d; y <= T[d] && count < limit; y++) {
    int added = place(y - d, y);
    if (added < 0) continue;
    unplace(added);
    count++;
  }
  return count;
}

static void ruler_score(const int *m, int k, long *num, long *den) {
  *num = 0;
  *den = 1;
  for (int i = 0; i < k; i++)
    for (int j = 0; j < k; j++) {
      int diff = m[j] - m[i];
      if (diff <= 0 || diff > N) continue;
      long a = m[j] + 1, b = diff;
      if (a * *den > *num * b) {
        *num = a;
        *den = b;
      }
    }
}

static int compare_int(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static void record_solution(void) {
  int sorted[MAXM];
  memcpy(sorted, marks, sizeof(int) * (size_t)nmarks);
  qsort(sorted, (size_t)nmarks, sizeof(int), compare_int);
  long num, den;
  ruler_score(sorted, nmarks, &num, &den);
  solutions++;
  if (best_nmarks == 0 || num * best_den < best_num * den) {
    best_num = num;
    best_den = den;
    best_nmarks = nmarks;
    memcpy(best_marks, sorted, sizeof(int) * (size_t)nmarks);
  }
}

static int piece_of_path(void) {
  unsigned long long key = 0;
  for (int i = 0; i < split_depth; i++) key = key * 1000003ULL + (unsigned long long)split_path[i];
  return (int)(key % (unsigned long long)pieces);
}

static int smallest_uncovered(void) {
  for (int d = 1; d <= N; d++)
    if (!used[d]) return d;
  return 0;
}

static void dfs(int depth) {
  nodes++;
  if (uncovered == 0) {
    record_solution();
    if (stop_at_first) found = 1;
    return;
  }
  int splitting = pieces > 1 && depth < split_depth;
  if (pieces > 1 && depth == split_depth && piece_of_path() != piece) return;
  int best_d = -1;
  if (splitting) {
    best_d = smallest_uncovered();
  } else {
    int best_count = INT_MAX, seen = 0;
    for (int d = 1; d <= N && seen < candidates; d++) {
      if (used[d]) continue;
      seen++;
      int c = count_placements(d, best_count);
      if (c == 0) return;
      if (c < best_count) {
        best_count = c;
        best_d = d;
      }
    }
  }
  for (int y = best_d; y <= T[best_d] && !found; y++) {
    int added = place(y - best_d, y);
    if (added < 0) continue;
    if (splitting) split_path[depth] = y;
    dfs(depth + 1);
    unplace(added);
  }
}

static int run_decision(void) {
  memset(in_set, 0, sizeof in_set);
  memset(used, 0, sizeof used);
  nmarks = 0;
  uncovered = N;
  found = 0;
  if (!set_bounds()) return 0;
  try_add(0);
  dfs(0);
  return found || solutions > 0;
}

static void print_best(const char *tag) {
  printf("%s N=%d score=%ld/%ld marks=[", tag, N, best_num, best_den);
  for (int i = 0; i < best_nmarks; i++) printf("%s%d", i ? ", " : "", best_marks[i]);
  printf("]\n");
  fflush(stdout);
}

int main(int argc, char **argv) {
  if (argc < 6) {
    fprintf(stderr, "usage: %s decide|optimize N p q strict [candidates split_depth piece pieces]\n", argv[0]);
    return 1;
  }
  int optimize = strcmp(argv[1], "optimize") == 0;
  N = atoi(argv[2]);
  P = atol(argv[3]);
  Q = atol(argv[4]);
  strict_bound = atoi(argv[5]);
  if (argc > 6) candidates = atoi(argv[6]);
  if (argc > 9) {
    split_depth = atoi(argv[7]);
    piece = atoi(argv[8]);
    pieces = atoi(argv[9]);
  }
  if (N < 1 || N > MAXN || P <= 0 || Q <= 0 || candidates < 1 || pieces < 1 || split_depth > 63) return 1;
  if (!optimize) {
    run_decision();
    if (solutions) print_best("FOUND");
    printf("DONE decide N=%d bound=%ld/%ld strict=%d piece=%d/%d nodes %lld verdict %s\n", N, P, Q, strict_bound, piece,
           pieces, nodes, solutions ? "FOUND" : "NONE");
    return 0;
  }
  long long total_nodes = 0;
  int rounds = 0;
  for (;;) {
    nodes = 0;
    solutions = 0;
    best_nmarks = 0;
    run_decision();
    total_nodes += nodes;
    rounds++;
    if (!solutions) {
      printf("ROUND %d bound=%ld/%ld strict=%d nodes %lld verdict NONE\n", rounds, P, Q, strict_bound, nodes);
      break;
    }
    print_best("IMPROVED");
    printf("ROUND %d bound=%ld/%ld strict=%d nodes %lld verdict FOUND\n", rounds, P, Q, strict_bound, nodes);
    P = best_num;
    Q = best_den;
    strict_bound = 1;
  }
  printf("DONE optimize N=%d optimum_below_or_at=%ld/%ld rounds %d nodes %lld\n", N, P, Q, rounds, total_nodes);
  return 0;
}
