import sys
from pathlib import Path

GOLOMB_LENGTH = {10: 55, 11: 72, 12: 85, 13: 106}

CLAIMED_THRESHOLDS = {
    11: {61: 39, 62: 45, 63: 53, 64: 58, 65: 66, 66: 73},
    12: {65: 38, 67: 39, 69: 41, 71: 46, 73: 49, 74: 60, 75: 69, 76: 76, 77: 83, 78: 86},
    13: {71: 39, 73: 41, 74: 42, 75: 44, 77: 46, 79: 47, 80: 50, 81: 53, 82: 54, 83: 55, 85: 59, 86: 64,
         87: 75, 88: 85, 89: 94, 90: 102, 91: 107},
}

CLAIMED_LEAST_DIAMETER = {
    10: [55, 50, 46, 39, 30, 30, 29],
    11: [72, 65, 57, 52, 44, 38, 38],
    12: [85, 82, 75, 68, 59, 48, 48],
    13: [106, 101, 93, 84, 74, 63, 58],
}


def sumset_size(elements):
    return len({a + b for a in elements for b in elements})


def load_table(path, k):
    rows = {}
    for line_number, line in enumerate(path.read_text().splitlines(), 1):
        fields = line.split()
        if not fields:
            continue
        values = [int(x) for x in fields]
        if len(values) != k + 3:
            raise SystemExit(f"{path}:{line_number}: expected {k + 3} fields, got {len(values)}")
        diameter, g = values[0], values[1]
        witness = values[2:2 + k]
        count = values[-1]
        rows[diameter] = (g, witness, count)
    return rows


def main():
    claims_directory = Path(sys.argv[1])
    failures = []
    for k in (10, 11, 12, 13):
        rows = load_table(claims_directory / f"k{k}.txt", k)
        full = k * (k + 1) // 2
        expected_diameters = list(range(k - 1, GOLOMB_LENGTH[k] + 1))
        if sorted(rows) != expected_diameters:
            failures.append(f"k={k}: diameters {sorted(rows)[:3]}..{sorted(rows)[-3:]} do not cover {k - 1}..{GOLOMB_LENGTH[k]}")
        for diameter, (g, witness, count) in sorted(rows.items()):
            problems = []
            if len(set(witness)) != k:
                problems.append("repeated element")
            if witness != sorted(witness):
                problems.append("not sorted")
            if min(witness) != 0 or max(witness) != diameter:
                problems.append("endpoints")
            if 0 not in witness or diameter not in witness:
                problems.append("0 or D missing")
            if any(a < 0 or a > diameter for a in witness):
                problems.append("out of range")
            size = sumset_size(witness)
            if size != g:
                problems.append(f"|A+A|={size} but g={g}")
            if g > min(full, 2 * diameter + 1):
                problems.append("g above trivial bound")
            if count < 1:
                problems.append("count < 1")
            mirror = sorted(diameter - a for a in witness)
            if mirror != witness and count < 2:
                problems.append("witness not symmetric but count < 2")
            if problems:
                failures.append(f"k={k} D={diameter}: {', '.join(problems)}")
        if rows[GOLOMB_LENGTH[k]][0] != full:
            failures.append(f"k={k}: g(G(k)) != C(k+1,2)")
        if any(rows[d][0] == full for d in range(k - 1, GOLOMB_LENGTH[k])):
            failures.append(f"k={k}: Sidon set below G(k) claimed")
        column = {}
        best = 0
        for n in range(k, GOLOMB_LENGTH[k] + 2):
            best = max(best, rows[n - 1][0])
            column[n] = best
        thresholds = {}
        for n in sorted(column):
            value = column[n]
            if value not in thresholds:
                thresholds[value] = n
        large = {v: n for v, n in thresholds.items() if n >= 38}
        print(f"k={k} thresholds n>=38: {', '.join(f'{v}->{n}' for v, n in sorted(large.items()))}")
        if k in CLAIMED_THRESHOLDS and large != CLAIMED_THRESHOLDS[k]:
            failures.append(f"k={k}: thresholds {large} differ from claims.md {CLAIMED_THRESHOLDS[k]}")
        least = []
        for loss in range(7):
            candidates = [d for d, row in rows.items() if row[0] >= full - loss]
            least.append(min(candidates))
        print(f"k={k} least diameter for L=0..6: {' '.join(map(str, least))}")
        if least != CLAIMED_LEAST_DIAMETER[k]:
            failures.append(f"k={k}: least diameters {least} differ from claims.md {CLAIMED_LEAST_DIAMETER[k]}")
        threshold_counts = {v: rows[n - 1][2] for v, n in large.items()}
        print(f"k={k} maximizer counts at thresholds n>=38: {threshold_counts}")
        print(f"k={k} s(k,37)={column.get(37)} rows={len(rows)}")
    if failures:
        print("FAILURES:")
        for failure in failures:
            print("  " + failure)
        return 1
    print("ALL WITNESS AND DERIVATION CHECKS PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
