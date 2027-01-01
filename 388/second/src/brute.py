import sys

import gmpy2
from gmpy2 import mpz


def main():
    if len(sys.argv) < 3:
        sys.exit("usage: brute.py K N")
    k, n = int(sys.argv[1]), int(sys.argv[2])
    product = mpz(1)
    for j in range(k):
        product *= 1 + j
    solutions = []
    for x in range(1, n + 1):
        if gmpy2.is_square(product + 1):
            solutions.append(x)
        product = product * (x + k) // x
    print(f"k {k} N {n} solutions {len(solutions)}")
    for x in solutions[:50]:
        print(f"solution x {x}")


main()
