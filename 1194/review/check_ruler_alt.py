import sys
from collections import Counter
from fractions import Fraction
from itertools import combinations


def score_alt(marks, n):
    pairs = [(b - a, b) for a, b in combinations(sorted(set(marks)), 2)]
    multiplicity = Counter(d for d, _ in pairs)
    if len(set(marks)) != len(marks) or min(marks) != 0:
        return None, "not a set containing 0 as least mark"
    if max(multiplicity.values()) > 1:
        return None, "not Golomb"
    larger = dict(pairs)
    if not all(d in larger for d in range(1, n + 1)):
        return None, "does not cover"
    return max(Fraction(larger[d] + 1, d) for d in range(1, n + 1)), "ok"


cases = [
    (72, "833/65", "0 2 8 9 13 29 32 47 57 69 83 100 133 199 240 350 408 443 485 531 593 645 704 767 832 904"),
    (73, "881/67", "0 6 7 9 26 37 41 51 59 64 80 129 141 177 201 296 358 424 470 510 557 626 682 750 813 880"),
    (74, "881/67", "0 6 7 9 26 37 41 51 59 64 80 129 141 177 201 296 358 424 470 510 557 626 682 750 813 880"),
    (66, "403/33", "0 1 4 11 17 19 39 44 53 65 94 124 182 219 242 266 298 329 374 425 620 677 739 805"),
    (71, "99/8", "0 2 8 9 13 29 32 47 57 69 83 100 135 197 230 276 341 383 446 487 545 595 654 727 791"),
]
for n, claimed, text in cases:
    marks = [int(x) for x in text.split()]
    value, status = score_alt(marks, n)
    print(n, claimed, status, value, "MATCH" if value == Fraction(claimed) else "MISMATCH")
