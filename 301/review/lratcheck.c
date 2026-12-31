#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

typedef struct {
    int n;
    int *lits;
} Clause;

static Clause *db;
static size_t dbcap;
static int nvars;
static signed char *val;
static int *trail;
static int ntrail;

static void ensure(size_t id) {
    if (id < dbcap) return;
    size_t nc = dbcap ? dbcap : 1024;
    while (nc <= id) nc *= 2;
    db = realloc(db, nc * sizeof(Clause));
    memset(db + dbcap, 0, (nc - dbcap) * sizeof(Clause));
    for (size_t i = dbcap; i < nc; i++) db[i].n = -1;
    dbcap = nc;
}

static inline int litval(int l) {
    int v = val[abs(l)];
    return l > 0 ? v : -v;
}

static inline void assign_true(int l) {
    val[abs(l)] = l > 0 ? 1 : -1;
    trail[ntrail++] = abs(l);
}

static void undo(void) {
    while (ntrail) val[trail[--ntrail]] = 0;
}

static int getc_skip(FILE *f) {
    int c;
    while ((c = getc(f)) != EOF && isspace(c));
    return c;
}

static int read_int(FILE *f, long long *out, int *isd) {
    int c = getc_skip(f);
    if (c == EOF) return 0;
    if (c == 'd') { *isd = 1; return 1; }
    int sign = 1;
    if (c == '-') { sign = -1; c = getc(f); }
    if (!isdigit(c)) { fprintf(stderr, "parse error char %c\n", c); exit(2); }
    long long v = 0;
    while (isdigit(c)) { v = v * 10 + (c - '0'); c = getc(f); }
    *out = sign * v;
    *isd = 0;
    return 1;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: lratcheck cnf lrat\n"); return 1; }
    FILE *fc = fopen(argv[1], "r");
    if (!fc) { perror("cnf"); return 1; }
    char buf[256];
    int c;
    long long ncl = 0;
    while ((c = getc_skip(fc)) == 'c') { while ((c = getc(fc)) != '\n' && c != EOF); }
    if (c != 'p') { fprintf(stderr, "no header\n"); return 2; }
    if (fscanf(fc, "%255s %d %lld", buf, &nvars, &ncl) != 3 || strcmp(buf, "cnf")) { fprintf(stderr, "bad header\n"); return 2; }
    val = calloc(nvars + 1, 1);
    trail = malloc(sizeof(int) * (nvars + 1));
    ensure(ncl + 1);
    int *tmp = malloc(sizeof(int) * (nvars + 2));
    int *tmp2 = NULL;
    size_t tmp2cap = 0;
    for (long long id = 1; id <= ncl; id++) {
        int n = 0;
        long long x;
        int isd;
        for (;;) {
            if (!read_int(fc, &x, &isd) || isd) { fprintf(stderr, "cnf truncated\n"); return 2; }
            if (x == 0) break;
            if (llabs(x) > nvars) { fprintf(stderr, "cnf var out of range\n"); return 2; }
            if (n > nvars) { fprintf(stderr, "clause too long\n"); return 2; }
            tmp[n++] = (int)x;
        }
        db[id].n = n;
        db[id].lits = malloc(sizeof(int) * (n ? n : 1));
        memcpy(db[id].lits, tmp, sizeof(int) * n);
    }
    fclose(fc);
    FILE *fp = fopen(argv[2], "r");
    if (!fp) { perror("lrat"); return 1; }
    long long added = 0, deleted = 0, hintsused = 0;
    long long lastid = ncl;
    int empty_ok = 0;
    long long x;
    int isd;
    while (read_int(fp, &x, &isd)) {
        if (isd) { fprintf(stderr, "unexpected d\n"); return 2; }
        long long id = x;
        long long y;
        int d2;
        if (!read_int(fp, &y, &d2)) { fprintf(stderr, "truncated\n"); return 2; }
        if (d2) {
            for (;;) {
                long long z;
                int d3;
                if (!read_int(fp, &z, &d3) || d3) { fprintf(stderr, "bad delete\n"); return 2; }
                if (z == 0) break;
                if (z < 1 || (size_t)z >= dbcap || db[z].n < 0) { fprintf(stderr, "delete of missing clause %lld\n", z); return 2; }
                free(db[z].lits);
                db[z].lits = NULL;
                db[z].n = -1;
                deleted++;
            }
            continue;
        }
        if (id <= lastid) { fprintf(stderr, "non-increasing id %lld\n", id); return 2; }
        lastid = id;
        int n = 0;
        long long l = y;
        while (l != 0) {
            if (llabs(l) > nvars) { fprintf(stderr, "lit out of range\n"); return 2; }
            if (n > nvars) { fprintf(stderr, "lemma too long\n"); return 2; }
            tmp[n++] = (int)l;
            int d3;
            if (!read_int(fp, &l, &d3) || d3) { fprintf(stderr, "bad lemma\n"); return 2; }
        }
        int taut = 0;
        for (int i = 0; i < n; i++) {
            int v = litval(tmp[i]);
            if (v > 0) { taut = 1; break; }
            if (v == 0) assign_true(-tmp[i]);
        }
        int conflict = taut;
        size_t nh = 0;
        for (;;) {
            long long h;
            int d3;
            if (!read_int(fp, &h, &d3) || d3) { fprintf(stderr, "bad hints\n"); return 2; }
            if (h == 0) break;
            if (nh >= tmp2cap) { tmp2cap = tmp2cap ? 2 * tmp2cap : 1024; tmp2 = realloc(tmp2, tmp2cap * sizeof(int)); }
            if (h < 0) { fprintf(stderr, "RAT hint not supported at %lld\n", id); return 3; }
            nh++;
            if (conflict) continue;
            if ((size_t)h >= dbcap || db[h].n < 0) { fprintf(stderr, "hint to missing clause %lld at %lld\n", h, id); return 3; }
            Clause *C = &db[h];
            int unassigned = 0, ulit = 0, sat = 0;
            for (int i = 0; i < C->n; i++) {
                int v = litval(C->lits[i]);
                if (v > 0) { sat = 1; break; }
                if (v == 0) { unassigned++; ulit = C->lits[i]; }
            }
            hintsused++;
            if (sat) { fprintf(stderr, "hint satisfied at %lld\n", id); return 3; }
            if (unassigned == 0) { conflict = 1; continue; }
            if (unassigned > 1) { fprintf(stderr, "hint not unit at %lld\n", id); return 3; }
            assign_true(ulit);
        }
        undo();
        if (!conflict) { fprintf(stderr, "no conflict for lemma %lld\n", id); return 3; }
        ensure(id);
        db[id].n = n;
        db[id].lits = malloc(sizeof(int) * (n ? n : 1));
        memcpy(db[id].lits, tmp, sizeof(int) * n);
        added++;
        if (n == 0) { empty_ok = 1; break; }
    }
    fclose(fp);
    printf("lemmas %lld deletions %lld hint-steps %lld\n", added, deleted, hintsused);
    if (empty_ok) { printf("VERIFIED UNSAT\n"); return 0; }
    printf("NOT VERIFIED (no empty clause)\n");
    return 1;
}
