import itertools
import sys


def avoiding(points, n):
    for p, q, r in itertools.combinations_with_replacement(points, 3):
        twice_area = abs((q[0] - p[0]) * (r[1] - p[1]) - (r[0] - p[0]) * (q[1] - p[1]))
        diameter_squared = max(
            (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2,
            (p[0] - r[0]) ** 2 + (p[1] - r[1]) ** 2,
            (q[0] - r[0]) ** 2 + (q[1] - r[1]) ** 2,
        )
        if (twice_area - 2 * n) ** 2 <= 4 * diameter_squared:
            return False
    return True


def main(paths):
    failures = 0
    for path in paths:
        with open(path) as handle:
            for line in handle:
                fields = line.split()
                if not fields:
                    continue
                n, size = int(fields[0]), int(fields[1])
                points = [tuple(int(v) for v in field.split(",")) for field in fields[2:]]
                distinct = len(set(points)) == len(points)
                ok = distinct and len(points) == size and avoiding(points, n)
                print(f"{n} {size} {'ok' if ok else 'FAIL'}")
                failures += 0 if ok else 1
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
