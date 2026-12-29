import random
import sys

sys.path.insert(0, sys.argv[2])
from check_witnesses import first_violation


def load(path):
    rows = {}
    with open(path) as handle:
        for line in handle:
            fields = [int(t) for t in line.split()]
            if not fields:
                continue
            n, f = fields[0], fields[1]
            rows[n] = (f, [(fields[2 + 2 * i], fields[3 + 2 * i]) for i in range(f)])
    return rows


def is_valid(points, n, claimed):
    return len(points) == claimed and len(set(points)) == claimed and first_violation(points, n) is None


def main():
    rows = load(sys.argv[1])
    rng = random.Random(352)
    total_far = total_dup = total_moves = rejected_moves = 0
    for n in sorted(rows):
        f, points = rows[n]
        if f < 2:
            continue
        far = list(points)
        far[0] = (points[0][0] + 2 * n, points[0][1])
        assert not is_valid(far, n, f), n
        total_far += 1
        dup = list(points)
        dup[1] = dup[0]
        assert not is_valid(dup, n, f), n
        total_dup += 1
        assert not is_valid(points[:-1], n, f), n
        local_rejected = 0
        for _ in range(12):
            index = rng.randrange(f)
            dx, dy = rng.choice([(1, 0), (-1, 0), (0, 1), (0, -1)])
            moved = list(points)
            moved[index] = (points[index][0] + dx, points[index][1] + dy)
            if moved[index] in points:
                continue
            total_moves += 1
            if not is_valid(moved, n, f):
                rejected_moves += 1
                local_rejected += 1
        print(f"N={n} far-point rejected, duplicate rejected, short list rejected, unit moves rejected {local_rejected}", flush=True)
    print(f"far={total_far} dup={total_dup} unit_moves={total_moves} rejected_unit_moves={rejected_moves}")


if __name__ == "__main__":
    main()
