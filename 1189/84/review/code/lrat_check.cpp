#include <bits/stdc++.h>
using namespace std;

static vector<vector<int>> clauses;
static vector<char> alive;
static vector<signed char> val;

static void ensureId(long id) {
    if ((long)clauses.size() <= id) {
        clauses.resize(id + 1);
        alive.resize(id + 1, 0);
    }
}

static inline int litVal(int lit) {
    signed char v = val[abs(lit)];
    if (v == 0) return 0;
    return (lit > 0) == (v > 0) ? 1 : -1;
}

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: lrat_check cnf lrat\n"); return 2; }
    FILE* fc = fopen(argv[1], "r");
    if (!fc) return 2;
    int nv = 0;
    long nc = 0;
    char buf[256];
    long id = 0;
    int c;
    while ((c = fgetc(fc)) != EOF) {
        if (c == 'c') { while ((c = fgetc(fc)) != EOF && c != '\n') {} continue; }
        if (c == 'p') {
            if (fscanf(fc, "%255s %d %ld", buf, &nv, &nc) != 3) return 2;
            break;
        }
    }
    val.assign(nv + 1, 0);
    vector<int> cur;
    int lit;
    while (fscanf(fc, "%d", &lit) == 1) {
        if (lit == 0) {
            ++id;
            ensureId(id);
            clauses[id] = cur;
            alive[id] = 1;
            cur.clear();
        } else {
            if (abs(lit) > nv) { printf("RESULT FAIL literal out of range in cnf\n"); return 1; }
            cur.push_back(lit);
        }
    }
    fclose(fc);
    if (id != nc) { printf("RESULT FAIL clause count %ld != header %ld\n", id, nc); return 1; }
    long inputClauses = id;
    FILE* fp = fopen(argv[2], "r");
    if (!fp) return 2;
    long steps = 0, deletions = 0;
    bool emptyDerived = false;
    vector<int> assigned;
    while (true) {
        long sid;
        if (fscanf(fp, "%ld", &sid) != 1) break;
        int ch;
        do { ch = fgetc(fp); } while (ch == ' ');
        if (ch == 'd') {
            long did;
            while (fscanf(fp, "%ld", &did) == 1 && did != 0) {
                if (did <= 0 || did >= (long)alive.size() || !alive[did]) { printf("RESULT FAIL delete of unknown clause %ld\n", did); return 1; }
                alive[did] = 0;
                vector<int>().swap(clauses[did]);
                ++deletions;
            }
            continue;
        }
        ungetc(ch, fp);
        if (sid <= inputClauses) { printf("RESULT FAIL step id %ld reuses input id\n", sid); return 1; }
        vector<int> lits;
        while (fscanf(fp, "%d", &lit) == 1 && lit != 0) {
            if (abs(lit) > nv) { printf("RESULT FAIL literal out of range in proof\n"); return 1; }
            lits.push_back(lit);
        }
        vector<long> hints;
        long h;
        while (fscanf(fp, "%ld", &h) == 1 && h != 0) hints.push_back(h);
        assigned.clear();
        bool conflict = false, bad = false;
        for (int l : lits) {
            int v = litVal(-l);
            if (v == -1) { conflict = true; break; }
            if (v == 0) { val[abs(l)] = l > 0 ? -1 : 1; assigned.push_back(abs(l)); }
        }
        for (size_t k = 0; k < hints.size() && !conflict && !bad; ++k) {
            long hid = hints[k];
            if (hid <= 0 || hid >= (long)alive.size() || !alive[hid]) { bad = true; break; }
            int unassignedLit = 0, nUn = 0;
            bool sat = false;
            for (int l : clauses[hid]) {
                int v = litVal(l);
                if (v == 1) { sat = true; break; }
                if (v == 0) { ++nUn; unassignedLit = l; }
            }
            if (sat || nUn > 1) { bad = true; break; }
            if (nUn == 0) { conflict = true; break; }
            val[abs(unassignedLit)] = unassignedLit > 0 ? 1 : -1;
            assigned.push_back(abs(unassignedLit));
        }
        for (int v : assigned) val[v] = 0;
        if (bad || !conflict) { printf("RESULT FAIL step %ld not justified by its hints\n", sid); return 1; }
        ensureId(sid);
        if (alive[sid]) { printf("RESULT FAIL duplicate id %ld\n", sid); return 1; }
        clauses[sid] = lits;
        alive[sid] = 1;
        ++steps;
        if (lits.empty()) { emptyDerived = true; break; }
    }
    fclose(fp);
    printf("RESULT %s steps=%ld deletions=%ld inputs=%ld\n", emptyDerived ? "VERIFIED" : "FAIL no empty clause", steps, deletions, inputClauses);
    return emptyDerived ? 0 : 1;
}
