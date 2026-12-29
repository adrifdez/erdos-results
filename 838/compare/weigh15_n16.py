import sys
from collections import Counter
from fractions import Fraction
from itertools import combinations
from math import comb

TARGET = 16
EXCESS = 1500 - (1 + TARGET + comb(TARGET, 2) + comb(TARGET, 3))


def orientation_table(bits, n):
    chi = {}
    for index, (a, b, c) in enumerate(combinations(range(n), 3)):
        s = 1 if bits[index] == "1" else -1
        for triple, sign in (((a, b, c), s), ((b, c, a), s), ((c, a, b), s), ((b, a, c), -s), ((a, c, b), -s), ((c, b, a), -s)):
            chi[triple] = sign
    return chi


def inside(chi, d, a, b, c):
    s = chi[(a, b, c)]
    return chi[(a, b, d)] == s and chi[(b, c, d)] == s and chi[(c, a, d)] == s


def convex_counts(bits, n):
    chi = orientation_table(bits, n)
    convex_four = {}
    for a, b, c, d in combinations(range(n), 4):
        enclosed = inside(chi, d, a, b, c) or inside(chi, c, a, b, d) or inside(chi, b, a, c, d) or inside(chi, a, b, c, d)
        convex_four[(a, b, c, d)] = not enclosed
    counts = [0] * (n + 1)

    def grow(members, start):
        counts[len(members)] += 1
        for x in range(start, n):
            if len(members) < 3 or all(convex_four[triple + (x,)] for triple in combinations(members, 3)):
                grow(members + (x,), x + 1)

    grow((), 0)
    return counts


def weight(counts, n):
    return sum(Fraction(comb(TARGET, k), comb(n, k)) * counts[k] for k in range(4, 9))


def main(candidates_path, kept_path):
    light = set()
    tally = Counter()
    lightest_heavy = None
    heaviest_light = None
    for line in open(candidates_path):
        size, listed_conv, bits = line.split()
        n = int(size)
        counts = convex_counts(bits, n)
        if sum(counts) != int(listed_conv):
            raise SystemExit(f"conv recount {sum(counts)} differs from listed {listed_conv}")
        w = weight(counts, n)
        is_light = w <= EXCESS
        tally[(int(listed_conv), is_light)] += 1
        if is_light:
            light.add(bits)
            heaviest_light = w if heaviest_light is None else max(heaviest_light, w)
        else:
            lightest_heavy = w if lightest_heavy is None else min(lightest_heavy, w)
    kept = {line.strip() for line in open(kept_path) if line.strip()}
    print(f"N={TARGET} T=1500 X={EXCESS}; classes read {sum(tally.values())}, conv recounted on every line")
    for (conv, is_light), number in sorted(tally.items()):
        print(f"conv {conv}: {number} {'with W_15 <= X' if is_light else 'with W_15 > X'}")
    print(f"largest W_15 among the light ones {float(heaviest_light):.4f}, smallest among the others {float(lightest_heavy):.4f}")
    print(f"light classes {len(light)}, kept classes in {kept_path} {len(kept)}, same set {light == kept}")


main(sys.argv[1], sys.argv[2])
