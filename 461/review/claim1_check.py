import random
import sys

from witness_check import crt, primes_below, smooth_part
import ast
import re

PRIME_CACHE = {t: primes_below(t) for t in range(2, 200)}


def literal_f(n, t):
    primes = PRIME_CACHE[t]
    return len({smooth_part(m, primes) for m in range(n + 1, n + t + 1)})


def witness_numbers(path):
    numbers = []
    for line in open(path):
        if not line.strip():
            continue
        residues = ast.literal_eval(re.search(r"residues=(\[[^\]]*\])", line).group(1))
        moduli = ast.literal_eval(re.search(r"moduli=(\[[^\]]*\])", line).group(1))
        numbers.append(crt(residues, moduli)[0])
    return numbers


def main():
    random.seed(461)
    structured = []
    for base in witness_numbers(sys.argv[1]):
        structured += [base + shift for shift in range(-5, 6) if base + shift >= 0]
    checked = 0
    violations = []
    for t in range(2, 101):
        samples = list(range(0, 400))
        samples += [random.randrange(10 ** 6) for _ in range(150)]
        samples += [random.randrange(10 ** 30) for _ in range(150)]
        samples += structured
        for n in samples:
            smaller = literal_f(n, t)
            larger = literal_f(n, t + 1)
            checked += 1
            if larger < smaller:
                violations.append((n, t, smaller, larger))
    print(f"pairs_checked={checked} violations={len(violations)}")
    for item in violations[:20]:
        print("VIOLATION", item)


if __name__ == "__main__":
    main()
