#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include "nautymin.h"

#define MAXV 64
typedef uint64_t mask;
#define BIT(i) (((mask)1) << (i))

static inline int pc(mask x) { return __builtin_popcountll(x); }
static inline int lowbit(mask x) { return __builtin_ctzll(x); }
static inline int highbit(mask x) { return 63 - __builtin_clzll(x); }
static inline mask above(int w) { return w >= 63 ? 0 : (~(mask)0) << (w + 1); }
static inline mask fullmask(int n) { return n >= 64 ? ~(mask)0 : BIT(n) - 1; }
static inline int imin(int a, int b) { return a < b ? a : b; }

static const char *stop_path;

static void raise_stop(void)
{
    if (!stop_path) return;
    FILE *f = fopen(stop_path, "w");
    if (f) fclose(f);
}

static void die(const char *msg)
{
    fprintf(stderr, "error: %s\n", msg);
    raise_stop();
    exit(2);
}

static void *xrealloc(void *p, size_t sz)
{
    void *r = realloc(p, sz);
    if (!r) die("out of memory");
    return r;
}

static int parse_g6(const char *line, mask *a)
{
    const unsigned char *s = (const unsigned char *)line;
    int n;
    if (s[0] < 63 || s[0] > 126) return -1;
    if (s[0] == 126) {
        if (s[1] < 63 || s[1] > 125 || s[2] < 63 || s[2] > 126 || s[3] < 63 || s[3] > 126) return -1;
        n = ((s[1] - 63) << 12) | ((s[2] - 63) << 6) | (s[3] - 63);
        s += 4;
    } else {
        n = s[0] - 63;
        s += 1;
    }
    if (n > MAXV) return -1;
    for (int i = 0; i < n; i++) a[i] = 0;
    int k = 0;
    for (int j = 1; j < n; j++)
        for (int i = 0; i < j; i++, k++) {
            int c = s[k / 6];
            if (c < 63 || c > 126) return -1;
            if (((c - 63) >> (5 - k % 6)) & 1) {
                a[i] |= BIT(j);
                a[j] |= BIT(i);
            }
        }
    int used = (k + 5) / 6;
    if (s[used] != '\n' && s[used] != '\0' && s[used] != '\r') return -1;
    return n;
}

static void format_g6(const mask *a, int n, char *out)
{
    char *o = out;
    if (n <= 62) {
        *o++ = (char)(n + 63);
    } else {
        *o++ = 126;
        *o++ = (char)(((n >> 12) & 63) + 63);
        *o++ = (char)(((n >> 6) & 63) + 63);
        *o++ = (char)((n & 63) + 63);
    }
    int k = 0, acc = 0;
    for (int j = 1; j < n; j++)
        for (int i = 0; i < j; i++) {
            acc = (acc << 1) | (int)((a[i] >> j) & 1);
            if (++k == 6) {
                *o++ = (char)(acc + 63);
                k = 0;
                acc = 0;
            }
        }
    if (k > 0) *o++ = (char)((acc << (6 - k)) + 63);
    *o++ = '\n';
    *o = 0;
}

typedef union {
    optionblk o;
    char pad[1024];
} optbuf;

typedef union {
    statsblk s;
    char pad[1024];
} statbuf;

static long long st_nauty;

static void nauty_call(const mask *a, int n, int *lab, int *ptn, int defaultptn, int getcanon,
                       int *orbits, mask *canon, double *gs1, int *gs2)
{
    graph g[MAXV], h[MAXV];
    optbuf ob;
    statbuf sb;
    memset(&ob, 0, sizeof ob);
    memset(&sb, 0, sizeof sb);
    ob.o.getcanon = getcanon;
    ob.o.defaultptn = defaultptn;
    ob.o.linelength = 78;
    ob.o.tc_level = 100;
    ob.o.mininvarlevel = 0;
    ob.o.maxinvarlevel = 1;
    ob.o.dispatch = &dispatch_graph;
    for (int i = 0; i < n; i++) {
        setword row = 0;
        for (mask x = a[i]; x; x &= x - 1) row |= ((setword)1) << (63 - lowbit(x));
        g[i] = row;
    }
    densenauty(g, lab, ptn, orbits, &ob.o, &sb.s, 1, n, h);
    st_nauty++;
    if (sb.s.errstatus) die("nauty error status");
    if (canon)
        for (int i = 0; i < n; i++) {
            mask r = 0;
            for (setword x = h[i]; x; x &= x - 1) r |= BIT(63 - __builtin_ctzl(x));
            canon[i] = r;
        }
    if (gs1) *gs1 = sb.s.grpsize1;
    if (gs2) *gs2 = sb.s.grpsize2;
}

