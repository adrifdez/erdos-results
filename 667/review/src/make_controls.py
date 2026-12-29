import sys
sys.path.insert(0, sys.argv[1])
from g6 import decode, encode

rows = [l.split() for l in open(sys.argv[2])]
for p, q, m, N, cnt, w in rows:
    p, q, m, N = int(p), int(q), int(m), int(N)
    n, adj = decode(w)
    if n >= 2:
        a = [set(x for x in s if x < n - 1) for s in adj[:n - 1]]
        print(p, q, m, N, cnt, encode(n - 1, a), "dropvertex")
    if n >= m + 1:
        a = [set(s) for s in adj]
        for i in range(m + 1):
            for j in range(m + 1):
                if i != j:
                    a[i].add(j)
        print(p, q, m, N, cnt, encode(n, a), "addclique")
    if n >= p:
        a = [set(s) for s in adj]
        for i in range(p):
            a[i] -= set(range(p))
        print(p, q, m, N, cnt, encode(n, a), "emptyPset")
    a = [set(s) for s in adj]
    a.append(set())
    print(p, q, m, N, cnt, encode(n + 1, a), "addisolated")
