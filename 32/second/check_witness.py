#!/usr/bin/env python3
import sys


def prime_table(limit):
    table = [True] * (limit + 1)
    for i in range(min(2, limit + 1)):
        table[i] = False
    i = 2
    while i * i <= limit:
        if table[i]:
            for m in range(i * i, limit + 1, i):
                table[m] = False
        i += 1
    return table


def first_uncovered(shifts, n_max):
    table = prime_table(max(n_max, 2))
    for n in range(2, n_max + 1):
        if not any(0 <= a <= n and table[n - a] for a in shifts):
            return n
    return None


def covers(shifts, n_max):
    if any(a < 0 for a in shifts) or len(set(shifts)) != len(shifts):
        return False
    return first_uncovered(shifts, n_max) is None


def reach(shifts):
    limit = 2 * (max(shifts) + 64) + 64
    while True:
        miss = first_uncovered(shifts, limit)
        if miss is not None:
            return miss - 1
        limit *= 2


def parse_shifts(text):
    return [int(x) for x in text.replace(",", " ").split()]


def main():
    if len(sys.argv) < 3:
        print("usage: check_witness.py N 'a1,a2,...'  |  check_witness.py N --file path [--k K]")
        sys.exit(2)
    n_max = int(sys.argv[1])
    if sys.argv[2] == "--file":
        with open(sys.argv[3]) as fh:
            shifts = parse_shifts(fh.read())
        rest = sys.argv[4:]
    else:
        shifts = parse_shifts(sys.argv[2])
        rest = sys.argv[3:]
    k = None
    if len(rest) >= 2 and rest[0] == "--k":
        k = int(rest[1])
    if any(a < 0 for a in shifts):
        print("REJECT: negative shift")
        sys.exit(1)
    if len(set(shifts)) != len(shifts):
        print("REJECT: repeated shift")
        sys.exit(1)
    if k is not None and len(shifts) > k:
        print(f"REJECT: {len(shifts)} shifts, more than k={k}")
        sys.exit(1)
    miss = first_uncovered(shifts, n_max)
    if miss is not None:
        print(f"REJECT: n={miss} is not p+a for any prime p and a in A")
        sys.exit(1)
    print(f"OK: the {len(shifts)} shifts {sorted(shifts)} cover every n in [2,{n_max}]")
    sys.exit(0)


if __name__ == "__main__":
    main()
