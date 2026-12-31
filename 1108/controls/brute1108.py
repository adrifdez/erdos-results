import sys
from itertools import combinations
from math import factorial, isqrt


def primes_up_to(limit):
    flags = bytearray([1]) * (limit + 1)
    flags[0:2] = b"\x00\x00"
    for i in range(2, isqrt(limit) + 1):
        if flags[i]:
            flags[i * i::i] = bytearray(len(flags[i * i::i]))
    return [i for i in range(limit + 1) if flags[i]]


def bound_for(n):
    total = sum(factorial(k) for k in range(1, n + 1))
    b = 1
    while b ** 5 <= total:
        b += 1
    return b


def exponent(m, p):
    count = 0
    while m % p == 0:
        m //= p
        count += 1
    return count


def is_powerful(m, primes):
    rest = m
    for p in primes:
        if p * p * p > rest:
            break
        e = exponent(rest, p)
        if e == 1:
            return False
        rest //= p ** e
    if rest == 1:
        return True
    root = isqrt(rest)
    return root * root == rest


def main(last):
    for n in range(1, last + 1):
        bound = max(bound_for(n), 50)
        sieve_primes = primes_up_to(bound)
        top = sum(factorial(k) for k in range(1, n + 1))
        full_primes = primes_up_to(int(round(top ** (1 / 3))) + 2)
        survivors = 0
        hits = []
        for size in range(n):
            for rest in combinations(range(1, n), size):
                indices = rest + (n,)
                m = sum(factorial(k) for k in indices)
                if all(exponent(m, p) != 1 for p in sieve_primes):
                    survivors += 1
                if is_powerful(m, full_primes):
                    hits.append((m, indices))
        for m, indices in sorted(hits):
            print(f"BRUTE_HIT N={n} m={m} S={','.join(map(str, indices))}")
        print(f"BRUTE N={n} bound={bound_for(n)} survivors={survivors} hits={len(hits)}")


if __name__ == "__main__":
    main(int(sys.argv[1]))
