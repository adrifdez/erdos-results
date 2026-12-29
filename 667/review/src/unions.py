import sys
import subprocess
from itertools import combinations
from functools import lru_cache

sys.path.insert(0, sys.argv[1])
from g6 import decode, encode

NEG = -10 ** 6


def profile(n, adj, p):
    best = [NEG] * (p + 1)
    best[0] = 0
    masks = [0] * n
    for i in range(n):
        for j in adj[i]:
            masks[i] |= 1 << j
    for S in range(1, 1 << n):
        k = bin(S).count('1')
        if k > p:
            continue
        e = 0
        T = S
        while T:
            v = (T & -T).bit_length() - 1
            T &= T - 1
            e += bin(masks[v] & S).count('1')
        e //= 2
        if e > best[k]:
            best[k] = e
    return tuple(best)


def alpha(n, adj):
    masks = [0] * n
    for i in range(n):
        for j in adj[i]:
            masks[i] |= 1 << j
    best = [0]

    def rec(cand, size):
        if cand == 0:
            best[0] = max(best[0], size)
            return
        if size + bin(cand).count('1') <= best[0]:
            return
        v = (cand & -cand).bit_length() - 1
        rec(cand & ~(1 << v) & ~masks[v], size + 1)
        rec(cand & ~(1 << v), size)
    rec((1 << n) - 1, 0)
    return best[0]


def conv(E, F, p):
    R = [NEG] * (p + 1)
    for i, a in enumerate(E):
        if a == NEG:
            continue
        for j, b in enumerate(F):
            if b == NEG or i + j > p:
                continue
            if a + b > R[i + j]:
                R[i + j] = a + b
    return tuple(R)


def library(p, t, kmax, extra):
    lib = []
    for k in range(1, kmax + 1):
        emax = (t * k * (k - 1)) // (p * (p - 1)) + 1 if k > p else min(t, k * (k - 1) // 2)
        out = subprocess.run(['nauty-geng', '-cq', str(k), '0:%d' % emax], capture_output=True, text=True).stdout.split()
        for g in out:
            n, adj = decode(g)
            prof = profile(n, adj, p)
            if max(x for x in prof) > t:
                continue
            lib.append((n, alpha(n, adj), prof, g))
    for g in extra:
        n, adj = decode(g)
        if max(profile_big(n, adj, p)) > t:
            continue
        lib.append((n, alpha(n, adj), profile_big(n, adj, p), g))
    return lib


def profile_big(n, adj, p):
    best = [NEG] * (p + 1)
    best[0] = 0
    masks = [0] * n
    for i in range(n):
        for j in adj[i]:
            masks[i] |= 1 << j

    def rec(start, k, S, e):
        if e > best[k]:
            best[k] = e
        if k == p:
            return
        for v in range(start, n):
            rec(v + 1, k + 1, S | (1 << v), e + bin(masks[v] & S).count('1'))
    rec(0, 0, 0, 0)
    return tuple(best)


def best_unions(p, t, m, lib):
    states = {0: {(0,) + (NEG,) * p: 0}}
    for a in range(1, m + 1):
        cur = {}
        for (n, al, prof, g) in lib:
            if al > a:
                continue
            for E, tot in states.get(a - al, {}).items():
                F = conv(E, prof, p)
                if F[p] > t:
                    continue
                if cur.get(F, -1) < tot + n:
                    cur[F] = tot + n
        items = sorted(cur.items(), key=lambda x: -x[1])
        kept = {}
        for F, tot in items:
            dom = False
            for G, tg in kept.items():
                if tg >= tot and all(x <= y for x, y in zip(G, F)):
                    dom = True
                    break
            if not dom:
                kept[F] = tot
        states[a] = kept
    res = {}
    run = 0
    for a in range(0, m + 1):
        if states.get(a):
            run = max(run, max(states[a].values()))
        res[a] = run
    return res


def main():
    p, t, mmax, kmax = map(int, sys.argv[2:6])
    extra = [l.strip() for l in open(sys.argv[6])] if len(sys.argv) > 6 else []
    lib = library(p, t, kmax, extra)
    res = best_unions(p, t, mmax, lib)
    print('p=%d t=%d q=%d library=%d kmax=%d extra=%d' % (p, t, p * (p - 1) // 2 - t, len(lib), kmax, len(extra)))
    for a in range(1, mmax + 1):
        print('m=%d best_union_order=%d' % (a, res[a]))


main()
