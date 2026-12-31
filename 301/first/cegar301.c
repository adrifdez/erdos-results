#include <gmp.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>

enum { MAXN = 340, WORDS = 6, MAX_LEVELS = 80, MAX_GROUP = 40, MAX_SMOOTH = 120 };

typedef struct {
  uint64_t bits[WORDS];
} Set;

static int N, K;
static int largest_prime[MAXN + 1];
static int is_prime[MAXN + 1];
static mpz_t L, E, weight[MAXN + 1];
static uint64_t M;

static int level_count;
static int level_prime[MAX_LEVELS];
static unsigned long level_modulus[MAX_LEVELS];

static Set *pool;
static size_t pool_size, pool_capacity;
static size_t *hash_table;
static size_t hash_capacity;

static int set_has(const Set *s, int x) { return (int)((s->bits[x >> 6] >> (x & 63)) & 1); }
static void set_add(Set *s, int x) { s->bits[x >> 6] |= 1ULL << (x & 63); }
static int set_equal(const Set *a, const Set *b) { return memcmp(a, b, sizeof(Set)) == 0; }

static uint64_t set_hash(const Set *s) {
  uint64_t h = 1469598103934665603ULL;
  for (int i = 0; i < WORDS; i++) h = (h ^ s->bits[i]) * 1099511628211ULL;
  return h;
}

static void hash_rebuild(void) {
  free(hash_table);
  hash_capacity = 1024;
  while (hash_capacity < 4 * (pool_size + 16)) hash_capacity <<= 1;
  hash_table = malloc(hash_capacity * sizeof(size_t));
  for (size_t i = 0; i < hash_capacity; i++) hash_table[i] = SIZE_MAX;
  for (size_t i = 0; i < pool_size; i++) {
    size_t slot = set_hash(&pool[i]) & (hash_capacity - 1);
    while (hash_table[slot] != SIZE_MAX) slot = (slot + 1) & (hash_capacity - 1);
    hash_table[slot] = i;
  }
}

static int pool_insert(const Set *s) {
  if (4 * (pool_size + 1) > hash_capacity) hash_rebuild();
  size_t slot = set_hash(s) & (hash_capacity - 1);
  while (hash_table[slot] != SIZE_MAX) {
    if (set_equal(&pool[hash_table[slot]], s)) return 0;
    slot = (slot + 1) & (hash_capacity - 1);
  }
  if (pool_size == pool_capacity) {
    pool_capacity = pool_capacity ? 2 * pool_capacity : 1024;
    pool = realloc(pool, pool_capacity * sizeof(Set));
  }
  pool[pool_size] = *s;
  hash_table[slot] = pool_size;
  pool_size++;
  return 1;
}

static int valuation(int x, int p) {
  int v = 0;
  while (x % p == 0) {
    x /= p;
    v++;
  }
  return v;
}

static int in_bitset_class(int b) { return largest_prime[b] <= 7 && valuation(b, 7) <= 1; }

static void setup_arithmetic(void) {
  for (int i = 2; i <= N; i++) is_prime[i] = 1;
  for (int i = 2; i <= N; i++)
    if (is_prime[i])
      for (int j = 2 * i; j <= N; j += i) is_prime[j] = 0;
  largest_prime[1] = 1;
  for (int b = 2; b <= N; b++) {
    int best = 1;
    for (int p = 2; p <= b; p++)
      if (is_prime[p] && b % p == 0) best = p;
    largest_prime[b] = best;
  }
  mpz_init_set_ui(L, 1);
  mpz_init_set_ui(E, 1);
  M = 1;
  level_count = 0;
  int exponent7 = 0;
  for (int p = N; p >= 2; p--) {
    if (!is_prime[p]) continue;
    unsigned long q = 1;
    int e = 0;
    while (q * (unsigned long)p <= (unsigned long)N) {
      q *= (unsigned long)p;
      e++;
    }
    mpz_mul_ui(L, L, q);
    if (p >= 11) {
      mpz_mul_ui(E, E, q);
      level_prime[level_count] = p;
      level_modulus[level_count] = q;
      level_count++;
    } else if (p == 7) {
      exponent7 = e;
    } else {
      M *= q;
    }
  }
  unsigned long modulus49 = 1;
  if (exponent7 >= 1) {
    M *= 7;
    for (int i = 1; i < exponent7; i++) modulus49 *= 7;
  }
  mpz_mul_ui(E, E, modulus49);
  level_prime[level_count] = 49;
  level_modulus[level_count] = modulus49;
  level_count++;
  for (int b = 1; b <= N; b++) {
    mpz_init(weight[b]);
    mpz_divexact_ui(weight[b], L, (unsigned long)b);
  }
  mpz_t check;
  mpz_init(check);
  mpz_mul_ui(check, E, M);
  if (mpz_cmp(check, L) != 0) {
    fprintf(stderr, "factorisation of L failed\n");
    exit(5);
  }
  mpz_clear(check);
}

static int level_of(int b) {
  if (largest_prime[b] >= 11) {
    for (int lv = 0; lv < level_count; lv++)
      if (level_prime[lv] == largest_prime[b]) return lv;
    return -1;
  }
  if (in_bitset_class(b)) return -1;
  return level_count - 1;
}

