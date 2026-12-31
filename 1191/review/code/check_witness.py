import sys
from fractions import Fraction
from itertools import combinations

def check(marks, claimed_value, claimed_k):
    n = len(marks) - 1
    ok = True
    if marks[0] != 0:
        print("FAIL b_0 != 0"); ok = False
    if any(marks[i] >= marks[i + 1] for i in range(n)):
        print("FAIL not strictly increasing"); ok = False
    diffs = [marks[j] - marks[i] for i, j in combinations(range(n + 1), 2)]
    if len(diffs) != len(set(diffs)):
        print("FAIL repeated difference"); ok = False
    ratios = [Fraction(marks[k], k * k) for k in range(1, n + 1)]
    worst = max(ratios)
    argmax = [k for k in range(1, n + 1) if ratios[k - 1] == worst]
    print("marks", n + 1, "differences", len(diffs), "distinct", len(set(diffs)))
    print("max ratio", worst, float(worst), "attained at k =", argmax)
    if worst != claimed_value:
        print("FAIL max ratio differs from claim"); ok = False
    if claimed_k not in argmax:
        print("FAIL claimed argmax wrong"); ok = False
    return ok

if __name__ == "__main__":
    witness = [0, 1, 4, 10, 15, 17, 38, 50, 58, 77, 122, 147, 183, 212, 242, 264, 327, 383, 427, 458, 482, 561, 649, 675, 717, 813, 845, 937, 1003, 1113, 1204, 1290, 1343, 1459, 1541, 1619]
    result = check(witness, Fraction(1290, 961), 31)
    print("PART_A", "PASS" if result else "FAIL")
    sys.exit(0 if result else 1)
