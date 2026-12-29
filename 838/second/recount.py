import sys
from itertools import combinations


def read_points(path):
    points = []
    with open(path) as handle:
        for line in handle:
            fields = line.split()
            if len(fields) >= 2:
                points.append((int(fields[0]), int(fields[1])))
    return points


def cross(o, a, b):
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])


def has_collinear_triple(points):
    return any(cross(a, b, c) == 0 for a, b, c in combinations(points, 3))


def hull_size(subset):
    ordered = sorted(subset)
    lower = []
    for p in ordered:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    upper = []
    for p in reversed(ordered):
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return len(lower) + len(upper) - 2


def count_by_size(points):
    n = len(points)
    counts = [0] * (n + 1)
    for size in range(n + 1):
        if size <= 3:
            counts[size] = len(list(combinations(range(n), size)))
            continue
        for subset in combinations(points, size):
            if hull_size(subset) == size:
                counts[size] += 1
    return counts


def main():
    if len(sys.argv) < 2:
        print("usage: recount.py POINTS_FILE [...]", file=sys.stderr)
        return 2
    status = 0
    for path in sys.argv[1:]:
        points = read_points(path)
        if len(set(points)) != len(points):
            print(f"{path}: rejected, repeated point")
            status = 1
            continue
        if has_collinear_triple(points):
            print(f"{path}: rejected, three collinear points")
            status = 1
            continue
        counts = count_by_size(points)
        print(f"{path}: n {len(points)} conv {sum(counts)} ck {' '.join(map(str, counts))}")
    return status


if __name__ == "__main__":
    sys.exit(main())
