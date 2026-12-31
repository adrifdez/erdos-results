from fractions import Fraction


def strict_limit(p, q, d):
    return (p * d + q - 1) // q - 2


def nonstrict_limit(p, q, d):
    return (p * d) // q - 1


def largest_h(predicate, d):
    h = -1
    while predicate(h + 1, d):
        h += 1
    return h


cases = [(72, 833, 65), (73, 881, 67), (74, 881, 67), (66, 403, 33), (67, 99, 8), (72, 99, 8), (60, 11, 1), (35, 86, 11), (50, 421, 47)]
bad = 0
for n, p, q in cases:
    r = Fraction(p, q)
    for d in range(1, n + 1):
        hs = largest_h(lambda h, e: Fraction(h + 1, e) < r, d)
        hn = largest_h(lambda h, e: Fraction(h + 1, e) <= r, d)
        if hs != strict_limit(p, q, d) or hn != nonstrict_limit(p, q, d):
            bad += 1
            print("mismatch", n, p, q, d, hs, strict_limit(p, q, d), hn, nonstrict_limit(p, q, d))
    print(f"N={n} R={p}/{q}: strict M={strict_limit(p, q, n)} nonstrict M={nonstrict_limit(p, q, n)}")
print("mismatches:", bad)