typedef struct {
  int count;
  int element[MAX_SMOOTH];
  uint64_t value[MAX_SMOOTH];
  uint64_t total[MAX_SMOOTH + 1];
  size_t words[MAX_SMOOTH + 1];
  uint64_t *snapshot[MAX_SMOOTH + 1];
} SmoothTable;

static SmoothTable smooth;

static void free_smooth(void) {
  for (int k = 0; k <= smooth.count; k++) free(smooth.snapshot[k]);
  memset(&smooth, 0, sizeof smooth);
}

static void build_smooth(const int *in_a) {
  free_smooth();
  for (int b = N; b >= 2; b--)
    if (in_a[b] && in_bitset_class(b)) {
      smooth.element[smooth.count] = b;
      smooth.value[smooth.count] = M / (uint64_t)b;
      smooth.count++;
    }
  smooth.total[0] = 0;
  for (int k = 0; k < smooth.count; k++) smooth.total[k + 1] = smooth.total[k] + smooth.value[k];
  for (int k = 0; k <= smooth.count; k++) smooth.words[k] = (size_t)(smooth.total[k] / 64 + 1);
  smooth.snapshot[0] = calloc(smooth.words[0], sizeof(uint64_t));
  smooth.snapshot[0][0] = 1;
  for (int k = 0; k < smooth.count; k++) {
    const uint64_t *prev = smooth.snapshot[k];
    size_t prev_words = smooth.words[k];
    size_t next_words = smooth.words[k + 1];
    uint64_t *next = calloc(next_words, sizeof(uint64_t));
    memcpy(next, prev, prev_words * sizeof(uint64_t));
    uint64_t shift = smooth.value[k];
    size_t word_shift = (size_t)(shift / 64);
    unsigned bit_shift = (unsigned)(shift % 64);
    for (size_t src = 0; src < prev_words; src++) {
      uint64_t word = prev[src];
      if (!word) continue;
      size_t dst = src + word_shift;
      if (dst < next_words) next[dst] |= word << bit_shift;
      if (bit_shift && dst + 1 < next_words) next[dst + 1] |= word >> (64 - bit_shift);
    }
    smooth.snapshot[k + 1] = next;
  }
}

static int smooth_reachable(int k, uint64_t t) {
  if (t > smooth.total[k]) return 0;
  return (int)((smooth.snapshot[k][t / 64] >> (t % 64)) & 1);
}

static int smooth_reconstruct(int k, uint64_t t, int *out) {
  int used = 0;
  for (int i = k; i > 0; i--) {
    if (smooth_reachable(i - 1, t)) continue;
    out[used++] = smooth.element[i - 1];
    t -= smooth.value[i - 1];
  }
  return t == 0 ? used : -1;
}

static int group[MAX_LEVELS][MAX_GROUP];
static int group_size[MAX_LEVELS];
static int active_size[MAX_LEVELS];
static mpz_t bound[MAX_LEVELS][MAX_GROUP + 1];
static mpz_t rest[MAX_LEVELS + 1];
static mpz_t scratch;

static void build_groups(const int *in_a) {
  for (int lv = 0; lv < level_count; lv++) group_size[lv] = 0;
  for (int b = N; b >= 2; b--) {
    if (!in_a[b]) continue;
    int lv = level_of(b);
    if (lv < 0) continue;
    if (group_size[lv] == MAX_GROUP) {
      fprintf(stderr, "group too large\n");
      exit(5);
    }
    group[lv][group_size[lv]++] = b;
  }
}

typedef struct {
  int a;
  int smooth_prefix;
  int chosen[MAXN];
  int chosen_count;
  int found;
  int limit;
  long nodes;
} Search;

static Search search;
static Set *found_relations;
static size_t found_count, found_capacity;

static void record_relation(const int *extra, int extra_count) {
  Set s;
  memset(&s, 0, sizeof s);
  set_add(&s, search.a);
  for (int i = 0; i < search.chosen_count; i++) set_add(&s, search.chosen[i]);
  for (int i = 0; i < extra_count; i++) set_add(&s, extra[i]);
  if (found_count == found_capacity) {
    found_capacity = found_capacity ? 2 * found_capacity : 256;
    found_relations = realloc(found_relations, found_capacity * sizeof(Set));
  }
  found_relations[found_count++] = s;
  search.found++;
}

static void finish_bottom(const mpz_t r) {
  if (!mpz_divisible_p(r, E)) return;
  mpz_divexact(scratch, r, E);
  if (!mpz_fits_ulong_p(scratch)) return;
  uint64_t s = mpz_get_ui(scratch);
  if (!smooth_reachable(search.smooth_prefix, s)) return;
  int extra[MAX_SMOOTH];
  int used = smooth_reconstruct(search.smooth_prefix, s, extra);
  if (used < 0) {
    fprintf(stderr, "reconstruction failed\n");
    exit(3);
  }
  record_relation(extra, used);
}

