import sys

import gmpy2
from gmpy2 import mpz


def read_params(path):
    values = {}
    with open(path) as fh:
        for line in fh:
            parts = line.split()
            if parts and parts[0] != "DQ":
                values[parts[0]] = parts[1]
    return values


def main():
    if len(sys.argv) < 4:
        sys.exit("usage: lref.py PARAMS L_BEGIN L_END [LO HI]")
    params = read_params(sys.argv[1])
    l_begin, l_end = int(sys.argv[2]), int(sys.argv[3])
    lo = mpz(sys.argv[4]) if len(sys.argv) > 4 else mpz(params["Lo"])
    hi = mpz(sys.argv[5]) if len(sys.argv) > 5 else mpz(params["Hi"])
    mask = (1 << 64) - 1
    sum_x = 0
    sum_r = 0
    hits = []
    for l in range(l_begin, l_end + 1):
        quotient = -((-lo) // l)
        root, rem = gmpy2.isqrt_rem(quotient)
        x = root + 1 if rem else root
        t = l * x * x
        if t < lo or t - l * (2 * x - 1) >= lo:
            sys.exit(f"internal error at l = {l}")
        sum_x = (sum_x + int(x)) & mask
        sum_r = (sum_r + int(t - lo)) & mask
        if t <= hi:
            hits.append((l, int(x), int(t - lo)))
    print(f"tested {l_end - l_begin + 1}")
    print(f"sumX {sum_x} sumR {sum_r}")
    print(f"final_X {x}")
    print(f"hits {len(hits)}")
    for l, x, off in hits:
        print(f"hit l {l} X {x} offset {off} odd {x & 1}")


main()
