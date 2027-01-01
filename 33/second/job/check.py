#!/usr/bin/env python3
import math
import sys


def is_square(x):
    if x < 0:
        return False
    s = math.isqrt(x)
    return s * s == x


def check(k, n_max, elements):
    problems = []
    if len(elements) > k:
        problems.append(f"size {len(elements)} > {k}")
    if len(set(elements)) != len(elements):
        problems.append("repeated element")
    outside = [d for d in elements if d < 0 or d > n_max]
    if outside:
        problems.append(f"elements outside [0,{n_max}]: {outside}")
    uncovered = [n for n in range(n_max + 1) if not any(is_square(n - d) for d in elements)]
    if uncovered:
        problems.append(f"uncovered points: {uncovered[:10]}")
    return problems


def main():
    if len(sys.argv) != 2:
        print("usage: check.py witness_file   (lines: k N d1,d2,...)")
        sys.exit(2)
    failures = 0
    with open(sys.argv[1]) as handle:
        for line in handle:
            parts = line.split()
            if len(parts) != 3 or parts[0].startswith("#"):
                continue
            k, n_max = int(parts[0]), int(parts[1])
            elements = [int(x) for x in parts[2].split(",")]
            problems = check(k, n_max, elements)
            if problems:
                failures += 1
                print(f"INVALID k={k} N={n_max}: {'; '.join(problems)}")
            else:
                print(f"VALID k={k} N={n_max} size={len(elements)}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
