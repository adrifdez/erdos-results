import itertools
import sys


def cross(o, a, b):
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])


def strictly_inside(p, a, b, c):
    d1, d2, d3 = cross(a, b, p), cross(b, c, p), cross(c, a, p)
    return (d1 > 0 and d2 > 0 and d3 > 0) or (d1 < 0 and d2 < 0 and d3 < 0)


def convex_by_triangles(subset):
    for p in subset:
        others = [q for q in subset if q != p]
        if any(strictly_inside(p, *tri) for tri in itertools.combinations(others, 3)):
            return False
    return True


def convex_by_dependence(subset):
    for a, b, c, d in itertools.combinations(subset, 4):
        signs = [1 if cross(*t) > 0 else -1 for t in ((b, c, d), (a, c, d), (a, b, d), (a, b, c))]
        if signs[0] - signs[1] + signs[2] - signs[3] != 0:
            return False
    return True


def profile(points, convex):
    counts = []
    for k in range(len(points) + 1):
        counts.append(sum(1 for s in itertools.combinations(points, k) if convex(s)))
        if k >= 4 and counts[-1] == 0:
            break
    return counts


def main(path):
    points = [tuple(map(int, line.split())) for line in open(path) if line.strip()]
    if len(set(points)) != len(points):
        raise SystemExit("repeated point")
    if any(cross(a, b, c) == 0 for a, b, c in itertools.combinations(points, 3)):
        raise SystemExit("three collinear points")
    first = profile(points, convex_by_triangles)
    second = profile(points, convex_by_dependence)
    if first != second:
        raise SystemExit(f"methods disagree: {first} vs {second}")
    print(f"n={len(points)} counts={first} total={sum(first)} polygons={sum(first[3:])}")


if __name__ == "__main__":
    main(sys.argv[1])
