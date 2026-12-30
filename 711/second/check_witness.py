#!/usr/bin/env python3
import math
import sys


def period_of(n):
    value = 1
    for k in range(1, n + 1):
        value = value * k // math.gcd(value, k)
    return value


def obstacle_positions(t, a, moduli):
    return {x for x in range(a, a + t) if any(x % k == 0 for k in moduli)}


def is_obstacle(n, t, a, moduli):
    if not moduli or len(set(moduli)) != len(moduli):
        return False
    if any(k < 1 or k > n for k in moduli):
        return False
    return len(obstacle_positions(t, a, moduli)) < len(moduli)


def is_system(n, t, a, representatives):
    if len(representatives) != n:
        return False
    if len(set(representatives)) != n:
        return False
    for k, x in enumerate(representatives, start=1):
        if not a <= x <= a + t - 1:
            return False
        if x % k != 0:
            return False
    return True


def find_system(n, t, a):
    candidates = {k: [x for x in range(a + (-a) % k, a + t, k)] for k in range(1, n + 1)}
    owner = {}

    def try_assign(k, seen):
        for x in candidates[k]:
            if x in seen:
                continue
            seen.add(x)
            if x not in owner or try_assign(owner[x], seen):
                owner[x] = k
                return True
        return False

    for k in sorted(candidates, key=lambda m: len(candidates[m])):
        if not try_assign(k, set()):
            return None
    chosen = {k: x for x, k in owner.items()}
    return [chosen[k] for k in range(1, n + 1)]


def brute_deficient(n, t):
    found = []
    for a in range(period_of(n)):
        if find_system(n, t, a) is None:
            found.append(a)
    return found


def brute_maximum(n):
    t = 0
    largest_deficient = None
    while True:
        count = len(brute_deficient(n, t))
        if count == 0:
            return largest_deficient + 2, largest_deficient
        largest_deficient = t
        t += 1


def parse_deficient_line(line):
    parts = line.split()
    fields = dict(part.split("=", 1) for part in parts[2:])
    start = int(parts[1])
    konig = [int(v) for v in fields["S"].split(".")]
    minimal = [] if fields["min"] == "-" else [[int(v) for v in s.split(".")] for s in fields["min"].split("|")]
    return start, konig, minimal


def check_file(n, t, path):
    checked = 0
    with open(path) as handle:
        for line in handle:
            if not line.startswith("D "):
                continue
            start, konig, minimal = parse_deficient_line(line)
            if not is_obstacle(n, t, start, konig):
                print(f"REJECT {start} konig obstacle")
                return 1
            for moduli in minimal:
                if not is_obstacle(n, t, start, moduli):
                    print(f"REJECT {start} minimal obstacle {moduli}")
                    return 1
            checked += 1
    print(f"OK {checked} obstacles verified")
    return 0


def main(argv):
    if len(argv) < 2:
        print("usage: check_witness.py obstacle N T A K1,K2,... | system N T A X1 ... XN | file N T PATH | "
              "brute N T | maximum N | find N T A")
        return 2
    mode = argv[1]
    if mode == "obstacle":
        n, t, a = int(argv[2]), int(argv[3]), int(argv[4])
        moduli = [int(v) for v in argv[5].replace(".", ",").split(",")]
        ok = is_obstacle(n, t, a, moduli)
        positions = sorted(x - a for x in obstacle_positions(t, a, moduli))
        print(("OK" if ok else "REJECT") + f" obstacle n={n} t={t} a={a} S={moduli} positions={positions}")
        return 0 if ok else 1
    if mode == "system":
        n, t, a = int(argv[2]), int(argv[3]), int(argv[4])
        representatives = [int(v) for v in argv[5:]]
        ok = is_system(n, t, a, representatives)
        print(("OK" if ok else "REJECT") + f" system n={n} t={t} a={a}")
        return 0 if ok else 1
    if mode == "file":
        return check_file(int(argv[2]), int(argv[3]), argv[4])
    if mode == "brute":
        n, t = int(argv[2]), int(argv[3])
        found = brute_deficient(n, t)
        print(f"BRUTE n={n} t={t} period={period_of(n)} deficient={len(found)}")
        for a in found:
            print(a)
        return 0
    if mode == "maximum":
        n = int(argv[2])
        value, largest = brute_maximum(n)
        print(f"MAXIMUM n={n} M={value} largest_deficient_t={largest}")
        return 0
    if mode == "find":
        n, t, a = int(argv[2]), int(argv[3]), int(argv[4])
        system = find_system(n, t, a)
        print("NONE" if system is None else " ".join(map(str, system)))
        return 0
    print("unknown mode")
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
