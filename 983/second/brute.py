import itertools
import sys
import time


def prime_factors(a):
    factors = []
    d = 2
    while d * d <= a:
        if a % d == 0:
            factors.append(d)
            while a % d == 0:
                a //= d
        d += 1
    if a > 1:
        factors.append(a)
    return factors


def is_prime(p):
    return p >= 2 and prime_factors(p) == [p]


def primes_up_to(n):
    return [p for p in range(2, n + 1) if is_prime(p)]


def first_primes_above(n, count):
    found = []
    candidate = n + 1
    while len(found) < count:
        if is_prime(candidate):
            found.append(candidate)
        candidate += 1
    return found


def is_covered(a, prime_set):
    return all(p in prime_set for p in prime_factors(a))


def cover_masks(n, r):
    pool = primes_up_to(n) + first_primes_above(n, r)
    masks = set()
    for chosen in itertools.combinations(pool, r):
        prime_set = set(chosen)
        mask = 0
        for a in range(1, n + 1):
            if is_covered(a, prime_set):
                mask |= 1 << (a - 1)
        masks.add(mask)
    return sorted(masks, key=lambda m: -m.bit_count())


def solve(n):
    pi_n = len(primes_up_to(n))
    subset_count = 1 << n
    sizes = [a.bit_count() for a in range(subset_count)]
    best_good = {}
    every_set_bad = {}
    for r in range(0, pi_n + 1):
        masks = cover_masks(n, r)
        largest_good = 0
        has_good_of_size = [False] * (n + 1)
        for subset in range(subset_count):
            bad = False
            for mask in masks:
                if (subset & mask).bit_count() > r:
                    bad = True
                    break
            if not bad:
                size = sizes[subset]
                has_good_of_size[size] = True
                if size > largest_good:
                    largest_good = size
        best_good[r] = largest_good
        every_set_bad[r] = [not has_good_of_size[k] for k in range(n + 1)]
    f_values = {}
    f_values_from_zero = {}
    for k in range(pi_n + 1, n + 1):
        f_values[k] = next(r for r in range(1, pi_n + 1) if every_set_bad[r][k])
        f_values_from_zero[k] = next(r for r in range(0, pi_n + 1) if every_set_bad[r][k])
    return pi_n, best_good, f_values, f_values_from_zero


def element_mask(a, primes):
    mask = 0
    for i, p in enumerate(primes):
        if a % p == 0:
            mask |= 1 << i
    return mask


def check_line(line):
    head = line.split("|")[0].split()
    n, r, value = int(head[0]), int(head[1]), int(head[2])
    witness = [int(x) for x in head[3:]]
    if len(witness) != value or len(set(witness)) != value:
        return False
    if any(a < 1 or a > n for a in witness):
        return False
    primes = primes_up_to(n)
    masks = [element_mask(a, primes) for a in witness]
    for chosen in itertools.combinations(range(len(primes)), min(r, len(primes))):
        prime_mask = 0
        for i in chosen:
            prime_mask |= 1 << i
        covered = sum(1 for m in masks if m & ~prime_mask == 0)
        if covered > r:
            return False
    return True


def main():
    if sys.argv[1] == "check":
        failures = 0
        lines = 0
        for path in sys.argv[2:]:
            with open(path) as handle:
                for line in handle:
                    if not line.strip():
                        continue
                    lines += 1
                    if not check_line(line):
                        failures += 1
                        print("BAD", path, line.split("|")[0].strip())
        print(f"checked {lines} witnesses, {failures} failures")
        return
    first, last = int(sys.argv[1]), int(sys.argv[2])
    for n in range(first, last + 1):
        start = time.time()
        pi_n, best_good, f_values, f_values_from_zero = solve(n)
        elapsed = time.time() - start
        m_text = ",".join(str(best_good[r]) for r in range(1, pi_n + 1))
        f_text = ",".join(str(f_values[k]) for k in range(pi_n + 1, n + 1))
        f0_text = ",".join(str(f_values_from_zero[k]) for k in range(pi_n + 1, n + 1))
        print(f"n={n} pi={pi_n} M0={best_good[0]} M={m_text} f={f_text} f_r0={f0_text} time={elapsed:.1f}", flush=True)


if __name__ == "__main__":
    main()
