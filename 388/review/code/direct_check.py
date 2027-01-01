import sys
import gmpy2


def allowed(k, p):
    ok = bytearray(p)
    for r in range(p):
        v = 1
        for j in range(k):
            v = v * (r + j) % p
        ok[r] = 1 if gmpy2.legendre((v + 1) % p, p) >= 0 else 0
    return ok


def main():
    k = int(sys.argv[1])
    x_lo = int(sys.argv[2])
    x_hi = int(sys.argv[3])
    primes = [int(v) for v in sys.argv[4].split(",")]
    tables = [(p, allowed(k, p)) for p in primes]
    count = 0
    for x in range(x_lo, x_hi + 1):
        if all(t[x % p] for p, t in tables):
            print("S", x)
            count += 1
    print("COUNT", count)


if __name__ == "__main__":
    main()