static void canonical_form(const mask *a, int n, mask *can)
{
    int lab[MAXV], ptn[MAXV], orbits[MAXV];
    nauty_call(a, n, lab, ptn, 1, 1, orbits, can, NULL, NULL);
}

static mask find_clique(const mask *a, mask cand, int k)
{
    if (k <= 0) die("clique size");
    if (pc(cand) < k) return 0;
    if (k == 1) return cand & (~cand + 1);
    if (k == 2) {
        for (mask c = cand; c; c &= c - 1) {
            int v = lowbit(c);
            mask nb = a[v] & cand;
            if (nb) return BIT(v) | (nb & (~nb + 1));
        }
        return 0;
    }
    int order[MAXV], colour[MAXV], cnt = 0, col = 0;
    mask uncol = cand;
    while (uncol) {
        col++;
        mask avail = uncol;
        while (avail) {
            int v = lowbit(avail);
            avail &= ~a[v];
            avail &= ~BIT(v);
            uncol &= ~BIT(v);
            order[cnt] = v;
            colour[cnt] = col;
            cnt++;
        }
    }
    if (col < k) return 0;
    for (int i = cnt - 1; i >= 0; i--) {
        if (colour[i] < k) return 0;
        int v = order[i];
        mask r = find_clique(a, cand & a[v], k - 1);
        if (r) return r | BIT(v);
        cand &= ~BIT(v);
    }
    return 0;
}

typedef struct {
    mask set;
    int val;
} cons;

static cons *clist;
static long ccount, ccap, climit = 50000000;
static const mask *sadj;
static int stheta;

static void cpush(mask s, int v)
{
    if (ccount >= climit) die("constraint list limit exceeded");
    if (ccount == ccap) {
        ccap = ccap ? 2 * ccap : 4096;
        clist = xrealloc(clist, (size_t)ccap * sizeof *clist);
    }
    clist[ccount].set = s;
    clist[ccount].val = v;
    ccount++;
}

static void sparse_rec(mask t, int et, int r, mask cand)
{
    if (r == 0) {
        cpush(t, et);
        return;
    }
    mask filt = 0;
    int gval[MAXV];
    for (mask c = cand; c; c &= c - 1) {
        int w = lowbit(c);
        int g = pc(sadj[w] & t);
        if (et + g <= stheta) {
            filt |= BIT(w);
            gval[w] = g;
        }
    }
    if (pc(filt) < r) return;
    if (r == 1) {
        for (mask c = filt; c; c &= c - 1) {
            int w = lowbit(c);
            cpush(t | BIT(w), et + gval[w]);
        }
        return;
    }
    int hist[2 * MAXV + 2 * MAXV];
    int offset = r - 1, top = 2 * pc(t) + r;
    memset(hist, 0, (size_t)(top + 1) * sizeof(int));
    for (mask c = filt; c; c &= c - 1) {
        int w = lowbit(c);
        int f = pc(filt & ~sadj[w]) - 1;
        if (f > r - 1) f = r - 1;
        hist[2 * gval[w] - f + offset]++;
    }
    int smallest = 0, left = r;
    for (int key = 0; left > 0; key++) {
        int take = hist[key] < left ? hist[key] : left;
        smallest += take * (key - offset);
        left -= take;
    }
    if (2 * et + r * (r - 1) + smallest > 2 * stheta) return;
    for (mask c = filt; c; c &= c - 1) {
        int w = lowbit(c);
        mask rest = filt & above(w);
        if (pc(rest) < r - 1) break;
        sparse_rec(t | BIT(w), et + gval[w], r - 1, rest);
    }
}