static void descend(int level, int index, const mpz_t r) {
  if (search.found >= search.limit) return;
  search.nodes++;
  if (mpz_sgn(r) < 0) return;
  if (mpz_cmp(r, bound[level][index]) > 0) return;
  if (index == active_size[level]) {
    if (!mpz_divisible_ui_p(r, level_modulus[level])) return;
    if (level + 1 == level_count)
      finish_bottom(r);
    else
      descend(level + 1, 0, r);
    return;
  }
  descend(level, index + 1, r);
  int b = group[level][index];
  if (mpz_cmp(r, weight[b]) < 0) return;
  mpz_t next;
  mpz_init(next);
  mpz_sub(next, r, weight[b]);
  search.chosen[search.chosen_count++] = b;
  descend(level, index + 1, next);
  search.chosen_count--;
  mpz_clear(next);
}

static void relations_for(int a, int limit) {
  search.a = a;
  search.found = 0;
  search.limit = limit;
  search.chosen_count = 0;
  search.smooth_prefix = 0;
  while (search.smooth_prefix < smooth.count && smooth.element[search.smooth_prefix] > a) search.smooth_prefix++;
  for (int lv = 0; lv < level_count; lv++) {
    int n = 0;
    while (n < group_size[lv] && group[lv][n] > a) n++;
    active_size[lv] = n;
  }
  mpz_set_ui(rest[level_count], smooth.total[search.smooth_prefix]);
  mpz_mul(rest[level_count], rest[level_count], E);
  for (int lv = level_count - 1; lv >= 0; lv--) {
    mpz_set(bound[lv][active_size[lv]], rest[lv + 1]);
    for (int i = active_size[lv] - 1; i >= 0; i--) mpz_add(bound[lv][i], bound[lv][i + 1], weight[group[lv][i]]);
    mpz_set(rest[lv], bound[lv][0]);
  }
  descend(0, 0, weight[a]);
}

static size_t find_relations(const int *in_a, int per_a, size_t total_limit) {
  found_count = 0;
  build_smooth(in_a);
  build_groups(in_a);
  for (int a = N; a >= 1 && found_count < total_limit; a--)
    if (in_a[a]) relations_for(a, per_a);
  return found_count;
}

static int verify_relation(const Set *s) {
  int smallest = 0, size = 0;
  mpz_t sum;
  mpz_init(sum);
  for (int x = 1; x < 64 * WORDS; x++)
    if (set_has(s, x)) {
      if (x > N) {
        mpz_clear(sum);
        return 0;
      }
      if (!smallest)
        smallest = x;
      else
        mpz_add(sum, sum, weight[x]);
      size++;
    }
  int ok = size >= 3 && mpz_cmp(sum, weight[smallest]) == 0;
  mpz_clear(sum);
  return ok;
}

static void write_cnf(const char *path, int target) {
  int budget = N - target;
  FILE *out = fopen(path, "w");
  if (!out) {
    perror(path);
    exit(2);
  }
  long vars = N;
  long clauses = (long)pool_size;
  long aux_base = N;
  if (budget == 0) {
    clauses += N;
  } else {
    vars += (long)(N - 1) * budget;
    clauses += 1 + (budget - 1) + (long)(N - 2) * (2 + 2 * (budget - 1) + 1) + 1;
  }
  fprintf(out, "p cnf %ld %ld\n", vars, clauses);
  for (size_t i = 0; i < pool_size; i++) {
    for (int x = 1; x <= N; x++)
      if (set_has(&pool[i], x)) fprintf(out, "-%d ", x);
    fprintf(out, "0\n");
  }
  if (budget == 0) {
    for (int x = 1; x <= N; x++) fprintf(out, "%d 0\n", x);
  } else {
#define S(i, j) (aux_base + (long)((i)-1) * budget + (j))
    fprintf(out, "%d %ld 0\n", 1, S(1, 1));
    for (int j = 2; j <= budget; j++) fprintf(out, "-%ld 0\n", S(1, j));
    for (int i = 2; i < N; i++) {
      fprintf(out, "%d %ld 0\n", i, S(i, 1));
      fprintf(out, "-%ld %ld 0\n", S(i - 1, 1), S(i, 1));
      for (int j = 2; j <= budget; j++) {
        fprintf(out, "%d -%ld %ld 0\n", i, S(i - 1, j - 1), S(i, j));
        fprintf(out, "-%ld %ld 0\n", S(i - 1, j), S(i, j));
      }
      fprintf(out, "%d -%ld 0\n", i, S(i - 1, budget));
    }
    fprintf(out, "%d -%ld 0\n", N, S(N - 1, budget));
#undef S
  }
  fclose(out);
}

static const char *solver = "cadical";

static int solve_cnf(const char *cnf, const char *model_path, const char *proof_path, int *in_a) {
  char command[4096];
  if (proof_path)
    snprintf(command, sizeof command, "%s -q --binary=false %s %s > %s", solver, cnf, proof_path, model_path);
  else
    snprintf(command, sizeof command, "%s -q %s > %s", solver, cnf, model_path);
  int status = system(command);
  int code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  if (code == 20) return 0;
  if (code != 10) {
    fprintf(stderr, "solver failed with %d\n", code);
    exit(4);
  }
  FILE *in = fopen(model_path, "r");
  static char line[1 << 20];
  for (int x = 0; x <= N; x++) in_a[x] = 0;
  while (fgets(line, sizeof line, in)) {
    if (line[0] != 'v') continue;
    char *p = line + 1;
    char *end;
    for (;;) {
      long lit = strtol(p, &end, 10);
      if (end == p) break;
      p = end;
      if (lit > 0 && lit <= N) in_a[lit] = 1;
    }
  }
  fclose(in);
  return 1;
}


