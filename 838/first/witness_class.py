import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from witness_type import canonical_bits, convex_counts, sign_table


def read_points(path):
    with open(path) as handle:
        return [tuple(map(int, line.split())) for line in handle if line.strip()]


def main(points_path, classes_path):
    points = read_points(points_path)
    bits = canonical_bits(len(points), sign_table(points))
    counts = convex_counts(points)
    with open(classes_path) as handle:
        lines = [number for number, line in enumerate(handle, 1) if line.split() and line.split()[-1] == bits]
    print(f"n={len(points)} total={sum(counts)} class found at lines {lines} of {classes_path}")
    return 0 if lines else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], sys.argv[2]))