static void list_sparse_sets(const mask *a, int n, int k, int theta)
{
    ccount = 0;
    if (theta < 0 || k > n) return;
    sadj = a;
    stheta = theta;
    if (k == 0) {
        cpush(0, 0);
        return;
    }
    sparse_rec(0, 0, k, fullmask(n));
}

static int P, Q, M, MODE, ALLMODE, PARANOID;
static int n0;
static mask adj[MAXV];
static int degG[MAXV], degF[MAXV];
static int haskm;
static mask full0;
static FILE *outf;
static long long st_parents, st_nodes, st_valid, st_accepted, st_dup;
static long long max_output;
static int parent_nontrivial;

static int *ubuf;
static long ubufcap;
static int *vstart, *vlist;
static long vlistcap;

static mask *hpool;
static long hcount, hpoolcap;
static long *hslot;
static long hcap;
static long *hused;
static long husedcount, husedcap;

static uint64_t hash_graph(const mask *g, int n)
{
    uint64_t h = 1469598103934665603ULL;
    for (int i = 0; i < n; i++) {
        h ^= g[i];
        h *= 1099511628211ULL;
        h ^= h >> 29;
    }
    return h;
}

static void hash_reset(void)
{
    for (long i = 0; i < husedcount; i++) hslot[hused[i]] = -1;
    husedcount = 0;
    hcount = 0;
}

static void hash_grow(int n);

static int hash_insert(const mask *g, int n)
{
    if (hcap == 0 || 2 * (hcount + 1) > hcap) hash_grow(n);
    uint64_t h = hash_graph(g, n);
    long i = (long)(h & (uint64_t)(hcap - 1));
    while (hslot[i] >= 0) {
        if (memcmp(hpool + hslot[i] * MAXV, g, (size_t)n * sizeof(mask)) == 0) return 0;
        i = (i + 1) & (hcap - 1);
    }
    if (hcount == hpoolcap) {
        hpoolcap = hpoolcap ? 2 * hpoolcap : 1024;
        hpool = xrealloc(hpool, (size_t)hpoolcap * MAXV * sizeof(mask));
    }
    memcpy(hpool + hcount * MAXV, g, (size_t)n * sizeof(mask));
    hslot[i] = hcount++;
    if (husedcount == husedcap) {
        husedcap = husedcap ? 2 * husedcap : 1024;
        hused = xrealloc(hused, (size_t)husedcap * sizeof(long));
    }
    hused[husedcount++] = i;
    return 1;
}

static void hash_grow(int n)
{
    long newcap = hcap ? 2 * hcap : 4096;
    long *newslot = xrealloc(NULL, (size_t)newcap * sizeof(long));
    for (long i = 0; i < newcap; i++) newslot[i] = -1;
    free(hslot);
    hslot = newslot;
    hcap = newcap;
    long count = hcount;
    husedcount = 0;
    if (husedcap < newcap) {
        husedcap = newcap;
        hused = xrealloc(hused, (size_t)husedcap * sizeof(long));
    }
    for (long e = 0; e < count; e++) {
        uint64_t h = hash_graph(hpool + e * MAXV, n);
        long i = (long)(h & (uint64_t)(hcap - 1));
        while (hslot[i] >= 0) i = (i + 1) & (hcap - 1);
        hslot[i] = e;
        hused[husedcount++] = i;
    }
}

static int dense_from_scratch(const mask *a, int n, int p, int q)
{
    if (n < p) return 1;
    int idx[MAXV];
    for (int i = 0; i < p; i++) idx[i] = i;
    for (;;) {
        int e = 0;
        mask s = 0;
        for (int i = 0; i < p; i++) s |= BIT(idx[i]);
        for (int i = 0; i < p; i++) e += pc(a[idx[i]] & s);
        if (e / 2 < q) return 0;
        int i = p - 1;
        while (i >= 0 && idx[i] == n - p + i) i--;
        if (i < 0) break;
        idx[i]++;
        for (int j = i + 1; j < p; j++) idx[j] = idx[j - 1] + 1;
    }
    return 1;
}

