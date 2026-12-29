import sys
from itertools import combinations
from math import comb

def orient(p, q, r):
    return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])

def inside(d, a, b, c):
    s = orient(a, b, c)
    return all((orient(*t) > 0) == (s > 0) for t in ((a, b, d), (b, c, d), (c, a, d)))

def convex_by_hull(subset):
    pts = sorted(subset)
    if len(pts) <= 3:
        return True
    lower, upper = [], []
    for p in pts:
        while len(lower) >= 2 and orient(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(pts):
        while len(upper) >= 2 and orient(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return len(lower) + len(upper) - 2 == len(pts)

pts = [tuple(map(int, l.split())) for l in open(sys.argv[1]) if l.strip()]
n = len(pts)
print("points", n, "distinct", len(set(pts)))
collinear = [t for t in combinations(range(n), 3) if orient(*(pts[i] for i in t)) == 0]
print("collinear triples", len(collinear))
bad4 = set()
for q in combinations(range(n), 4):
    for d in q:
        rest = [x for x in q if x != d]
        if inside(pts[d], *(pts[x] for x in rest)):
            bad4.add(q)
            break
print("c4 by triangle test", comb(n, 4) - len(bad4))
counts = [0] * (n + 1)
for mask in range(1 << n):
    sub = [pts[i] for i in range(n) if mask >> i & 1]
    if convex_by_hull(sub):
        counts[len(sub)] += 1
print("counts by size (hull method)", counts)
print("total", sum(counts))
