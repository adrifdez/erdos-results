import sys
import time
from math import factorial, prod

from gmpy2 import gcd, is_square, mpz


def primes_up_to(limit):
    if limit < 2:
        return []
    flags = bytearray([1]) * (limit + 1)
    flags[0] = 0
    flags[1] = 0
    for p in range(2, int(limit**0.5) + 1):
        if flags[p]:
            flags[p * p :: p] = bytearray(len(flags[p * p :: p]))
    return [k for k in range(limit + 1) if flags[k]]


def least_fifth_power_above(total):
    candidate = 1
    while candidate**5 <= total:
        candidate *= 2
    low, high = candidate // 2, candidate
    while high - low > 1:
        middle = (low + high) // 2
        if middle**5 > total:
            high = middle
        else:
            low = middle
    result = high if high**5 > total else high + 1
    assert result**5 > total and (result - 1) ** 5 <= total
    return result


def integer_cube_root(value):
    root = 1
    while root**3 <= value:
        root *= 2
    low, high = root // 2, root
    while high - low > 1:
        middle = (low + high) // 2
        if middle**3 <= value:
            low = middle
        else:
            high = middle
    return low


def subset_sums(values):
    sums = [0]
    for value in values:
        sums = sums + [s + value for s in sums]
    return sums


def is_powerful_by_cube_root(m, cube_primorial):
    g = gcd(m, cube_primorial)
    if m % (g * g) != 0:
        return False
    rest = mpz(m)
    d = gcd(rest, g)
    while d > 1:
        rest //= d
        d = gcd(rest, g)
    return rest == 1 or is_square(rest)


def run(n):
    facts = [factorial(k) for k in range(n + 1)]
    total = sum(facts[1:])
    bound = least_fifth_power_above(total)
    limit = max(bound, 50)
    sieve_primes = primes_up_to(limit)
    primorial = mpz(prod(sieve_primes))
    cube_limit = integer_cube_root(total) + 1
    cube_primorial = mpz(prod(primes_up_to(cube_limit)))
    low_count = (n - 1) // 2
    low_sums = subset_sums(facts[1 : low_count + 1])
    high_sums = subset_sums(facts[low_count + 1 : n])
    count = 0
    hits = []
    for high_index, high_sum in enumerate(high_sums):
        base = facts[n] + high_sum
        for low_index, low_sum in enumerate(low_sums):
            m = mpz(base + low_sum)
            g = gcd(m, primorial)
            if m % (g * g) != 0:
                continue
            count += 1
            if is_powerful_by_cube_root(m, cube_primorial):
                mask = low_index | (high_index << low_count)
                members = [k + 1 for k in range(n - 1) if (mask >> k) & 1] + [n]
                hits.append((int(m), members))
    hits.sort()
    return bound, limit, count, hits


def main():
    first = int(sys.argv[1])
    last = int(sys.argv[2])
    for n in range(first, last + 1):
        started = time.time()
        bound, limit, count, hits = run(n)
        print(f"N {n}")
        print(f"B {bound}")
        print(f"P {limit}")
        print(f"C {count}")
        print(f"powerful_count {len(hits)}")
        for value, members in hits:
            print("powerful " + str(value) + " {" + ",".join(map(str, members)) + "}")
        print(f"seconds {time.time() - started:.2f}")
        sys.stdout.flush()


if __name__ == "__main__":
    main()