static long long oracle_nodes;
static int oracle_budget;
static int oracle_threads = 1;
static atomic_int oracle_stop;

enum { ORACLE_DEPTH = MAXN + 4 };

typedef struct {
  int depth;
  int choice[MAXN + 1];
  Set banned;
  int open_count;
  int *open;
} FrontierNode;

typedef struct {
  long long nodes;
  int choice[MAXN + 1];
  int *open[ORACLE_DEPTH];
  size_t capacity[ORACLE_DEPTH];
  int collect_depth;
  FrontierNode *frontier;
  size_t frontier_count, frontier_capacity;
  int watch_stop;
} Oracle;

static int *open_at(Oracle *o, int depth) {
  if (depth >= ORACLE_DEPTH) {
    fprintf(stderr, "oracle too deep\n");
    exit(5);
  }
  if (o->capacity[depth] < pool_size + 1) {
    free(o->open[depth]);
    o->open[depth] = malloc((pool_size + 1) * sizeof(int));
    o->capacity[depth] = pool_size + 1;
  }
  return o->open[depth];
}

static int set_allowed(const Set *s, const Set *banned) {
  int count = 0;
  for (int i = 0; i < WORDS; i++) count += __builtin_popcountll(s->bits[i] & ~banned->bits[i]);
  return count;
}

static void record_frontier(Oracle *o, int depth, int open_count, const Set *banned, const int *open) {
  if (o->frontier_count == o->frontier_capacity) {
    o->frontier_capacity = o->frontier_capacity ? 2 * o->frontier_capacity : 256;
    o->frontier = realloc(o->frontier, o->frontier_capacity * sizeof(FrontierNode));
  }
  FrontierNode *node = &o->frontier[o->frontier_count++];
  node->depth = depth;
  memcpy(node->choice, o->choice, sizeof(int) * (size_t)depth);
  node->banned = *banned;
  node->open_count = open_count;
  node->open = malloc(sizeof(int) * (size_t)(open_count + 1));
  memcpy(node->open, open, sizeof(int) * (size_t)open_count);
}

static int oracle_search(Oracle *o, int depth, int open_count, Set banned) {
  o->nodes++;
  if (o->watch_stop && (o->nodes & 1023) == 0 && atomic_load(&oracle_stop)) return 0;
  if (open_count == 0) {
    o->choice[depth] = 0;
    return depth + 1;
  }
  if (depth >= oracle_budget) return 0;
  int *open = open_at(o, depth);
  if (o->collect_depth == depth) {
    record_frontier(o, depth, open_count, &banned, open);
    return 0;
  }
  int smallest = -1, smallest_size = 1 << 30;
  for (int k = 0; k < open_count; k++) {
    int allowed = set_allowed(&pool[open[k]], &banned);
    if (allowed == 0) return 0;
    if (allowed < smallest_size) {
      smallest_size = allowed;
      smallest = open[k];
    }
  }
  if (smallest_size > 1) {
    Set covered;
    memset(&covered, 0, sizeof covered);
    int packing = 0;
    for (int k = 0; k < open_count && depth + packing <= oracle_budget; k++) {
      const Set *s = &pool[open[k]];
      int clash = 0;
      for (int i = 0; i < WORDS; i++) clash |= (s->bits[i] & ~banned.bits[i] & covered.bits[i]) != 0;
      if (clash) continue;
      for (int i = 0; i < WORDS; i++) covered.bits[i] |= s->bits[i] & ~banned.bits[i];
      packing++;
    }
    if (depth + packing > oracle_budget) return 0;
  }
  int options[MAXN];
  int option_weight[MAXN];
  int option_count = 0;
  for (int x = N; x >= 1; x--)
    if (set_has(&pool[smallest], x) && !set_has(&banned, x)) {
      options[option_count] = x;
      option_weight[option_count] = 0;
      option_count++;
    }
  if (option_count > 1)
    for (int k = 0; k < open_count; k++)
      for (int j = 0; j < option_count; j++) option_weight[j] += set_has(&pool[open[k]], options[j]);
  for (int j = 1; j < option_count; j++)
    for (int i = j; i > 0 && option_weight[i] > option_weight[i - 1]; i--) {
      int t = options[i];
      options[i] = options[i - 1];
      options[i - 1] = t;
      t = option_weight[i];
      option_weight[i] = option_weight[i - 1];
      option_weight[i - 1] = t;
    }
  Set branch_banned = banned;
  for (int j = 0; j < option_count; j++) {
    int pick = options[j];
    int *next = open_at(o, depth + 1);
    int next_count = 0;
    for (int k = 0; k < open_count; k++)
      if (!set_has(&pool[open[k]], pick)) next[next_count++] = open[k];
    o->choice[depth] = pick;
    int result = oracle_search(o, depth + 1, next_count, branch_banned);
    if (result) return result;
    set_add(&branch_banned, pick);
  }
  return 0;
}

