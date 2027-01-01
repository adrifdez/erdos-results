import sys
from math import gcd

W = [2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 15, 16, 18, 20, 21, 24, 28, 30, 35, 36, 40, 42, 45, 48, 56, 60, 63, 70, 72, 80]
CANDIDATES = [sorted(set(W) - {2, 4, 6})] + [sorted(set(W) - {2, 3, z}) for z in (4, 5, 6, 8, 9, 10, 15, 18, 20)]


def lcm_of(values):
    result = 1
    for value in values:
        result = result * value // gcd(result, value)
    return result


def covers(system):
    period = lcm_of(m for m, _ in system)
    hit = bytearray(period)
    for m, a in system:
        start = a % m
        hit[start::m] = b"\x01" * len(range(start, period, m))
    return hit.count(0) == 0


def main(path):
    reached = set()
    failures = 0
    with open(path) as handle:
        for line_number, line in enumerate(handle, 1):
            if not line.strip():
                continue
            system = [tuple(int(x) for x in token.split(":")) for token in line.split()]
            moduli = {m for m, _ in system}
            parents = [i for i, c in enumerate(CANDIDATES) if moduli < set(c)]
            ok = covers(system) and len(moduli) == 27 and len(moduli) == len(system) and bool(parents)
            reached.update(parents)
            failures += not ok
            missing = [sorted(set(CANDIDATES[i]) - moduli) for i in parents]
            print(f"line {line_number}: covers={covers(system)} size={len(moduli)} proper_subset_of={missing} {'OK' if ok else 'FAIL'}")
    sets_reached = sorted(tuple(sorted(set(W) - set(CANDIDATES[i]))) for i in reached)
    print(f"candidate sets shown reducible: {sets_reached}")
    print("ALL OK" if failures == 0 else f"{failures} FAILURES")
    return failures


sys.exit(main(sys.argv[1]))
