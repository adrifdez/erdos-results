#!/usr/bin/env python3
import argparse
import pathlib
from array import array


def smallest_prime_factors(limit):
    spf = array("I", bytes(4 * (limit + 1)))
    for n in range(2, limit + 1):
        if spf[n]:
            continue
        spf[n] = n
        for multiple in range(n * n, limit + 1, n):
            if not spf[multiple]:
                spf[multiple] = n
    return spf


def prime_heights(limit):
    spf = smallest_prime_factors(limit)
    height = array("B", bytes(limit + 1))
    primes = []
    for p in range(2, limit + 1):
        if spf[p] != p:
            continue
        if p == 2:
            height[p] = 1
        else:
            rest = p - 1
            best = 0
            while rest > 1:
                factor = spf[rest]
                best = max(best, height[factor])
                while rest % factor == 0:
                    rest //= factor
            height[p] = best + 1
        primes.append(p)
    return primes, height


def level_lines(primes, height, chain_length, bound):
    lines = []
    for level in range(1, chain_length + 1):
        level_bound = bound >> (chain_length - level)
        count = 0
        least = None
        for p in primes:
            if p > level_bound:
                break
            if height[p] >= level:
                count += 1
                if least is None:
                    least = p
        lines.append(f"level {level} {level_bound} {count} {'-' if least is None else least}")
    return lines


def main():
    parser = argparse.ArgumentParser(description="Brute-force prime heights H(p) from smallest-prime-factor factorizations")
    parser.add_argument("--limit", type=int, required=True)
    parser.add_argument("--query", nargs=2, type=int, action="append", metavar=("H", "B"), default=[])
    parser.add_argument("--out-dir", type=pathlib.Path, required=True)
    arguments = parser.parse_args()
    arguments.out_dir.mkdir(parents=True, exist_ok=True)
    primes, height = prime_heights(arguments.limit)
    least_by_height = {}
    for p in primes:
        for level in range(1, height[p] + 1):
            least_by_height.setdefault(level, p)
    minima = [f"least_height {level} {least_by_height[level]}" for level in sorted(least_by_height)]
    (arguments.out_dir / "brute_minima.txt").write_text("\n".join(minima) + "\n")
    for chain_length, bound in arguments.query:
        if bound > arguments.limit:
            raise SystemExit(f"bound {bound} exceeds limit {arguments.limit}")
        lines = level_lines(primes, height, chain_length, bound)
        (arguments.out_dir / f"brute_H{chain_length}_B{bound}.txt").write_text("\n".join(lines) + "\n")
    print(f"primes {len(primes)} up to {arguments.limit}; max height {max(height[p] for p in primes)}")
    print("\n".join(minima))


if __name__ == "__main__":
    main()
