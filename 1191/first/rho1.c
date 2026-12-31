#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef WORDS
#define WORDS 32
#endif
#define MAX_MARKS 64

typedef struct {
  uint64_t w[WORDS];
} Bits;

static int marks_n;
static int64_t bound_num, bound_den;
static int bound_strict;
static int64_t limit[MAX_MARKS + 1];
static int64_t reach[MAX_MARKS + 1];
static int64_t prefix_reach[MAX_MARKS + 1];
static int ruler[MAX_MARKS + 1];
static int best_ruler[MAX_MARKS + 1];
static int have_best;
static int64_t best_num, best_den;
static uint64_t nodes;
static int minimize;
static int pieces = 1, piece = 0, piece_depth = 0;
static uint64_t piece_rank;
static int stop_at_first;
static int found_any;
static const char *shared_path;
static void compute_envelope(int64_t num, int64_t den, int strict, int64_t *out_limit, int64_t *out_reach);
static uint64_t next_shared_check = 1 << 22;

static void adopt_bound(int64_t num, int64_t den) {
  if (bound_strict && num * bound_den >= bound_num * den) return;
  if (!bound_strict && num * bound_den > bound_num * den) return;
  bound_num = num;
  bound_den = den;
  bound_strict = 1;
  compute_envelope(bound_num, bound_den, 1, limit, reach);
}

static void read_shared(void) {
  if (!shared_path) return;
  FILE *file = fopen(shared_path, "r");
  if (!file) return;
  int64_t num, den;
  if (fscanf(file, "%" SCNd64 " %" SCNd64, &num, &den) == 2 && num > 0 && den > 0) adopt_bound(num, den);
  fclose(file);
}

static void write_shared(void) {
  if (!shared_path) return;
  read_shared();
  if (!(bound_num == best_num && bound_den == best_den)) return;
  char temporary[4096];
  snprintf(temporary, sizeof(temporary), "%s.%d.%d", shared_path, piece, (int)getpid());
  FILE *file = fopen(temporary, "w");
  if (!file) return;
  fprintf(file, "%" PRId64 " %" PRId64 "\n", best_num, best_den);
  fclose(file);
  FILE *again = fopen(shared_path, "r");
  int64_t num = 0, den = 1;
  int ok = again && fscanf(again, "%" SCNd64 " %" SCNd64, &num, &den) == 2;
  if (again) fclose(again);
  if (ok && num * best_den <= best_num * den) {
    remove(temporary);
    return;
  }
  rename(temporary, shared_path);
}

static int64_t triangle(int64_t m) { return m * (m + 1) / 2; }

static void compute_envelope(int64_t num, int64_t den, int strict, int64_t *out_limit, int64_t *out_reach) {
  for (int k = 1; k <= marks_n; ++k) {
    int64_t scaled = num * k * k;
    out_limit[k] = strict ? (scaled - 1) / den : scaled / den;
  }
  for (int k = 1; k <= marks_n; ++k) {
    int64_t value = out_limit[k];
    for (int j = k; j <= marks_n; ++j) {
      int64_t candidate = out_limit[j] - triangle(j - k);
      if (candidate < value) value = candidate;
    }
    out_reach[k] = value;
  }
}

static void shift_left(Bits *out, const Bits *in, int s) {
  int word_shift = s / 64, bit_shift = s % 64;
  for (int i = WORDS - 1; i >= 0; --i) {
    uint64_t value = 0;
    int source = i - word_shift;
    if (source >= 0) {
      value = in->w[source] << bit_shift;
      if (bit_shift && source > 0) value |= in->w[source - 1] >> (64 - bit_shift);
    }
    out->w[i] = value;
  }
}

static void shift_right(Bits *out, const Bits *in, int s) {
  int word_shift = s / 64, bit_shift = s % 64;
  for (int i = 0; i < WORDS; ++i) {
    uint64_t value = 0;
    int source = i + word_shift;
    if (source < WORDS) {
      value = in->w[source] >> bit_shift;
      if (bit_shift && source + 1 < WORDS) value |= in->w[source + 1] << (64 - bit_shift);
    }
    out->w[i] = value;
  }
}

static int test_bit(const Bits *b, int i) { return (b->w[i / 64] >> (i % 64)) & 1; }