static int compare_pool_size(const void *x, const void *y) {
  int a = 0, b = 0;
  for (int i = 0; i < WORDS; i++) {
    a += __builtin_popcountll(pool[*(const int *)x].bits[i]);
    b += __builtin_popcountll(pool[*(const int *)y].bits[i]);
  }
  return (a > b) - (a < b);
}

static Oracle main_oracle;
static Oracle *worker_oracles;
static FrontierNode *shared_frontier;
static size_t shared_frontier_count;
static atomic_size_t next_frontier;
static pthread_mutex_t result_lock = PTHREAD_MUTEX_INITIALIZER;
static int shared_result_depth;
static int shared_result_choice[MAXN + 1];

static void *oracle_worker(void *argument) {
  Oracle *o = argument;
  for (;;) {
    if (atomic_load(&oracle_stop)) break;
    size_t index = atomic_fetch_add(&next_frontier, 1);
    if (index >= shared_frontier_count) break;
    FrontierNode *node = &shared_frontier[index];
    memcpy(o->choice, node->choice, sizeof(int) * (size_t)node->depth);
    int *open = open_at(o, node->depth);
    memcpy(open, node->open, sizeof(int) * (size_t)node->open_count);
    int result = oracle_search(o, node->depth, node->open_count, node->banned);
    if (result) {
      pthread_mutex_lock(&result_lock);
      if (!atomic_load(&oracle_stop)) {
        shared_result_depth = result - 1;
        memcpy(shared_result_choice, o->choice, sizeof(int) * (size_t)(result - 1));
        atomic_store(&oracle_stop, 1);
      }
      pthread_mutex_unlock(&result_lock);
      break;
    }
  }
  return NULL;
}

static int oracle_solve(int target, int *in_a) {
  oracle_budget = N - target;
  Oracle *o = &main_oracle;
  int *root = open_at(o, 0);
  for (size_t k = 0; k < pool_size; k++) root[k] = (int)k;
  qsort(root, pool_size, sizeof(int), compare_pool_size);
  Set banned;
  memset(&banned, 0, sizeof banned);
  int depth_found = -1;
  if (oracle_threads <= 1) {
    o->collect_depth = -1;
    o->watch_stop = 0;
    int result = oracle_search(o, 0, (int)pool_size, banned);
    oracle_nodes += o->nodes;
    o->nodes = 0;
    if (result) depth_found = result - 1;
    if (depth_found >= 0) memcpy(shared_result_choice, o->choice, sizeof(int) * (size_t)depth_found);
  } else {
    int split = 1;
    for (;;) {
      for (size_t i = 0; i < o->frontier_count; i++) free(o->frontier[i].open);
      o->frontier_count = 0;
      o->collect_depth = split;
      o->watch_stop = 0;
      int result = oracle_search(o, 0, (int)pool_size, banned);
      oracle_nodes += o->nodes;
      o->nodes = 0;
      if (result) {
        depth_found = result - 1;
        memcpy(shared_result_choice, o->choice, sizeof(int) * (size_t)depth_found);
        break;
      }
      if (o->frontier_count >= (size_t)(64 * oracle_threads) || split >= oracle_budget) break;
      split++;
    }
    if (depth_found < 0 && o->frontier_count > 0) {
      if (!worker_oracles) worker_oracles = calloc((size_t)oracle_threads, sizeof(Oracle));
      shared_frontier = o->frontier;
      shared_frontier_count = o->frontier_count;
      atomic_store(&next_frontier, 0);
      atomic_store(&oracle_stop, 0);
      pthread_t threads[256];
      for (int t = 0; t < oracle_threads; t++) {
        worker_oracles[t].collect_depth = -1;
        worker_oracles[t].watch_stop = 1;
        worker_oracles[t].nodes = 0;
        pthread_create(&threads[t], NULL, oracle_worker, &worker_oracles[t]);
      }
      for (int t = 0; t < oracle_threads; t++) {
        pthread_join(threads[t], NULL);
        oracle_nodes += worker_oracles[t].nodes;
      }
      if (atomic_load(&oracle_stop)) depth_found = shared_result_depth;
    }
    for (size_t i = 0; i < o->frontier_count; i++) free(o->frontier[i].open);
    o->frontier_count = 0;
  }
  if (depth_found < 0) return 0;
  for (int x = 1; x <= N; x++) in_a[x] = 1;
  in_a[0] = 0;
  for (int i = 0; i < depth_found; i++) in_a[shared_result_choice[i]] = 0;
  return 1;
}


static uint64_t random_state = 0x9e3779b97f4a7c15ULL;

static uint64_t next_random(void) {
  random_state ^= random_state << 13;
  random_state ^= random_state >> 7;
  random_state ^= random_state << 17;
  return random_state;
}

typedef struct {
  int *members;
  int member_start[MAXN + 2];
  int *items;
  int *item_start;
  int *hit_count;
  long *set_weight;
  long gain[MAXN + 1];
  long critical[MAXN + 1];
  long age[MAXN + 1];
  int in_hit[MAXN + 1];
  int *unhit;
  int *unhit_position;
  int unhit_count;
} LocalState;

