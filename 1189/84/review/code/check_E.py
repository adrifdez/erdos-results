import math
import sys

EXPECTED = [3, 5, 6, 7, 9, 10, 14, 15, 16, 18, 20, 21, 24, 28, 30, 35, 36, 40, 42, 45, 48, 56, 60, 63, 70, 72, 80, 84]


def parse(path):
    pairs = []
    for token in open(path).read().split():
        m, r = token.split(":")
        pairs.append((int(m), int(r)))
    return pairs


def divisors_in_range(n, lo, hi):
    return [d for d in range(lo, hi + 1) if n % d == 0]


def main():
    pairs = parse(sys.argv[1])
    moduli = [m for m, _ in pairs]
    derived = sorted(set(divisors_in_range(5040, 2, 84)) - {2, 4, 8, 12})
    print("S from definition:", derived)
    print("len(S) =", len(derived), " matches listed:", derived == EXPECTED)
    print("file moduli == S:", sorted(moduli) == derived, " distinct:", len(set(moduli)) == len(moduli))
    print("all moduli > 1:", all(m > 1 for m in moduli))
    print("residues reduced:", all(0 <= r < m for m, r in pairs))
    lcm = math.lcm(*moduli)
    print("lcm =", lcm)
    covered = bytearray(lcm)
    for m, r in pairs:
        for x in range(r % m, lcm, m):
            covered[x] = 1
    uncovered = [x for x in range(lcm) if not covered[x]]
    print("uncovered count in Z/lcm:", len(uncovered), uncovered[:10])
    count = [0] * lcm
    for m, r in pairs:
        for x in range(r % m, lcm, m):
            count[x] += 1
    print("min multiplicity:", min(count), " max multiplicity:", max(count))
    direct = all(any((z - r) % m == 0 for m, r in pairs) for z in range(-lcm, 2 * lcm))
    print("direct check over z in [-5040, 10080):", direct)
    density = sum(__import__("fractions").Fraction(1, m) for m in moduli)
    print("sum 1/m =", density, float(density))


main()
