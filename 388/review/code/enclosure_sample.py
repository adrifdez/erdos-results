import sys
import random
from fractions import Fraction
from gmpy2 import mpz, isqrt
from runge import runge_data, poly_eval


def main():
    k = int(sys.argv[1])
    X1 = int(sys.argv[2])
    d = runge_data(k)
    q = [int(v) for v in d["q"]]
    A = d["A"]
    c, c1 = -int(d["tail"][0]), -int(d["tail"][1])
    rng = random.Random(52)
    xs = [X1, X1 + 2] + [rng.randrange(X1, 10 * X1) | 1 for _ in range(200)] + [10 ** 20 + 1, 10 ** 30 + 1, 10 ** 50 + 1]
    worst_lo = None
    worst_hi = None
    bad = 0
    for X in xs:
        w = mpz(X) * X
        s = 4 * int(w).bit_length() + 200
        F = mpz(poly_eval(A, w))
        Q = mpz(poly_eval(q, w))
        y_scaled = isqrt(F << (2 * s))
        lw_scaled_upper = (Q * (mpz(1) << s) - y_scaled) * w
        lw_scaled_lower = (Q * (mpz(1) << s) - y_scaled - 1) * w
        lo_ok = lw_scaled_lower > mpz(c) << s
        hi_ok = lw_scaled_upper < (mpz(c) << s) + ((2 * mpz(c1)) << s) // w
        ratio = Fraction(int(lw_scaled_lower - (mpz(c) << s)) * int(w), int(c1) << s)
        if not (lo_ok and hi_ok):
            bad += 1
        worst_lo = ratio if worst_lo is None else min(worst_lo, ratio)
        worst_hi = ratio if worst_hi is None else max(worst_hi, ratio)
    print("samples", len(xs), "violations", bad)
    print("min and max of (l(X)X^2-|c|)X^2/|c1| over samples: %.12f %.12f (window allows (0,2))" % (float(worst_lo), float(worst_hi)))


if __name__ == "__main__":
    main()
