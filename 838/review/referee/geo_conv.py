import sys
from itertools import combinations


def orient(p, q, r):
    return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])


def hull_size(pts):
    pts = sorted(pts)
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
    for line in open(sys.argv[1]):
        vals = [int(v) for v in line.split()]
        if not vals:
            continue
        n = vals[0]
        pts = [(vals[1 + 2 * i], vals[2 + 2 * i]) for i in range(n)]
        if any(orient(*t) == 0 for t in combinations(pts, 3)):
            print("collinear")
            continue
        cnt = [0] * (n + 1)
        for mask in range(1 << n):
            sub = [pts[i] for i in range(n) if mask >> i & 1]
            if hull_size(sub) == len(sub):
                cnt[len(sub)] += 1
        print("conv", sum(cnt), "c4..c8", cnt[4:9])


main()