static int clique_free_from_scratch(const mask *a, int n, int k)
{
    if (n < k) return 1;
    int idx[MAXV];
    for (int i = 0; i < k; i++) idx[i] = i;
    for (;;) {
        int ok = 1;
        for (int i = 0; i < k && ok; i++)
            for (int j = i + 1; j < k; j++)
                if (!((a[idx[i]] >> idx[j]) & 1)) {
                    ok = 0;
                    break;
                }
        if (ok) return 0;
        int i = k - 1;
        while (i >= 0 && idx[i] == n - k + i) i--;
        if (i < 0) break;
        idx[i]++;
        for (int j = i + 1; j < k; j++) idx[j] = idx[j - 1] + 1;
    }
    return 1;
}

static int accept_child(const mask *cadj, int n)
{
    int v = n - 1, deg[MAXV];
    for (int x = 0; x < n; x++) deg[x] = pc(cadj[x]);
    int t = deg[v];
    mask mset = 0;
    for (int x = 0; x < n; x++) {
        if (MODE == 's' ? deg[x] < t : deg[x] > t) return 0;
        if (deg[x] == t) mset |= BIT(x);
    }
    if (pc(mset) == 1) return 1;
    long sig[MAXV];
    for (mask c = mset; c; c &= c - 1) {
        int x = lowbit(c);
        long s = 0;
        for (mask y = cadj[x]; y; y &= y - 1) s += deg[lowbit(y)];
        sig[x] = s;
    }
    mask m2 = 0;
    for (mask c = mset; c; c &= c - 1) {
        int x = lowbit(c);
        if (sig[x] > sig[v]) return 0;
        if (sig[x] == sig[v]) m2 |= BIT(x);
    }
    if (pc(m2) == 1) return 1;
    int lab[MAXV], ptn[MAXV], orbits[MAXV], k = 0;
    for (mask c = m2; c; c &= c - 1) lab[k++] = lowbit(c);
    int first = k;
    for (mask c = fullmask(n) & ~m2; c; c &= c - 1) lab[k++] = lowbit(c);
    for (int i = 0; i < n; i++) ptn[i] = 1;
    ptn[first - 1] = 0;
    ptn[n - 1] = 0;
    nauty_call(cadj, n, lab, ptn, 0, 1, orbits, NULL, NULL, NULL);
    return orbits[lab[0]] == orbits[v];
}

static void emit(const mask *cadj, int n)
{
    mask can[MAXV];
    canonical_form(cadj, n, can);
    if (parent_nontrivial && !hash_insert(can, n)) {
        st_dup++;
        return;
    }
    char buf[512];
    format_g6(can, n, buf);
    fputs(buf, outf);
    st_accepted++;
    if (max_output > 0 && st_accepted > max_output) {
        fprintf(stderr, "output limit %lld exceeded\n", max_output);
        raise_stop();
        exit(3);
    }
}

static void try_child(mask s)
{
    int n = n0 + 1;
    mask cadj[MAXV];
    for (int x = 0; x < n0; x++) cadj[x] = adj[x] | (((s >> x) & 1) ? BIT(n0) : 0);
    cadj[n0] = s;
    st_valid++;
    if (PARANOID && (!dense_from_scratch(cadj, n, P, Q) || !clique_free_from_scratch(cadj, n, M + 1)))
        die("generated child fails the definition");
    if (!ALLMODE && !accept_child(cadj, n)) return;
    emit(cadj, n);
}

static int leafdeg_ok(mask chosen, int size, const int *deg)
{
    if (ALLMODE) return 1;
    for (mask c = full0 & ~chosen; c; c &= c - 1)
        if (deg[lowbit(c)] < size) return 0;
    return 1;
}

static void extend_s(mask s, mask freeset, int size, int cap)
{
    for (mask c = freeset; c; c &= c - 1) {
        if (size + 1 > cap) return;
        int y = lowbit(c);
        int newcap = cap;
        if (!ALLMODE) {
            newcap = imin(cap, degG[y] + 1);
            if (size + 1 > newcap) continue;
        }
        if (haskm && find_clique(adj, s & adj[y], M - 1)) continue;
        mask s2 = s | BIT(y);
        st_nodes++;
        if (leafdeg_ok(s2, size + 1, degG)) try_child(s2);
        extend_s(s2, freeset & above(y), size + 1, newcap);
    }
}

