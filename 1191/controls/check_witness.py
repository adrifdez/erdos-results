import sys
from fractions import Fraction
from pathlib import Path

CLAIMED = {35: Fraction(1290, 961)}


def main(path):
    ok = True
    for line in Path(path).read_text().split("\n"):
        if not line.strip():
            continue
        n, *marks = map(int, line.split())
        differences = [b - a for i, a in enumerate(marks) for b in marks[i + 1:]]
        golomb = len(differences) == len(set(differences)) and all(d > 0 for d in differences)
        starts_at_zero = marks[0] == 0
        increasing = all(a < b for a, b in zip(marks, marks[1:]))
        value, where = max((Fraction(marks[k], k * k), k) for k in range(1, len(marks)))
        right = len(marks) == n + 1 and golomb and starts_at_zero and increasing and value == CLAIMED[n]
        ok = ok and right
        print(f"n={n} marks={len(marks)} differences={len(differences)} distinct={golomb} "
              f"max b_k/k^2={value} at k={where} claimed={CLAIMED[n]} {'PASS' if right else 'FAIL'}")
    return ok


if __name__ == "__main__":
    default = Path(__file__).resolve().parent.parent / "data" / "witness.txt"
    sys.exit(0 if main(sys.argv[1] if len(sys.argv) > 1 else default) else 1)
