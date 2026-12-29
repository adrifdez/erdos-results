import sys
from itertools import product


def triple_ok(p, q, r, n):
    ux, uy = q[0] - p[0], q[1] - p[1]
    vx, vy = r[0] - p[0], r[1] - p[1]
    twice_area = abs(ux * vy - uy * vx)
    d2 = max(ux * ux + uy * uy, vx * vx + vy * vy,
             (r[0] - q[0]) ** 2 + (r[1] - q[1]) ** 2)
    return (twice_area - 2 * n) ** 2 > 4 * d2


def first_violation(points, n):
    for p, q, r in product(points, repeat=3):
        if not triple_ok(p, q, r, n):
            return (p, q, r)
    return None


def min_margin(points, n):
    best = None
    for i, p in enumerate(points):
        for j in range(i, len(points)):
            q = points[j]
            for k in range(j, len(points)):
                r = points[k]
                ux, uy = q[0] - p[0], q[1] - p[1]
                vx, vy = r[0] - p[0], r[1] - p[1]
                twice_area = abs(ux * vy - uy * vx)
                d2 = max(ux * ux + uy * uy, vx * vx + vy * vy,
                         (r[0] - q[0]) ** 2 + (r[1] - q[1]) ** 2)
                margin = (twice_area - 2 * n) ** 2 - 4 * d2
                if best is None or margin < best:
                    best = margin
    return best


def check_line(line):
    fields = [int(t) for t in line.split()]
    n, claimed = fields[0], fields[1]
    coords = fields[2:]
    problems = []
    if len(coords) != 2 * claimed:
        problems.append(f"coordinate count {len(coords)} != 2*{claimed}")
    points = [(coords[2 * i], coords[2 * i + 1]) for i in range(len(coords) // 2)]
    if len(set(points)) != len(points):
        problems.append("repeated points")
    if len(set(points)) != claimed:
        problems.append(f"distinct points {len(set(points))} != {claimed}")
    violation = first_violation(points, n)
    if violation is not None:
        problems.append(f"violating triple {violation}")
    return n, claimed, points, problems


def main():
    path = sys.argv[1]
    claimed_values = {}
    all_ok = True
    with open(path) as handle:
        for line in handle:
            if not line.strip():
                continue
            n, claimed, points, problems = check_line(line)
            claimed_values[n] = claimed
            xs = [p[0] for p in points]
            ys = [p[1] for p in points]
            margin = min_margin(points, n) if not problems else None
            status = "OK" if not problems else "FAIL " + "; ".join(problems)
            print(f"N={n} size={claimed} bbox={max(xs)-min(xs)+1}x{max(ys)-min(ys)+1} "
                  f"min_margin={margin} {status}", flush=True)
            all_ok = all_ok and not problems
    print("ALL_OK" if all_ok else "SOME_FAIL")
    print("values", " ".join(str(claimed_values[k]) for k in sorted(claimed_values)))


if __name__ == "__main__":
    main()