static void search_s(mask s, mask excl, int size, int cap, int *u, long nu)
{
    st_nodes++;
    mask freeset = full0 & ~s & ~excl;
    if (nu == 0) {
        if (leafdeg_ok(s, size, degG)) try_child(s);
        extend_s(s, freeset, size, cap);
        return;
    }
    int room = cap - size;
    long best = 0;
    int bestslack = 1 << 20, bestavail = 1 << 20, bestneed = 0;
    for (long i = 0; i < nu; i++) {
        const cons *c = &clist[u[i]];
        int need = c->val - pc(s & c->set);
        if (need > room) return;
        int avail = pc(c->set & freeset);
        if (avail < need) return;
        int slack = avail - need;
        if (slack < bestslack || (slack == bestslack && avail < bestavail)) {
            best = i;
            bestslack = slack;
            bestavail = avail;
            bestneed = need;
        }
    }
    mask options = clist[u[best]].set & freeset;
    int *nxt = u + nu;
    mask excl2 = excl;
    for (mask c = options; c; c &= c - 1) {
        int y = lowbit(c);
        if (pc(c) < bestneed) break;
        int newcap = cap, ok = 1;
        if (!ALLMODE) {
            newcap = imin(cap, degG[y] + 1);
            if (size + 1 > newcap) ok = 0;
        }
        if (ok && haskm && find_clique(adj, s & adj[y], M - 1)) ok = 0;
        if (ok) {
            mask s2 = s | BIT(y);
            long nv = 0;
            for (long i = 0; i < nu; i++) {
                const cons *cc = &clist[u[i]];
                if (pc(s2 & cc->set) < cc->val) nxt[nv++] = u[i];
            }
            search_s(s2, excl2, size + 1, newcap, nxt, nv);
        }
        excl2 |= BIT(y);
    }
}

static int dens_ok_a(mask a2, int y)
{
    for (int i = vstart[y]; i < vstart[y + 1]; i++) {
        const cons *c = &clist[vlist[i]];
        if (pc(a2 & c->set) > c->val) return 0;
    }
    return 1;
}

static void extend_a(mask a, mask freeset, int size, int cap)
{
    for (mask c = freeset; c; c &= c - 1) {
        if (size + 1 > cap) return;
        int y = lowbit(c);
        int newcap = cap;
        if (!ALLMODE) {
            newcap = imin(cap, degF[y] + 1);
            if (size + 1 > newcap) continue;
        }
        if (!dens_ok_a(a | BIT(y), y)) continue;
        mask a2 = a | BIT(y);
        st_nodes++;
        if (leafdeg_ok(a2, size + 1, degF)) try_child(full0 & ~a2);
        extend_a(a2, freeset & above(y), size + 1, newcap);
    }
}

static void search_a(mask a, mask excl, int size, int cap, int cliqueok)
{
    st_nodes++;
    mask freeset = full0 & ~a & ~excl;
    if (!cliqueok) {
        if (excl && find_clique(adj, excl, M)) return;
        mask witness = find_clique(adj, full0 & ~a, M);
        if (witness) {
            if (size >= cap) return;
            mask options = witness & freeset;
            mask excl2 = excl;
            for (mask c = options; c; c &= c - 1) {
                int y = lowbit(c);
                int newcap = cap, ok = 1;
                if (!ALLMODE) {
                    newcap = imin(cap, degF[y] + 1);
                    if (size + 1 > newcap) ok = 0;
                }
                if (ok && !dens_ok_a(a | BIT(y), y)) ok = 0;
                if (ok) search_a(a | BIT(y), excl2, size + 1, newcap, 0);
                excl2 |= BIT(y);
            }
            return;
        }
    }
    if (leafdeg_ok(a, size, degF)) try_child(full0 & ~a);
    extend_a(a, freeset, size, cap);
}

