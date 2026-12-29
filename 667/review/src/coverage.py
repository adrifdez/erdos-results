import sys
import re
import glob
import os

base = sys.argv[1]
claims = []
for l in open(os.path.join(base, 'data/claims.txt')):
    r = l.split()
    claims.append(tuple(int(x) for x in r[:5]))

lev = {}
peak = {}
for f in glob.glob(os.path.join(base, 'logs/levels_*.log')):
    txt = open(f).read()
    mm = re.search(r'RESULT p=(\d+) q=(\d+) m=(\d+) N=(\d+) count_at_N-1=(\d+)', txt)
    if mm:
        p, q, m, N, c = map(int, mm.groups())
        lev[(p, q, m)] = (N, c)
        pk = max(int(x) for x in re.findall(r'level \d+ classes (\d+)', txt))
        peak[(p, q, m)] = max(peak.get((p, q, m), 0), pk)


def thm(p, q, m, N):
    t = p * (p - 1) // 2 - q
    return (m == 2 and N == p and p * p // 4 < q) or (t == p - 2 and m >= 3)


def ranges(ms):
    ms = sorted(ms)
    out = []
    for m in ms:
        if out and out[-1][1] == m - 1:
            out[-1][1] = m
        else:
            out.append([m, m])
    return ', '.join(str(a) if a == b else '%d–%d' % (a, b) for a, b in out) or '—'


groups = {}
for p, q, m, N, c in claims:
    groups.setdefault((p, q), []).append((m, N, c))
print('| p | q | claimed m | reproduced by method L (largest level) | covered by Theorem 0/1 | not reproduced |')
print('|---|---|---|---|---|---|')
for (p, q), rows in sorted(groups.items()):
    ms = [m for m, N, c in rows]
    L = [m for m, N, c in rows if lev.get((p, q, m)) == (N, c)]
    T = [m for m, N, c in rows if thm(p, q, m, N)]
    nr = [m for m in ms if m not in L and m not in T]
    pk = max([peak[(p, q, m)] for m in L] or [0])
    print('| %d | %d | %s | %s%s | %s | %s |' % (p, q, ranges(ms), ranges(L), ' (%d)' % pk if L else '', ranges(T), ranges(nr)))
