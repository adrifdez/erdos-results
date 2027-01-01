import math
import os
import sys
from fractions import Fraction

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src"))

import runge


def main():
    k, x1, which = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
    data = runge.runge_data(k)
    X1 = 2 * x1 + k - 1
    M = data["D"] * abs(data["c"])
    eps = data["D"] * Fraction(2) * abs(data["c1"]) / (X1 * X1)
    E = runge.ceil_fraction(eps)
    if which == "top":
        L, U = runge.window_parameters(M, eps)
        ell0 = U // (X1 * X1)
        X0 = X1
    else:
        ell0 = int(which)
        X0 = math.isqrt(runge.floor_fraction(M) // ell0)
    print(ell0, X0, E)


if __name__ == "__main__":
    main()