static void run_s(void)
{
    int cap = n0;
    if (!ALLMODE)
        for (int x = 0; x < n0; x++) cap = imin(cap, degG[x] + 1);
    list_sparse_sets(adj, n0, P - 1, Q - 1);
    for (long i = 0; i < ccount; i++) clist[i].val = Q - clist[i].val;
    long need = ccount * (long)(cap + 2) + 1;
    if (need > ubufcap) {
        ubufcap = need;
        ubuf = xrealloc(ubuf, (size_t)ubufcap * sizeof(int));
    }
    for (long i = 0; i < ccount; i++) ubuf[i] = (int)i;
    search_s(0, 0, 0, cap, ubuf, ccount);
}

static void run_a(void)
{
    int cap = n0;
    if (!ALLMODE)
        for (int x = 0; x < n0; x++) cap = imin(cap, degF[x] + 1);
    list_sparse_sets(adj, n0, P - 1, Q - P + cap);
    for (long i = 0; i < ccount; i++) {
        clist[i].val = clist[i].val + P - 1 - Q;
        if (clist[i].val < 0) return;
    }
    vstart = xrealloc(vstart, (size_t)(n0 + 1) * sizeof(int));
    for (int x = 0; x <= n0; x++) vstart[x] = 0;
    for (long i = 0; i < ccount; i++)
        for (mask c = clist[i].set; c; c &= c - 1) vstart[lowbit(c) + 1]++;
    for (int x = 0; x < n0; x++) vstart[x + 1] += vstart[x];
    long total = vstart[n0];
    if (total + 1 > vlistcap) {
        vlistcap = total + 1;
        vlist = xrealloc(vlist, (size_t)vlistcap * sizeof(int));
    }
    int fill[MAXV];
    for (int x = 0; x < n0; x++) fill[x] = vstart[x];
    for (long i = 0; i < ccount; i++)
        for (mask c = clist[i].set; c; c &= c - 1) vlist[fill[lowbit(c)]++] = (int)i;
    search_a(0, 0, 0, cap, !haskm);
}

static void process_parent(void)
{
    st_parents++;
    full0 = fullmask(n0);
    for (int x = 0; x < n0; x++) {
        degG[x] = pc(adj[x]);
        degF[x] = n0 - 1 - degG[x];
    }
    parent_nontrivial = 0;
    if (!ALLMODE) {
        int lab[MAXV], ptn[MAXV], orbits[MAXV], g2;
        double g1;
        nauty_call(adj, n0, lab, ptn, 1, 0, orbits, NULL, &g1, &g2);
        parent_nontrivial = g1 > 1.5 || g2 > 0;
        hash_reset();
    }
    haskm = find_clique(adj, full0, M) != 0;
    if (MODE == 's')
        run_s();
    else
        run_a();
}

static FILE *open_or_die(const char *path, const char *how)
{
    if (strcmp(path, "-") == 0) return strcmp(how, "r") == 0 ? stdin : stdout;
    FILE *f = fopen(path, how);
    if (!f) {
        fprintf(stderr, "error: cannot open %s\n", path);
        exit(2);
    }
    return f;
}

static void close_or_die(FILE *f)
{
    if (f == stdin) return;
    if (ferror(f) || (f == stdout ? fflush(f) : fclose(f)) != 0) die("write or close failed");
}

static int read_graph_line(FILE *f, char *line, int cap, mask *a)
{
    if (!fgets(line, cap, f)) return -2;
    int n = parse_g6(line, a);
    if (n < 0) die("bad graph6 line");
    return n;
}

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + 1e-9 * t.tv_nsec;
}

