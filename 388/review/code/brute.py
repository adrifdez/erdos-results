import sys
import gmpy2
from gmpy2 import mpz


def main():
    k = int(sys.argv[1])
    n = int(sys.argv[2])
    P = mpz(1)
    for j in range(k):
        P *= 1 + j
    squares = []
    for x in range(1, n + 1):
        if gmpy2.is_square(P + 1):
            squares.append(x)
        P = P * (x + k) // x
    shown = squares[:5] + (["..."] if len(squares) > 10 else []) + squares[-5:] if len(squares) > 10 else squares
    print("k", k, "x in [1,%d]" % n, "squares", len(squares), shown)


if __name__ == "__main__":
    main()
