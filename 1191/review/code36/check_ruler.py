import sys
from fractions import Fraction
from itertools import combinations


def main():
    value = Fraction(sys.argv[1])
    claimed_k = int(sys.argv[2])
    marks = [int(x) for x in sys.argv[3:]]
    n = len(marks) - 1
    ok = True
    if marks[0] != 0:
        print("FAIL b_0 != 0")
        ok = False
    if any(marks[i] >= marks[i + 1] for i in range(n)):
        print("FAIL not strictly increasing")
        ok = False
    diffs = [marks[j] - marks[i] for i, j in combinations(range(n + 1), 2)]
    if len(diffs) != len(set(diffs)):
        print("FAIL repeated difference")
        ok = False
    ratios = [Fraction(marks[k], k * k) for k in range(1, n + 1)]
    worst = max(ratios)
    argmax = [k for k in range(1, n + 1) if ratios[k - 1] == worst]
    print("marks", n + 1, "differences", len(diffs), "distinct", len(set(diffs)))
    print("max ratio", worst, float(worst), "attained at k =", argmax)
    if worst != value:
        print("FAIL max ratio differs from claim")
        ok = False
    if claimed_k not in argmax:
        print("FAIL claimed argmax wrong")
        ok = False
    print("PART_A", "PASS" if ok else "FAIL")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