static int cmd_extend(int argc, char **argv)
{
    if (argc < 10) die("usage: extend p q m mode infile outfile res mod [paranoid] [max_output] [stopfile]");
    P = atoi(argv[2]);
    Q = atoi(argv[3]);
    M = atoi(argv[4]);
    char mc = argv[5][0];
    ALLMODE = isupper((unsigned char)mc) != 0;
    MODE = tolower((unsigned char)mc);
    if (MODE != 's' && MODE != 'a') die("mode must be s, a, S or A");
    if (P < 2 || M < 2) die("need p >= 2 and m >= 2");
    long res = atol(argv[8]), mod = atol(argv[9]);
    if (mod < 1 || res < 0 || res >= mod) die("bad res/mod");
    PARANOID = argc > 10 && atoi(argv[10]) != 0;
    max_output = argc > 11 ? atoll(argv[11]) : 0;
    stop_path = argc > 12 ? argv[12] : NULL;
    FILE *in = open_or_die(argv[6], "r");
    outf = open_or_die(argv[7], "w");
    char line[1024];
    long idx = 0;
    double t0 = now();
    for (;;) {
        int n = read_graph_line(in, line, sizeof line, adj);
        if (n == -2) break;
        if (idx++ % mod != res) continue;
        if (stop_path && (st_parents & 255) == 0 && access(stop_path, F_OK) == 0) {
            fprintf(stderr, "stopped by another worker\n");
            exit(4);
        }
        if (n >= MAXV) die("parent has 64 vertices; cannot extend");
        n0 = n;
        process_parent();
    }
    close_or_die(in);
    close_or_die(outf);
    fprintf(stderr, "parents %lld nodes %lld valid %lld output %lld dup %lld nauty %lld time %.2f\n",
            st_parents, st_nodes, st_valid, st_accepted, st_dup, st_nauty, now() - t0);
    return 0;
}

static int cmd_canon(int argc, char **argv)
{
    if (argc < 4) die("usage: canon infile outfile");
    FILE *in = open_or_die(argv[2], "r");
    FILE *out = open_or_die(argv[3], "w");
    char line[1024], buf[512];
    mask a[MAXV], can[MAXV];
    int n;
    while ((n = read_graph_line(in, line, sizeof line, a)) != -2) {
        canonical_form(a, n, can);
        format_g6(can, n, buf);
        fputs(buf, out);
    }
    close_or_die(in);
    close_or_die(out);
    return 0;
}

static void print_u128(unsigned __int128 x)
{
    char buf[64];
    int k = 0;
    if (x == 0) buf[k++] = '0';
    while (x > 0) {
        buf[k++] = (char)('0' + (int)(x % 10));
        x /= 10;
    }
    while (k > 0) putchar(buf[--k]);
}

static int cmd_autsum(int argc, char **argv)
{
    if (argc < 3) die("usage: autsum infile");
    FILE *in = open_or_die(argv[2], "r");
    char line[1024];
    mask a[MAXV];
    int n, lab[MAXV], ptn[MAXV], orbits[MAXV], g2;
    double g1;
    long count = 0;
    unsigned __int128 total = 0;
    while ((n = read_graph_line(in, line, sizeof line, a)) != -2) {
        if (n > 30) die("autsum supports n <= 30");
        nauty_call(a, n, lab, ptn, 1, 0, orbits, NULL, &g1, &g2);
        if (g2 != 0) die("group too large for autsum");
        unsigned __int128 fact = 1;
        for (int i = 2; i <= n; i++) fact *= (unsigned __int128)i;
        unsigned long long aut = (unsigned long long)(g1 + 0.5);
        if (aut == 0 || fact % aut != 0) die("group size does not divide n!");
        total += fact / aut;
        count++;
    }
    close_or_die(in);
    printf("%ld ", count);
    print_u128(total);
    putchar('\n');
    return 0;
}

static int cmd_choose(int argc, char **argv)
{
    if (argc < 3) die("usage: choose infile");
    FILE *in = open_or_die(argv[2], "r");
    char line[1024];
    mask a[MAXV];
    int n;
    double sg = 0, sf = 0;
    long count = 0;
    while ((n = read_graph_line(in, line, sizeof line, a)) != -2) {
        int dg = n, df = n;
        for (int x = 0; x < n; x++) {
            dg = imin(dg, pc(a[x]));
            df = imin(df, n - 1 - pc(a[x]));
        }
        sg += dg;
        sf += df;
        count++;
    }
    close_or_die(in);
    printf("%c %.3f %.3f %ld\n", sg <= sf ? 's' : 'a', count ? sg / count : 0.0, count ? sf / count : 0.0,
           count);
    return 0;
}

