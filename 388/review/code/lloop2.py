import sys
from gmpy2 import mpz, isqrt, c_div, f_div


def main():
    n_lo = mpz(sys.argv[1])
    n_hi = mpz(sys.argv[2])
    r0 = int(sys.argv[3])
    e = int(sys.argv[4])
    la = int(sys.argv[5])
    lb = int(sys.argv[6])
    mod = 1 << e
    start = la + (r0 - la) % mod
    tested = 0
    hits = 0
    first = None
    last = None
    for l in range(start, lb + 1, mod):
        if first is None:
            first = l
        last = l
        tested += 1
        lz = mpz(l)
        low = c_div(n_lo, lz)
        s = isqrt(f_div(n_hi, lz))
        while s * s >= low:
            print("H", l, int(s))
            hits += 1
            s -= 1
    print("STAT r0=%d e=%d first=%s last=%s tested=%d hits=%d" % (r0, e, first, last, tested, hits))
    print("DONE")


if __name__ == "__main__":
    main()
