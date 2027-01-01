import sys
from gmpy2 import mpz, c_div


def main():
    n_lo = mpz(sys.argv[1])
    n_hi = mpz(sys.argv[2])
    r0 = int(sys.argv[3])
    e = int(sys.argv[4])
    xa = int(sys.argv[5])
    xb = int(sys.argv[6])
    mod = 1 << e
    hits = 0
    for X in range(xa, xb + 1):
        sq = mpz(X) * X
        l = c_div(n_lo, sq)
        while l * sq <= n_hi:
            if (l - r0) % mod == 0 and l >= 1:
                print("H", int(l), X)
                hits += 1
            l += 1
    print("STAT xa=%d xb=%d hits=%d" % (xa, xb, hits))
    print("DONE")


if __name__ == "__main__":
    main()
