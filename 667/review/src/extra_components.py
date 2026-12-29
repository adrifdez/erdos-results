import sys
sys.path.insert(0, sys.argv[1])
from g6 import decode, encode


def lcf(n, pattern, reps):
    adj = [set() for _ in range(n)]
    for i in range(n):
        j = (i + 1) % n
        adj[i].add(j); adj[j].add(i)
    seq = pattern * reps
    for i in range(n):
        j = (i + seq[i]) % n
        adj[i].add(j); adj[j].add(i)
    return encode(n, adj)


def petersen():
    adj = [set() for _ in range(10)]
    for i in range(5):
        for a, b in ((i, (i + 1) % 5), (i, i + 5), (i + 5, (i + 2) % 5 + 5)):
            adj[a].add(b); adj[b].add(a)
    return encode(10, adj)


out = set()
out.add(petersen())
out.add(lcf(14, [5, -5], 7))
out.add(lcf(24, [12, 7, -7], 8))
for l in open(sys.argv[2]):
    w = l.split()[5]
    n, adj = decode(w)
    H = [set(range(n)) - adj[i] - {i} for i in range(n)]
    seen = set()
    for s in range(n):
        if s in seen:
            continue
        comp = [s]; seen.add(s); st = [s]
        while st:
            u = st.pop()
            for v in H[u]:
                if v not in seen:
                    seen.add(v); comp.append(v); st.append(v)
        if len(comp) > 8:
            idx = {v: i for i, v in enumerate(comp)}
            a = [set(idx[x] for x in H[v] if x in idx) for v in comp]
            out.add(encode(len(comp), a))
for g in sorted(out):
    print(g)