static LocalState local;
static size_t local_capacity;

static void local_mark_unhit(int s) {
  local.unhit_position[s] = local.unhit_count;
  local.unhit[local.unhit_count++] = s;
}

static void local_mark_hit(int s) {
  int position = local.unhit_position[s];
  int last = local.unhit[--local.unhit_count];
  local.unhit[position] = last;
  local.unhit_position[last] = position;
}

static void local_add(int y) {
  local.in_hit[y] = 1;
  local.critical[y] = 0;
  for (int k = local.member_start[y]; k < local.member_start[y + 1]; k++) {
    int s = local.members[k];
    local.hit_count[s]++;
    if (local.hit_count[s] == 1) {
      local_mark_hit(s);
      for (int j = local.item_start[s]; j < local.item_start[s + 1]; j++)
        if (local.items[j] != y) local.gain[local.items[j]] -= local.set_weight[s];
      local.critical[y] += local.set_weight[s];
    } else if (local.hit_count[s] == 2) {
      for (int j = local.item_start[s]; j < local.item_start[s + 1]; j++) {
        int x = local.items[j];
        if (x != y && local.in_hit[x]) local.critical[x] -= local.set_weight[s];
      }
    }
  }
  local.gain[y] = 0;
}

static void local_remove(int x) {
  local.in_hit[x] = 0;
  local.gain[x] = 0;
  for (int k = local.member_start[x]; k < local.member_start[x + 1]; k++) {
    int s = local.members[k];
    local.hit_count[s]--;
    if (local.hit_count[s] == 0) {
      local_mark_unhit(s);
      for (int j = local.item_start[s]; j < local.item_start[s + 1]; j++) local.gain[local.items[j]] += local.set_weight[s];
    } else if (local.hit_count[s] == 1) {
      for (int j = local.item_start[s]; j < local.item_start[s + 1]; j++)
        if (local.in_hit[local.items[j]]) local.critical[local.items[j]] += local.set_weight[s];
    }
  }
  local.critical[x] = 0;
}

static int local_search(int target, int *in_a, long steps) {
  int budget = N - target;
  size_t incidences = 0;
  for (size_t s = 0; s < pool_size; s++)
    for (int i = 0; i < WORDS; i++) incidences += (size_t)__builtin_popcountll(pool[s].bits[i]);
  free(local.items);
  free(local.item_start);
  local.items = malloc((incidences + 1) * sizeof(int));
  local.item_start = malloc((pool_size + 2) * sizeof(int));
  free(local.members);
  local.members = malloc((incidences + 1) * sizeof(int));
  {
    int at = 0;
    for (size_t s = 0; s < pool_size; s++) {
      local.item_start[s] = at;
      for (int x = 1; x <= N; x++)
        if (set_has(&pool[s], x)) local.items[at++] = x;
    }
    local.item_start[pool_size] = at;
  }
  if (local_capacity < pool_size + 1) {
    free(local.hit_count);
    free(local.set_weight);
    free(local.unhit);
    free(local.unhit_position);
    local_capacity = 2 * pool_size + 16;
    local.hit_count = malloc(local_capacity * sizeof(int));
    local.set_weight = malloc(local_capacity * sizeof(long));
    local.unhit = malloc(local_capacity * sizeof(int));
    local.unhit_position = malloc(local_capacity * sizeof(int));
  }
  int count = 0;
  for (int x = 1; x <= N; x++) {
    local.member_start[x] = count;
    for (size_t s = 0; s < pool_size; s++)
      if (set_has(&pool[s], x)) local.members[count++] = (int)s;
  }
  local.member_start[N + 1] = count;
  local.unhit_count = 0;
  for (int x = 0; x <= N; x++) {
    local.gain[x] = 0;
    local.critical[x] = 0;
    local.age[x] = 0;
    local.in_hit[x] = 0;
  }
  for (size_t s = 0; s < pool_size; s++) {
    local.hit_count[s] = 0;
    local.set_weight[s] = 1;
    local_mark_unhit((int)s);
    for (int j = local.item_start[s]; j < local.item_start[s + 1]; j++) local.gain[local.items[j]]++;
  }
  int size = 0;
  while (local.unhit_count > 0) {
    int best = 0;
    for (int x = 1; x <= N; x++)
      if (!local.in_hit[x] && local.gain[x] > local.gain[best]) best = x;
    local_add(best);
    size++;
  }
  while (size > budget) {
    int worst = 0;
    long worst_value = -1;
    for (int x = 1; x <= N; x++)
      if (local.in_hit[x] && (worst_value < 0 || local.critical[x] < worst_value)) {
        worst = x;
        worst_value = local.critical[x];
      }
    local_remove(worst);
    size--;
  }
  int last_added = 0;
  for (long step = 1; step <= steps && local.unhit_count > 0; step++) {
    int out = 0;
    long out_value = -1;
    for (int x = 1; x <= N; x++)
      if (local.in_hit[x] && x != last_added &&
          (out_value < 0 || local.critical[x] < out_value || (local.critical[x] == out_value && local.age[x] < local.age[out]))) {
        out = x;
        out_value = local.critical[x];
      }
    if (out == 0) break;
    local_remove(out);
    local.age[out] = step;
    int s = local.unhit[next_random() % (uint64_t)local.unhit_count];
    int in = 0;
    for (int j = local.item_start[s]; j < local.item_start[s + 1]; j++) {
      int y = local.items[j];
      if (y != out && (in == 0 || local.gain[y] > local.gain[in] || (local.gain[y] == local.gain[in] && local.age[y] < local.age[in])))
        in = y;
    }
    if (in == 0) in = out;
    local_add(in);
    local.age[in] = step;
    last_added = in;
    for (int k = 0; k < local.unhit_count; k++) {
      int u = local.unhit[k];
      local.set_weight[u]++;
      for (int j = local.item_start[u]; j < local.item_start[u + 1]; j++) local.gain[local.items[j]]++;
    }
  }
  if (local.unhit_count > 0) return 0;
  for (size_t s = 0; s < pool_size; s++) {
    int touched = 0;
    for (int x = 1; x <= N; x++)
      if (local.in_hit[x] && set_has(&pool[s], x)) touched = 1;
    if (!touched) {
      fprintf(stderr, "local search returned a set that misses a relation\n");
      exit(6);
    }
  }
  in_a[0] = 0;
  for (int x = 1; x <= N; x++) in_a[x] = !local.in_hit[x];
  return 1;
}

