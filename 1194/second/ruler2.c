#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIMIT_LENGTH 4096
#define LIMIT_MARKS 128
#define LIMIT_N 256

typedef struct {
  int n;
  long num, den;
  int strict;
  int length_cap;
  int stack[LIMIT_MARKS];
  int size;
  int diff_count[LIMIT_LENGTH + 1];
  char present[LIMIT_LENGTH + 1];
  long long visited;
  int solved;
  int solution[LIMIT_MARKS];
  int solution_size;
  int split_level, part, parts;
  long long split_seen;
} Search;

static int within_bound(const Search *s, int top, int gap) {
  long lhs = (long)(top + 1) * s->den;
  long rhs = s->num * (long)gap;
  return s->strict ? lhs < rhs : lhs <= rhs;
}

static int pair_allowed(const Search *s, int u, int v) {
  int gap = u > v ? u - v : v - u;
  int top = u > v ? u : v;
  if (gap > s->n) return 1;
  return within_bound(s, top, gap);
}

static void push_mark(Search *s, int x) {
  for (int i = 0; i < s->size; i++) s->diff_count[abs(x - s->stack[i])]++;
  s->stack[s->size++] = x;
  s->present[x] = 1;
}

static void pop_mark(Search *s) {
  int x = s->stack[--s->size];
  s->present[x] = 0;
  for (int i = 0; i < s->size; i++) s->diff_count[abs(x - s->stack[i])]--;
}

static int mark_is_consistent(const Search *s, int x) {
  for (int i = 0; i < s->size; i++) {
    int other = s->stack[i];
    if (other == x) continue;
    if (s->diff_count[abs(x - other)] != 1) return 0;
    if (!pair_allowed(s, x, other)) return 0;
  }
  return 1;
}

static int extend(Search *s, int lower, int upper, int *pushed) {
  *pushed = 0;
  int fresh[2] = {lower, upper};
  for (int k = 0; k < 2; k++) {
    int x = fresh[k];
    if (x < 0 || x > s->length_cap) goto fail;
    if (s->present[x]) continue;
    if (s->size >= LIMIT_MARKS) goto fail;
    push_mark(s, x);
    (*pushed)++;
    if (!mark_is_consistent(s, x)) goto fail;
  }
  return 1;
fail:
  while ((*pushed)-- > 0) pop_mark(s);
  *pushed = 0;
  return 0;
}

static int first_missing(const Search *s) {
  for (int g = 1; g <= s->n; g++)
    if (s->diff_count[g] == 0) return g;
  return 0;
}

static void explore(Search *s, int level) {
  s->visited++;
  int g = first_missing(s);
  if (g == 0) {
    s->solved = 1;
    s->solution_size = s->size;
    memcpy(s->solution, s->stack, sizeof s->stack);
    return;
  }
  for (int lower = 0; lower + g <= s->length_cap && !s->solved; lower++) {
    int upper = lower + g;
    if (!within_bound(s, upper, g)) break;
    int pushed;
    if (!extend(s, lower, upper, &pushed)) continue;
    int take = 1;
    if (level == s->split_level) take = (s->split_seen++ % s->parts) == s->part;
    if (take) explore(s, level + 1);
    while (pushed-- > 0) pop_mark(s);
  }
}

static int cmp(const void *a, const void *b) {
  int x = *(const int *)a, y = *(const int *)b;
  return (x > y) - (x < y);
}

int main(int argc, char **argv) {
  if (argc != 5 && argc != 8) {
    fprintf(stderr, "usage: %s N num den strict [split_level part parts]\n", argv[0]);
    return 1;
  }
  static Search s;
  s.n = atoi(argv[1]);
  s.num = atol(argv[2]);
  s.den = atol(argv[3]);
  s.strict = atoi(argv[4]);
  s.split_level = -1;
  s.part = 0;
  s.parts = 1;
  if (argc == 8) {
    s.split_level = atoi(argv[5]);
    s.part = atoi(argv[6]);
    s.parts = atoi(argv[7]);
  }
  if (s.n < 1 || s.n > LIMIT_N || s.num < 1 || s.den < 1 || s.parts < 1) return 1;
  long cap = (s.num * s.n) / s.den;
  if (cap > LIMIT_LENGTH) {
    fprintf(stderr, "length cap too large\n");
    return 2;
  }
  s.length_cap = (int)cap;
  push_mark(&s, 0);
  explore(&s, 0);
  if (s.solved) {
    qsort(s.solution, (size_t)s.solution_size, sizeof(int), cmp);
    printf("FOUND N=%d marks=[", s.n);
    for (int i = 0; i < s.solution_size; i++) printf("%s%d", i ? ", " : "", s.solution[i]);
    printf("]\n");
  }
  printf("DONE N=%d bound=%ld/%ld strict=%d part=%d/%d visited %lld verdict %s\n", s.n, s.num, s.den, s.strict, s.part,
         s.parts, s.visited, s.solved ? "FOUND" : "NONE");
  return 0;
}
