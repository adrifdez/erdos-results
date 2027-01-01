#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint64_t u64;

static int k_value;
static u64 range_begin, range_end;
static u64 early_primes[64], late_primes[256];
static int n_early, n_late;
static u64 *class_residues;
static u64 n_classes, class_modulus;

typedef struct {
  u64 begin, count;
  u64 early_count, early_sum, early_sumsq;
  u64 final_count;
  u64 *final_list;
  u64 final_cap;
} Slice;

static u64 power_mod(u64 base, u64 exponent, u64 p) {
  u64 result = 1;
  base %= p;
  while (exponent) {
    if (exponent & 1) result = result * base % p;
    base = base * base % p;
    exponent >>= 1;
  }
  return result;
}

static int passes(u64 x, u64 p) {
  u64 v = 1;
  u64 base = x % p;
  for (int j = 0; j < k_value; j++) {
    u64 factor = base + (u64)j;
    if (factor >= p) factor -= p;
    v = v * factor % p;
  }
  v = (v + 1) % p;
  if (v == 0) return 1;
  return power_mod(v, (p - 1) / 2, p) == 1;
}

static void test_one(Slice *s, u64 x) {
  int ok = 1;
  for (int i = 0; i < n_early && ok; i++) ok = passes(x, early_primes[i]);
  if (!ok) return;
  s->early_count++;
  s->early_sum += x;
  s->early_sumsq += x * x;
  for (int i = 0; i < n_late && ok; i++) ok = passes(x, late_primes[i]);
  if (!ok) return;
  if (s->final_count == s->final_cap) {
    s->final_cap = s->final_cap ? 2 * s->final_cap : 1024;
    s->final_list = realloc(s->final_list, s->final_cap * sizeof(u64));
  }
  s->final_list[s->final_count++] = x;
}

static void *work(void *arg) {
  Slice *s = (Slice *)arg;
  if (!class_residues) {
    for (u64 x = s->begin; x < s->begin + s->count; x++) test_one(s, x);
    return NULL;
  }
  for (u64 c = s->begin; c < s->begin + s->count; c++) {
    u64 r = class_residues[c];
    u64 x = r >= range_begin ? r : r + (range_begin - r + class_modulus - 1) / class_modulus * class_modulus;
    if (x == 0) x += class_modulus;
    for (; x <= range_end; x += class_modulus) test_one(s, x);
  }
  return NULL;
}

static int read_list(char *line, const char *name, u64 *out, int cap) {
  size_t len = strlen(name);
  if (strncmp(line, name, len) != 0 || line[len] != ' ') return -1;
  int n = 0;
  char *tok = strtok(line + len, " \n");
  while (tok) {
    if (n >= cap) {
      fprintf(stderr, "too many primes\n");
      exit(2);
    }
    out[n++] = strtoull(tok, NULL, 10);
    tok = strtok(NULL, " \n");
  }
  return n;
}

int main(int argc, char **argv) {
  if (argc < 6) {
    fprintf(stderr, "usage: direct PLAN K XA XB THREADS [LIST_FILE [CLASSES_FILE MODULUS]]\n");
    return 1;
  }
  k_value = atoi(argv[2]);
  range_begin = strtoull(argv[3], NULL, 10);
  range_end = strtoull(argv[4], NULL, 10);
  int threads = atoi(argv[5]);
  FILE *plan = fopen(argv[1], "r");
  if (!plan) return 2;
  char line[65536];
  while (fgets(line, sizeof line, plan)) {
    u64 tmp[256];
    int n;
    if ((n = read_list(line, "wheel", tmp, 256)) >= 0 || (n = read_list(line, "stage2", tmp, 256)) >= 0) {
      for (int i = 0; i < n; i++) early_primes[n_early++] = tmp[i];
    } else if ((n = read_list(line, "stage3", tmp, 256)) >= 0) {
      for (int i = 0; i < n; i++) late_primes[n_late++] = tmp[i];
    }
  }
  fclose(plan);
  fprintf(stderr, "direct: %d early primes, %d late primes\n", n_early, n_late);
  if (argc > 8) {
    FILE *cf = fopen(argv[7], "r");
    if (!cf) return 2;
    class_modulus = strtoull(argv[8], NULL, 10);
    u64 cap = 1024, value;
    class_residues = malloc(cap * sizeof(u64));
    while (fscanf(cf, "%llu", (unsigned long long *)&value) == 1) {
      if (n_classes == cap) {
        cap *= 2;
        class_residues = realloc(class_residues, cap * sizeof(u64));
      }
      class_residues[n_classes++] = value;
    }
    fclose(cf);
    fprintf(stderr, "direct: %llu residue classes modulo %llu\n", (unsigned long long)n_classes,
            (unsigned long long)class_modulus);
  }
  Slice *slices = calloc((size_t)threads, sizeof(Slice));
  pthread_t *ids = calloc((size_t)threads, sizeof(pthread_t));
  u64 first = class_residues ? 0 : range_begin;
  u64 total = class_residues ? n_classes : range_end - range_begin + 1;
  for (int t = 0; t < threads; t++) {
    slices[t].begin = first + total * (u64)t / (u64)threads;
    slices[t].count = total * (u64)(t + 1) / (u64)threads - total * (u64)t / (u64)threads;
    pthread_create(&ids[t], NULL, work, &slices[t]);
  }
  u64 count = 0, sum = 0, sumsq = 0, final_count = 0;
  for (int t = 0; t < threads; t++) {
    pthread_join(ids[t], NULL);
    count += slices[t].early_count;
    sum += slices[t].early_sum;
    sumsq += slices[t].early_sumsq;
    final_count += slices[t].final_count;
  }
  printf("stage2_survivors %llu sum %llu sumsq %llu\n", (unsigned long long)count, (unsigned long long)sum,
         (unsigned long long)sumsq);
  printf("final_survivors %llu\n", (unsigned long long)final_count);
  FILE *list = argc > 6 ? fopen(argv[6], "w") : NULL;
  for (int t = 0; t < threads; t++)
    for (u64 i = 0; i < slices[t].final_count; i++)
      if (list) fprintf(list, "%llu\n", (unsigned long long)slices[t].final_list[i]);
  if (list) fclose(list);
  return 0;
}