static void load_pool(const char *path) {
  FILE *in = fopen(path, "r");
  if (!in) return;
  static char line[1 << 16];
  while (fgets(line, sizeof line, in)) {
    Set s;
    memset(&s, 0, sizeof s);
    char *p = line, *end;
    int max_element = 0, count = 0;
    for (;;) {
      long x = strtol(p, &end, 10);
      if (end == p) break;
      p = end;
      if (x < 1 || x > MAXN) {
        fprintf(stderr, "bad pool entry\n");
        exit(2);
      }
      set_add(&s, (int)x);
      if (x > max_element) max_element = (int)x;
      count++;
    }
    if (count == 0 || max_element > N) continue;
    if (!verify_relation(&s)) {
      fprintf(stderr, "pool line is not a relation: %s", line);
      exit(2);
    }
    pool_insert(&s);
  }
  fclose(in);
}

static void save_pool(const char *path) {
  char temporary[2048];
  snprintf(temporary, sizeof temporary, "%s.tmp", path);
  FILE *out = fopen(temporary, "w");
  for (size_t i = 0; i < pool_size; i++) {
    int first = 1;
    for (int x = 1; x <= N; x++)
      if (set_has(&pool[i], x)) {
        fprintf(out, first ? "%d" : " %d", x);
        first = 0;
      }
    fprintf(out, "\n");
  }
  fclose(out);
  rename(temporary, path);
}

static double seconds_since(const struct timespec *start) {
  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  return (double)(now.tv_sec - start->tv_sec) + 1e-9 * (double)(now.tv_nsec - start->tv_nsec);
}

static void init_search_storage(void) {
  for (int lv = 0; lv < MAX_LEVELS; lv++)
    for (int i = 0; i <= MAX_GROUP; i++) mpz_init(bound[lv][i]);
  for (int lv = 0; lv <= MAX_LEVELS; lv++) mpz_init(rest[lv]);
  mpz_init(scratch);
}

static int check_mode(const char *witness_path) {
  FILE *in = fopen(witness_path, "r");
  if (!in) return 2;
  int in_a[MAXN + 1] = {0};
  int x, size = 0;
  while (fscanf(in, "%d", &x) == 1) {
    if (x < 1 || x > N) return 2;
    if (!in_a[x]) size++;
    in_a[x] = 1;
  }
  fclose(in);
  size_t found = find_relations(in_a, 1, 1);
  printf("CHECK N=%d size %d relations %s nodes %ld\n", N, size, found ? "FOUND" : "NONE", search.nodes);
  if (found) {
    printf("RELATION");
    for (int y = 1; y <= N; y++)
      if (set_has(&found_relations[0], y)) printf(" %d", y);
    printf("\n");
  }
  return 0;
}

static void print_model(const int *in_a) {
  int first = 1, size = 0;
  printf("WITNESS N=%d K=%d A=[", N, K);
  for (int x = 1; x <= N; x++)
    if (in_a[x]) {
      printf(first ? "%d" : ", %d", x);
      first = 0;
      size++;
    }
  printf("] size %d\n", size);
}

