#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAXPOS 2100
#define MAXN 400
#define MAXK 200

static int N, M, strict_mode;
static long long P, Q;
static int L[MAXN + 1];
static int marks[MAXK];
static int k;
static int larger_of[MAXPOS + 1];
static int is_mark[MAXPOS + 1];
static long long nodes = 0, cores = 0;
static int print_cores = 0;
static int split_depth = -1;
static long long jobs = 1, job_id = 0, piece_counter = 0, owned_pieces = 0;
static int broken_mode = 0;

static int admissible(int x) {
    if (x < 0 || x > M || is_mark[x]) return 0;
    static int stamp[MAXPOS + 1];
    static int stamp_id = 0;
    stamp_id++;
    for (int i = 0; i < k; i++) {
        int y = marks[i];
        int e = x > y ? x - y : y - x;
        if (larger_of[e] >= 0) return 0;
        if (stamp[e] == stamp_id) return 0;
        stamp[e] = stamp_id;
        int big = x > y ? x : y;
        if (broken_mode != 3 && e <= N && big > L[e]) return 0;
    }
    return 1;
}

static void place(int x) {
    for (int i = 0; i < k; i++) {
        int y = marks[i];
        int e = x > y ? x - y : y - x;
        larger_of[e] = x > y ? x : y;
    }
    marks[k++] = x;
    is_mark[x] = 1;
}

static void unplace(void) {
    int x = marks[--k];
    is_mark[x] = 0;
    for (int i = 0; i < k; i++) {
        int y = marks[i];
        int e = x > y ? x - y : y - x;
        larger_of[e] = -1;
    }
}

static void emit_core(void) {
    cores++;
    if (!print_cores) return;
    int sorted[MAXK];
    for (int i = 0; i < k; i++) sorted[i] = marks[i];
    for (int i = 1; i < k; i++) {
        int v = sorted[i], j = i - 1;
        while (j >= 0 && sorted[j] > v) { sorted[j + 1] = sorted[j]; j--; }
        sorted[j + 1] = v;
    }
    printf("CORE");
    for (int i = 0; i < k; i++) printf(" %d", sorted[i]);
    printf("\n");
}

static void explore(int depth) {
    nodes++;
    if (depth == split_depth) {
        long long idx = piece_counter++;
        if (idx % jobs != job_id) return;
        owned_pieces++;
    }
    int d = 1;
    while (d <= N && larger_of[d] >= 0) d++;
    if (d > N) { emit_core(); return; }
    for (int a = 0; a + d <= L[d]; a++) {
        int b = a + d;
        if (is_mark[a] && is_mark[b]) continue;
        if (is_mark[a]) {
            if (admissible(b)) { place(b); explore(depth + 1); unplace(); }
        } else if (is_mark[b]) {
            if (admissible(a)) { place(a); explore(depth + 1); unplace(); }
        } else if (broken_mode != 4 && admissible(a)) {
            place(a);
            if (admissible(b)) { place(b); explore(depth + 1); unplace(); }
            unplace();
        }
    }
}

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: %s N P Q strict|nonstrict [-print]\n", argv[0]); return 1; }
    N = atoi(argv[1]);
    P = atoll(argv[2]);
    Q = atoll(argv[3]);
    strict_mode = strcmp(argv[4], "strict") == 0;
    for (int i = 5; i < argc; i++) {
        if (strcmp(argv[i], "-print") == 0) print_cores = 1;
        else if (strcmp(argv[i], "-split") == 0 && i + 3 < argc) {
            split_depth = atoi(argv[i + 1]);
            jobs = atoll(argv[i + 2]);
            job_id = atoll(argv[i + 3]);
            i += 3;
        } else if (strcmp(argv[i], "-broken") == 0 && i + 1 < argc) broken_mode = atoi(argv[++i]);
        else { fprintf(stderr, "bad arg %s\n", argv[i]); return 1; }
    }
    for (int d = 1; d <= N; d++) {
        long long pd = P * d;
        L[d] = (int)(strict_mode ? (pd + Q - 1) / Q - 2 : pd / Q - 1);
    }
    M = L[N];
    if (M > MAXPOS) return 1;
    for (int e = 0; e <= MAXPOS; e++) larger_of[e] = -1;
    clock_t c0 = clock();
    int impossible = 0;
    for (int d = 1; d <= N; d++) if (L[d] < d) impossible = 1;
    if (!impossible) {
        place(0);
        explore(0);
    }
    printf("RESULT2 N=%d R=%lld/%lld mode=%s job=%lld/%lld broken=%d cores=%lld nodes=%lld pieces_total=%lld pieces_owned=%lld cpu=%.2f\n", N, P, Q,
           strict_mode ? "strict" : "nonstrict", job_id, jobs, broken_mode, cores, nodes, piece_counter, owned_pieces,
           (double)(clock() - c0) / CLOCKS_PER_SEC);
    return 0;
}
