import sys
from itertools import combinations
from math import comb


def main():
    p, q, m, N = map(int, sys.argv[1:5])
    symbreak = len(sys.argv) > 5 and sys.argv[5] == 'sb'
    out = open(sys.argv[6] if len(sys.argv) > 6 else '/dev/stdout', 'w')
    var = {}
    nv = 0
    for i in range(N):
        for j in range(i + 1, N):
            nv += 1
            var[(i, j)] = nv
    clauses = []

    def x(i, j):
        return var[(i, j)] if i < j else var[(j, i)]

    for S in combinations(range(N), m + 1):
        clauses.append([-x(i, j) for i, j in combinations(S, 2)])

    npairs = comb(p, 2)
    t = npairs - q
    direct = comb(npairs, q - 1) <= 2 * npairs * max(t, 1)
    seen = set()
    for S in combinations(range(N), p):
        lits = [x(i, j) for i, j in combinations(S, 2)]
        if t < 0:
            clauses.append([])
            continue
        if direct:
            for F in combinations(lits, npairs - q + 1):
                key = F
                if key in seen:
                    continue
                seen.add(key)
                clauses.append(list(F))
        elif q < t:
            n = len(lits)
            r = [[0] * (q + 1) for _ in range(n)]
            for a in range(n):
                for b in range(1, q + 1):
                    nv += 1
                    r[a][b] = nv
            clauses.append([-r[0][1], lits[0]])
            for b in range(2, q + 1):
                clauses.append([-r[0][b]])
            for a in range(1, n):
                clauses.append([-r[a][1], r[a - 1][1], lits[a]])
                for b in range(2, q + 1):
                    clauses.append([-r[a][b], r[a - 1][b], lits[a]])
                    clauses.append([-r[a][b], r[a - 1][b], r[a - 1][b - 1]])
            clauses.append([r[n - 1][q]])
        else:
            neg = [-l for l in lits]
            k = t
            n = len(neg)
            s = [[0] * (k + 1) for _ in range(n)]
            for a in range(n - 1):
                for b in range(1, k + 1):
                    nv += 1
                    s[a][b] = nv
            clauses.append([-neg[0], s[0][1]])
            for b in range(2, k + 1):
                clauses.append([-s[0][b]])
            for a in range(1, n - 1):
                clauses.append([-neg[a], s[a][1]])
                clauses.append([-s[a - 1][1], s[a][1]])
                for b in range(2, k + 1):
                    clauses.append([-neg[a], -s[a - 1][b - 1], s[a][b]])
                    clauses.append([-s[a - 1][b], s[a][b]])
                clauses.append([-neg[a], -s[a - 1][k]])
            clauses.append([-neg[n - 1], -s[n - 2][k]])

    if symbreak:
        for i, j in combinations(range(m), 2):
            clauses.append([x(i, j)])
        for v in range(m, N - 1):
            w = v + 1
            prev_eq = None
            for c in range(m):
                a, b = x(v, c), x(w, c)
                if prev_eq is None:
                    clauses.append([a, -b])
                else:
                    clauses.append([-prev_eq, a, -b])
                if c < m - 1:
                    nv += 1
                    e = nv
                    if prev_eq is None:
                        clauses.append([-a, -b, e])
                        clauses.append([a, b, e])
                    else:
                        clauses.append([-prev_eq, -a, -b, e])
                        clauses.append([-prev_eq, a, b, e])
                    prev_eq = e
    out.write('p cnf %d %d\n' % (nv, len(clauses)))
    for c in clauses:
        out.write(' '.join(map(str, c)) + ' 0\n')
    out.close()


main()
