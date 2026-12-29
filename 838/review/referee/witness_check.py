import sys
from itertools import combinations
from fractions import Fraction


def read_points(path):
    with open(path) as handle:
        return [tuple(int(v) for v in line.split()) for line in handle if line.strip()]


def orient(p, q, r):
    return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])


def in_triangle(d, a, b, c):
    s1 = orient(a, b, d)
    s2 = orient(b, c, d)
    s3 = orient(c, a, d)
    return (s1 > 0 and s2 > 0 and s3 > 0) or (s1 < 0 and s2 < 0 and s3 < 0)


def convex_by_triangles(subset):
    for d in subset:
        others = [p for p in subset if p != d]
        for a, b, c in combinations(others, 3):
            if in_triangle(d, a, b, c):
                return False
    return True


def hull_size(subset):
    pts = sorted(subset)
    if len(pts) <= 2:
        return len(pts)
    lower = []
    for p in pts:
        while len(lower) >= 2 and orient(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    upper = []
    for p in reversed(pts):
        while len(upper) >= 2 and orient(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return len(lower) + len(upper) - 2


def main():
    pts = read_points(sys.argv[1])
    n = len(pts)
    assert len(set(pts)) == n
    collinear = [t for t in combinations(range(n), 3) if orient(pts[t[0]], pts[t[1]], pts[t[2]]) == 0]
    min_abs = min(abs(orient(pts[a], pts[b], pts[c])) for a, b, c in combinations(range(n), 3))
    by_size_tri = [0] * (n + 1)
    by_size_hull = [0] * (n + 1)
    for mask in range(1 << n):
        subset = [pts[i] for i in range(n) if mask >> i & 1]
        k = len(subset)
        if hull_size(subset) == k:
            by_size_hull[k] += 1
        if k <= 3 or convex_by_triangles(subset):
            by_size_tri[k] += 1
    print("n", n, "collinear_triples", len(collinear), "min_abs_det", min_abs)
    print("by_size_hull", by_size_hull, "total", sum(by_size_hull))
    print("by_size_tri ", by_size_tri, "total", sum(by_size_tri))
    w = sum(by_size_tri[4:9])
    print("sum_c4..c8", w, "sum_c4..", sum(by_size_tri[4:]))


main()
