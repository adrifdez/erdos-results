import sys
from math import lcm

EXPECTED = [3, 5, 6, 7, 9, 10, 14, 15, 16, 18, 20, 21, 24, 28, 30, 35, 36, 40, 42, 45, 48, 56, 60, 63, 70, 72, 80, 84]


def parse(line):
    pairs = [token.split(":") for token in line.split()]
    return {int(m): int(a) for m, a in pairs}


def uncovered(residues):
    period = lcm(*residues)
    hit = bytearray(period)
    for modulus, residue in residues.items():
        hit[residue % modulus::modulus] = b"\x01" * len(range(residue % modulus, period, modulus))
    return period, hit.count(0)


def main(path):
    failures = 0
    lines = [line for line in open(path) if line.strip()]
    for number, line in enumerate(lines, 1):
        residues = parse(line)
        period, missing = uncovered(residues)
        same_set = sorted(residues) == EXPECTED
        ok = same_set and missing == 0 and period == 5040
        failures += not ok
        print(f"assignment {number}: moduli={len(residues)} max={max(residues)} same_as_S={same_set} period={period} uncovered={missing} {'COVERS' if ok else 'FAIL'}")
    print("ALL COVER" if failures == 0 and lines else "FAILED")
    return 1 if failures or not lines else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