static void record_ruler(void) {
  int64_t num = ruler[1], den = 1;
  for (int k = 1; k <= marks_n; ++k) {
    int64_t kk = (int64_t)k * k;
    if ((int64_t)ruler[k] * den > num * kk) {
      num = ruler[k];
      den = kk;
    }
  }
  if (bound_strict ? num * bound_den >= bound_num * den : num * bound_den > bound_num * den) return;
  found_any = 1;
  if (!have_best || num * best_den < best_num * den) {
    have_best = 1;
    best_num = num;
    best_den = den;
    memcpy(best_ruler, ruler, sizeof(ruler));
    printf("FOUND value %" PRId64 "/%" PRId64 " nodes %" PRIu64 " marks", num, den, nodes);
    for (int k = 0; k <= marks_n; ++k) printf(" %d", ruler[k]);
    printf("\n");
    fflush(stdout);
  }
  if (minimize) {
    bound_num = best_num;
    bound_den = best_den;
    bound_strict = 1;
    compute_envelope(bound_num, bound_den, 1, limit, reach);
    write_shared();
  }
}

static int prefix_fits_current(int depth) {
  for (int k = 1; k <= depth; ++k)
    if (ruler[k] > reach[k]) return 0;
  return 1;
}

static int search(int depth, const Bits *list, const Bits *dist, const Bits *comp) {
  if (depth == marks_n) {
    record_ruler();
    return stop_at_first;
  }
  if (depth == piece_depth && pieces > 1) {
    uint64_t rank = piece_rank++;
    if ((int)(rank % pieces) != piece) return 0;
    if (!prefix_fits_current(depth)) return 0;
  }
  int position = ruler[depth];
  int next = depth + 1;
  for (int step = 1;; ++step) {
    int64_t top = depth < piece_depth ? prefix_reach[next] : reach[next];
    if (position + step > top) break;
    if (test_bit(comp, step)) continue;
    Bits new_list, new_dist, new_comp, shifted;
    shift_left(&new_list, list, step);
    new_list.w[step / 64] |= (uint64_t)1 << (step % 64);
    for (int i = 0; i < WORDS; ++i) new_dist.w[i] = dist->w[i] | new_list.w[i];
    shift_right(&shifted, comp, step);
    for (int i = 0; i < WORDS; ++i) new_comp.w[i] = shifted.w[i] | new_dist.w[i];
    ruler[next] = position + step;
    ++nodes;
    if (minimize && nodes >= next_shared_check) {
      next_shared_check = nodes + (1 << 22);
      read_shared();
    }
    if (search(next, &new_list, &new_dist, &new_comp)) return 1;
  }
  return 0;
}

int main(int argc, char **argv) {
  if (argc < 5) {
    fprintf(stderr, "usage: %s n num den mode(le|lt|min) [pieces piece depth [shared_bound_file]]\n", argv[0]);
    return 2;
  }
  marks_n = atoi(argv[1]);
  bound_num = atoll(argv[2]);
  bound_den = atoll(argv[3]);
  const char *mode = argv[4];
  if (argc > 7) {
    pieces = atoi(argv[5]);
    piece = atoi(argv[6]);
    piece_depth = atoi(argv[7]);
  }
  if (argc > 8) shared_path = argv[8];
  if (marks_n < 1 || marks_n > MAX_MARKS) return 2;
  minimize = strcmp(mode, "min") == 0;
  bound_strict = strcmp(mode, "lt") == 0;
  stop_at_first = !minimize;
  compute_envelope(bound_num, bound_den, bound_strict, limit, reach);
  memcpy(prefix_reach, reach, sizeof(reach));
  if (minimize) read_shared();
  if (limit[marks_n] >= 64 * WORDS - 1) {
    fprintf(stderr, "envelope too wide for the bit sets\n");
    return 2;
  }
  Bits empty;
  memset(&empty, 0, sizeof(empty));
  ruler[0] = 0;
  search(0, &empty, &empty, &empty);
  if (minimize) {
    if (have_best)
      printf("RESULT n %d mode min pieces %d piece %d depth %d best %" PRId64 "/%" PRId64 " nodes %" PRIu64 "\n", marks_n, pieces,
             piece, piece_depth, best_num, best_den, nodes);
    else
      printf("RESULT n %d mode min pieces %d piece %d depth %d best none nodes %" PRIu64 "\n", marks_n, pieces, piece, piece_depth,
             nodes);
  } else {
    printf("RESULT n %d mode %s bound %" PRId64 "/%" PRId64 " pieces %d piece %d depth %d verdict %s nodes %" PRIu64 "\n", marks_n, mode,
           bound_num, bound_den, pieces, piece, piece_depth, found_any ? "FOUND" : "NONE", nodes);
  }
  return 0;
}