int main(int argc, char **argv) {
  if (argc >= 5 && strcmp(argv[1], "oracle") == 0) {
    N = atoi(argv[2]);
    K = atoi(argv[3]);
    if (N < 2 || N > MAXN || K < 1 || K > N) return 1;
    const char *threads_env = getenv("ORACLE_THREADS");
    if (threads_env) oracle_threads = atoi(threads_env);
    if (oracle_threads < 1 || oracle_threads > 256) oracle_threads = 1;
    setup_arithmetic();
    init_search_storage();
    hash_rebuild();
    load_pool(argv[4]);
    int in_a[MAXN + 1];
    struct timespec begin;
    clock_gettime(CLOCK_MONOTONIC, &begin);
    int found = oracle_solve(K, in_a);
    printf("ORACLE N=%d K=%d pool %zu nodes %lld seconds %.2f verdict %s\n", N, K, pool_size, oracle_nodes, seconds_since(&begin),
           found ? "FOUND" : "NONE");
    return 0;
  }
  if (argc >= 4 && strcmp(argv[1], "check") == 0) {
    N = atoi(argv[2]);
    if (N < 2 || N > MAXN) return 1;
    setup_arithmetic();
    init_search_storage();
    return check_mode(argv[3]);
  }
  if (argc < 6) {
    fprintf(stderr, "usage: %s N K pool_in pool_out work_prefix [per_a total_limit proof]\n", argv[0]);
    fprintf(stderr, "       %s check N witness_file\n", argv[0]);
    return 1;
  }
  N = atoi(argv[1]);
  K = atoi(argv[2]);
  const char *pool_in = argv[3], *pool_out = argv[4], *prefix = argv[5];
  int per_a = argc > 6 ? atoi(argv[6]) : 6;
  size_t total_limit = argc > 7 ? (size_t)atol(argv[7]) : 2000;
  int want_proof = argc > 8 ? atoi(argv[8]) : 1;
  const char *solver_env = getenv("SAT_SOLVER");
  if (solver_env) solver = solver_env;
  const char *oracle_env = getenv("ORACLE");
  int use_sat = oracle_env && strcmp(oracle_env, "sat") == 0;
  const char *local_env = getenv("LOCAL_STEPS");
  long local_steps = local_env ? atol(local_env) : 200000;
  const char *threads_env = getenv("ORACLE_THREADS");
  if (threads_env) oracle_threads = atoi(threads_env);
  if (oracle_threads < 1 || oracle_threads > 256) oracle_threads = 1;
  long local_successes = 0;
  if (N < 2 || N > MAXN || K < 1 || K > N) return 1;
  setup_arithmetic();
  init_search_storage();
  hash_rebuild();
  load_pool(pool_in);
  size_t loaded = pool_size;
  char cnf[2048], model[2048], proof[2048];
  snprintf(cnf, sizeof cnf, "%s.cnf", prefix);
  snprintf(model, sizeof model, "%s.model", prefix);
  snprintf(proof, sizeof proof, "%s.drat", prefix);
  int in_a[MAXN + 1];
  long iterations = 0;
  double search_seconds = 0, solve_seconds = 0;
  struct timespec start;
  clock_gettime(CLOCK_MONOTONIC, &start);
  for (;;) {
    iterations++;
    if (use_sat) write_cnf(cnf, K);
    struct timespec phase;
    clock_gettime(CLOCK_MONOTONIC, &phase);
    int satisfiable;
    if (use_sat)
      satisfiable = solve_cnf(cnf, model, NULL, in_a);
    else if (local_steps > 0 && local_search(K, in_a, local_steps)) {
      satisfiable = 1;
      local_successes++;
    } else
      satisfiable = oracle_solve(K, in_a);
    solve_seconds += seconds_since(&phase);
    if (!satisfiable) {
      save_pool(pool_out);
      if (!use_sat && want_proof) write_cnf(cnf, K);
      if (want_proof >= 2) {
        int again[MAXN + 1];
        if (solve_cnf(cnf, model, proof, again)) {
          fprintf(stderr, "solver disagrees with itself\n");
          return 4;
        }
      }
      printf("DONE N=%d K=%d iterations %ld pool %zu loaded %zu oracle_nodes %lld local %ld search %.1fs solve %.1fs total %.1fs verdict NONE\n",
             N, K, iterations, pool_size, loaded, oracle_nodes, local_successes, search_seconds, solve_seconds, seconds_since(&start));
      return 0;
    }
    clock_gettime(CLOCK_MONOTONIC, &phase);
    size_t found = find_relations(in_a, per_a, total_limit);
    search_seconds += seconds_since(&phase);
    if (found == 0) {
      save_pool(pool_out);
      print_model(in_a);
      printf("DONE N=%d K=%d iterations %ld pool %zu loaded %zu oracle_nodes %lld local %ld search %.1fs solve %.1fs total %.1fs verdict FOUND\n",
             N, K, iterations, pool_size, loaded, oracle_nodes, local_successes, search_seconds, solve_seconds, seconds_since(&start));
      return 0;
    }
    size_t added = 0;
    for (size_t i = 0; i < found; i++) {
      if (!verify_relation(&found_relations[i])) {
        fprintf(stderr, "search produced a non-relation\n");
        return 3;
      }
      added += (size_t)pool_insert(&found_relations[i]);
    }
    if (added == 0) {
      fprintf(stderr, "no new relation although the model is not free\n");
      return 3;
    }
    if (iterations % 25 == 0) {
      fprintf(stderr, "N=%d K=%d iteration %ld pool %zu search %.1fs solve %.1fs\n", N, K, iterations, pool_size,
              search_seconds, solve_seconds);
      save_pool(pool_out);
    }
  }
}
