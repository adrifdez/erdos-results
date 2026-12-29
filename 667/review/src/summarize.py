import sys
import re
import glob
import os

base = sys.argv[1]
claims = []
for l in open(os.path.join(base, 'data/claims.txt')):
    r = l.split()
    claims.append(tuple(int(x) for x in r[:5]))

wit = {}
for l in open(os.path.join(base, 'logs/wcheck_brute.log')):
    r = l.split()
    key = tuple(int(x) for x in r[1:4])
    wit[key] = r[-1]

lev = {}
for f in glob.glob(os.path.join(base, 'logs/levels_*.log')):
    txt = open(f).read()
    mm = re.search(r'RESULT p=(\d+) q=(\d+) m=(\d+) N=(\d+) count_at_N-1=(\d+)', txt)
    if mm:
        p, q, m, N, c = map(int, mm.groups())
        lev.setdefault((p, q, m), set()).add((N, c))

sat = {}
for f in glob.glob(os.path.join(base, 'logs/sat_*.log')):
    txt = open(f).read()
    mm = re.search(r'cell p=(\d+) q=(\d+) m=(\d+) N=(\d+)', txt)
    if not mm:
        continue
    key = tuple(map(int, mm.groups()))
    unsat = 's UNSATISFIABLE' in txt
    ver = 's VERIFIED' in txt
    sat[key] = 'UNSAT+DRAT' if unsat and ver else ('UNSAT(no DRAT)' if unsat else 'open')

ctl = os.path.join(base, 'logs/sat_small_controls_2.log')
if os.path.exists(ctl):
    blocks = open(ctl).read().split('cell ')[1:]
    for b in blocks:
        key = tuple(int(x) for x in b.split()[:4])
        if 's UNSATISFIABLE' in b and 's VERIFIED' in b:
            sat[key] = 'UNSAT+DRAT'

circ = {}
for l in open(os.path.join(base, 'logs/circulants.log')):
    mm = re.search(r'circulant p=(\d+) q=(\d+) m=(\d+) n=(\d+) tested=(\d+) hits=(\d+)', l)
    if mm:
        p, q, m, n, tested, hits = map(int, mm.groups())
        circ[(p, q, m, n)] = hits

uni = {}
for f in glob.glob(os.path.join(base, 'logs/unions_*.log')):
    txt = open(f).read()
    mm = re.search(r'p=(\d+) t=(\d+) q=(\d+)', txt)
    if not mm:
        continue
    p, t, q = map(int, mm.groups())
    for a, b in re.findall(r'm=(\d+) best_union_order=(\d+)', txt):
        uni[(p, q, int(a))] = int(b)

sa = {}
if os.path.exists(os.path.join(base, 'logs/sa.log')):
    for l in open(os.path.join(base, 'logs/sa.log')):
        mm = re.search(r'sa p=(\d+) q=(\d+) m=(\d+) n=(\d+) iters=\d+ best_cost=(\d+)', l)
        if mm:
            p, q, m, n, b = map(int, mm.groups())
            k = (p, q, m, n)
            sa[k] = min(sa.get(k, 10 ** 9), b)


def theorem(p, q, m, N, c):
    t = p * (p - 1) // 2 - q
    if m == 2 and N == p and p * p // 4 < q:
        tf = {4: 7, 5: 14, 6: 38}[p - 1]
        return 'T0', (N, c) == (p, tf)
    if t == p - 2 and m >= 3:
        if p == 5:
            return 'T1', (N, c) == (2 * m + 1, m // 2 + 1)
        return 'T1', (N, c) == (2 * m + 2, 1)
    return '', None


rows = []
stats = dict(cells=0, wit=0, lev_agree=0, lev_dis=0, thm_agree=0, thm_dis=0, sat=0, circ=0, unions_ok=0, unions_bad=0, sa_found=0)
for p, q, m, N, c in claims:
    stats['cells'] += 1
    w = wit.get((p, q, m), '?')
    stats['wit'] += w == 'PASS'
    L = lev.get((p, q, m))
    if L:
        ok = (N, c) in L and len(L) == 1
        stats['lev_agree'] += ok
        stats['lev_dis'] += not ok
        ls = '%d/%d %s' % (*sorted(L)[0], 'agree' if ok else 'DISAGREE')
    else:
        ls = 'not reached'
    th, tok = theorem(p, q, m, N, c)
    if th:
        stats['thm_agree'] += bool(tok)
        stats['thm_dis'] += not tok
        th = th + (' agree' if tok else ' DISAGREE')
    s = sat.get((p, q, m, N), '')
    stats['sat'] += s == 'UNSAT+DRAT'
    ci = circ.get((p, q, m, N))
    ci_s = '' if ci is None else ('none' if ci == 0 else 'HIT')
    stats['circ'] += ci == 0
    u = uni.get((p, q, m))
    if u is not None:
        if u <= N - 1:
            stats['unions_ok'] += 1
        else:
            stats['unions_bad'] += 1
    us = '' if u is None else str(u)
    sv = sa.get((p, q, m, N))
    svs = '' if sv is None else str(sv)
    stats['sa_found'] += sv == 0
    rows.append('| %d | %d | %d | %d | %d | %s | %s | %s | %s | %s | %s | %s |' % (p, q, m, N, c, w, ls, th, s, ci_s, us, svs))

print('| p | q | m | N | count | witness | levelwise N/count | proof | SAT at N | circulants at N | best union order | SA min cost at N |')
print('|---|---|---|---|---|---|---|---|---|---|---|---|')
for r in rows:
    print(r)
print()
print(stats)