static int cmd_verify(int argc, char **argv)
{
    if (argc < 6) die("usage: verify p q m infile");
    int p = atoi(argv[2]), q = atoi(argv[3]), m = atoi(argv[4]);
    FILE *in = open_or_die(argv[5], "r");
    char line[1024];
    mask a[MAXV];
    int n;
    long count = 0, bad = 0;
    while ((n = read_graph_line(in, line, sizeof line, a)) != -2) {
        count++;
        if (!dense_from_scratch(a, n, p, q) || !clique_free_from_scratch(a, n, m + 1)) bad++;
    }
    close_or_die(in);
    printf("%ld graphs, %ld fail\n", count, bad);
    return bad ? 1 : 0;
}

static int cmd_listcount(int argc, char **argv)
{
    if (argc < 5) die("usage: listcount k theta infile");
    int k = atoi(argv[2]), theta = atoi(argv[3]);
    FILE *in = open_or_die(argv[4], "r");
    char line[1024];
    mask a[MAXV];
    int n;
    while ((n = read_graph_line(in, line, sizeof line, a)) != -2) {
        list_sparse_sets(a, n, k, theta);
        long brute = 0;
        if (k <= n) {
            int idx[MAXV];
            for (int i = 0; i < k; i++) idx[i] = i;
            for (;;) {
                mask s = 0;
                int e = 0;
                for (int i = 0; i < k; i++) s |= BIT(idx[i]);
                for (int i = 0; i < k; i++) e += pc(a[idx[i]] & s);
                if (e / 2 <= theta) brute++;
                int i = k - 1;
                while (i >= 0 && idx[i] == n - k + i) i--;
                if (i < 0) break;
                idx[i]++;
                for (int j = i + 1; j < k; j++) idx[j] = idx[j - 1] + 1;
            }
        }
        for (long i = 0; i < ccount; i++) {
            int e = 0;
            for (mask c = clist[i].set; c; c &= c - 1) e += pc(a[lowbit(c)] & clist[i].set);
            if (pc(clist[i].set) != k || e / 2 != clist[i].val || e / 2 > theta) die("listed set is wrong");
            for (long j = 0; j < i; j++)
                if (clist[j].set == clist[i].set) die("listed set repeated");
        }
        printf("%ld %ld %s\n", ccount, brute, ccount == brute ? "ok" : "MISMATCH");
        if (ccount != brute) return 1;
    }
    close_or_die(in);
    return 0;
}

static int cmd_clique(int argc, char **argv)
{
    if (argc < 4) die("usage: clique k infile");
    int k = atoi(argv[2]);
    FILE *in = open_or_die(argv[3], "r");
    char line[1024];
    mask a[MAXV];
    int n;
    long bad = 0, count = 0;
    while ((n = read_graph_line(in, line, sizeof line, a)) != -2) {
        mask w = find_clique(a, fullmask(n), k);
        int fast = w != 0;
        if (fast) {
            if (pc(w) != k) die("witness has wrong size");
            for (mask c = w; c; c &= c - 1)
                if ((a[lowbit(c)] & w) != (w & ~BIT(lowbit(c)))) die("witness is not a clique");
        }
        int slow = !clique_free_from_scratch(a, n, k);
        if (fast != slow) bad++;
        count++;
    }
    close_or_die(in);
    printf("%ld graphs, %ld disagree\n", count, bad);
    return bad ? 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) die("usage: gen667 extend|canon|autsum|choose|verify|listcount|clique ...");
    if (strcmp(argv[1], "extend") == 0) return cmd_extend(argc, argv);
    if (strcmp(argv[1], "canon") == 0) return cmd_canon(argc, argv);
    if (strcmp(argv[1], "autsum") == 0) return cmd_autsum(argc, argv);
    if (strcmp(argv[1], "choose") == 0) return cmd_choose(argc, argv);
    if (strcmp(argv[1], "verify") == 0) return cmd_verify(argc, argv);
    if (strcmp(argv[1], "listcount") == 0) return cmd_listcount(argc, argv);
    if (strcmp(argv[1], "clique") == 0) return cmd_clique(argc, argv);
    die("unknown command");
    return 2;
}
