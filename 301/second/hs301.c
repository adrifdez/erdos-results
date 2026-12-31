#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXN = 340, WORDS = 6, MAX_DEPTH = 400 };

typedef struct {
  uint64_t w[WORDS];
} Bits;

static int n, budget;
static Bits *sets;
static int set_count;
static long long nodes;
static long long node_limit;
static int picked[MAX_DEPTH];
static int *open_lists[MAX_DEPTH + 1];
static int success_depth;

static int bit_test(const Bits *b, int x) { return (int)((b->w[x >> 6] >> (x & 63)) & 1); }
static void bit_set(Bits *b, int x) { b->w[x >> 6] |= 1ULL << (x & 63); }

static int allowed_count(const Bits *s, const Bits *banned) {
  int c = 0;
  for (int i = 0; i < WORDS; i++) c += __builtin_popcountll(s->w[i] & ~banned->w[i]);
  return c;
}

static int disjoint_after_ban(const Bits *s, const Bits *banned, const Bits *used) {
  for (int i = 0; i < WORDS; i++)
    if (s->w[i] & ~banned->w[i] & used->w[i]) return 0;
  return 1;
}

static void absorb(Bits *used, const Bits *s, const Bits *banned) {
  for (int i = 0; i < WORDS; i++) used->w[i] |= s->w[i] & ~banned->w[i];
}

static int packing_bound(const int *open, int open_count, const Bits *banned, int limit) {
  Bits used;
  memset(&used, 0, sizeof used);
  int count = 0;
  for (int k = 0; k < open_count && count <= limit; k++) {
    const Bits *s = &sets[open[k]];
    if (disjoint_after_ban(s, banned, &used)) {
      absorb(&used, s, banned);
      count++;
    }
  }
  return count;
}

static int search(int depth, int open_count, Bits banned) {
  nodes++;
  if (node_limit && nodes > node_limit) return -1;
  int *open = open_lists[depth];
  if (open_count == 0) {
    success_depth = depth;
    return 1;
  }
  if (depth == budget) return 0;
  int best = -1, best_size = 1 << 30;
  for (int k = 0; k < open_count; k++) {
    int size = allowed_count(&sets[open[k]], &banned);
    if (size == 0) return 0;
    if (size < best_size) {
      best_size = size;
      best = open[k];
    }
  }
  if (packing_bound(open, open_count, &banned, budget - depth) > budget - depth) return 0;
  Bits branch_banned = banned;
  for (int x = 1; x <= n; x++) {
    if (!bit_test(&sets[best], x) || bit_test(&banned, x)) continue;
    int *next = open_lists[depth + 1];
    int next_count = 0;
    for (int k = 0; k < open_count; k++)
      if (!bit_test(&sets[open[k]], x)) next[next_count++] = open[k];
    picked[depth] = x;
    int result = search(depth + 1, next_count, branch_banned);
    if (result != 0) return result;
    bit_set(&branch_banned, x);
  }
  return 0;
}

static int compare_size(const void *x, const void *y) {
  const Bits *a = &sets[*(const int *)x], *b = &sets[*(const int *)y];
  Bits none;
  memset(&none, 0, sizeof none);
  int sa = allowed_count(a, &none), sb = allowed_count(b, &none);
  return (sa > sb) - (sa < sb);
}

int main(int argc, char **argv) {
  if (argc < 4) {
    fprintf(stderr, "usage: %s N budget pool [node_limit]\n", argv[0]);
    return 1;
  }
  n = atoi(argv[1]);
  budget = atoi(argv[2]);
  node_limit = argc > 4 ? atoll(argv[4]) : 0;
  if (n < 1 || n > MAXN || budget < 0 || budget >= MAX_DEPTH) return 1;
  FILE *in = fopen(argv[3], "r");
  if (!in) return 2;
  int capacity = 1024;
  sets = malloc((size_t)capacity * sizeof(Bits));
  static char line[1 << 16];
  while (fgets(line, sizeof line, in)) {
    Bits s;
    memset(&s, 0, sizeof s);
    char *p = line, *end;
    int count = 0;
    for (;;) {
      long x = strtol(p, &end, 10);
      if (end == p) break;
      p = end;
      if (x < 1 || x > n) {
        fprintf(stderr, "element %ld outside 1..%d\n", x, n);
        return 2;
      }
      bit_set(&s, (int)x);
      count++;
    }
    if (!count) continue;
    if (set_count == capacity) {
      capacity *= 2;
      sets = realloc(sets, (size_t)capacity * sizeof(Bits));
    }
    sets[set_count++] = s;
  }
  fclose(in);
  for (int d = 0; d <= MAX_DEPTH; d++) open_lists[d] = malloc((size_t)(set_count + 1) * sizeof(int));
  for (int k = 0; k < set_count; k++) open_lists[0][k] = k;
  qsort(open_lists[0], (size_t)set_count, sizeof(int), compare_size);
  Bits banned;
  memset(&banned, 0, sizeof banned);
  int result = search(0, set_count, banned);
  if (result < 0) {
    printf("HS N=%d budget %d sets %d nodes %lld verdict LIMIT\n", n, budget, set_count, nodes);
    return 3;
  }
  if (result == 1) {
    Bits hit;
    memset(&hit, 0, sizeof hit);
    for (int d = 0; d < success_depth; d++) bit_set(&hit, picked[d]);
    for (int k = 0; k < set_count; k++) {
      int touched = 0;
      for (int i = 0; i < WORDS; i++) touched |= (sets[k].w[i] & hit.w[i]) != 0;
      if (!touched) {
        fprintf(stderr, "hitting set misses set %d\n", k);
        return 4;
      }
    }
    printf("HS N=%d budget %d sets %d nodes %lld verdict FOUND H=[", n, budget, set_count, nodes);
    for (int d = 0; d < success_depth; d++) printf(d ? ", %d" : "%d", picked[d]);
    printf("]\n");
    return 0;
  }
  printf("HS N=%d budget %d sets %d nodes %lld verdict NONE\n", n, budget, set_count, nodes);
  return 0;
}
