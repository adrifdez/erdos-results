import sys
from fractions import Fraction
from pathlib import Path


def main(folder):
    values = {}
    for line in (folder / "values.txt").read_text().splitlines()[1:]:
        n, delta, side = line.split()
        values[int(n)] = (Fraction(delta), side)
    failures = 0
    for line in (folder / "witnesses.txt").read_text().splitlines():
        if not line.strip():
            continue
        n, *witness = map(int, line.split())
        total = sum(Fraction(1, a) for a in witness)
        delta, side = values[n]
        right = (len(set(witness)) == len(witness) and all(1 <= a <= n for a in witness)
                 and abs(1 - total) == delta and (total < 1) == (side == "-") and delta != 0)
        failures += not right
        print(f"{'OK' if right else 'FAIL'} N={n} size={len(witness)} |1-S|={abs(1 - total)} side={'S<1' if total < 1 else 'S>1'}")
    print(f"CHECKED {len(values)} FAILURES {failures}")
    return failures == 0 and len(values) > 0


if __name__ == "__main__":
    default = Path(__file__).resolve().parent.parent / "data"
    sys.exit(0 if main(Path(sys.argv[1]) if len(sys.argv) > 1 else default) else 1)
