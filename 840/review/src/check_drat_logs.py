import sys
from collections import defaultdict
from pathlib import Path

CERTIFIED_UP_TO = {10: 40, 11: 45, 12: 49, 13: 50}


def load_claim_column(path, k, top):
    g = {}
    for line in Path(path).read_text().splitlines():
        values = [int(x) for x in line.split()]
        if values:
            g[values[0]] = values[1]
    column = {}
    best = 0
    for n in range(k, top + 2):
        best = max(best, g[n - 1])
        column[n] = best
    return column


def expected_stems(k, box, target):
    stems = []
    for diameter in range(k - 1, box):
        if 2 * diameter + 1 < target:
            continue
        for second in range(1, diameter // 2 + 1):
            stems.append(f"k{k}_n{box}_v{target}_D{diameter}_s{second}_pNone")
    return stems


def main():
    claims_directory = Path(sys.argv[1])
    logs_directory = Path(sys.argv[2])
    tops = {10: 55, 11: 72, 12: 85, 13: 106}
    failures = 0
    for k, last_threshold in CERTIFIED_UP_TO.items():
        column = load_claim_column(claims_directory / f"k{k}.txt", k, tops[k])
        records = defaultdict(list)
        for line in (logs_directory / f"drat_k{k}.detail").read_text().splitlines():
            fields = line.split()
            if len(fields) != 10:
                print(f"k={k}: malformed detail line: {line[:80]}")
                failures += 1
                continue
            records[fields[0]].append(fields)
        summary = {}
        for line in (logs_directory / f"drat_k{k}.summary").read_text().splitlines():
            fields = line.split()
            if fields and fields[0].isdigit():
                summary[int(fields[1])] = fields
        thresholds = {}
        for n in range(k, tops[k] + 2):
            v = column[n]
            if v not in thresholds:
                thresholds[v] = n
        checked_thresholds = 0
        cube_total = 0
        for value, threshold in sorted(thresholds.items(), key=lambda item: item[1]):
            if threshold > last_threshold or threshold - 1 < k:
                continue
            box = threshold - 1
            target = column[threshold - 1] + 1
            if target != value and column[threshold - 1] >= value:
                print(f"k={k} T={threshold}: inconsistent column")
                failures += 1
            stems = expected_stems(k, box, target)
            line = summary.get(threshold)
            if line is None:
                print(f"k={k} T={threshold}: missing from summary")
                failures += 1
                continue
            if int(line[2]) != box or int(line[3]) != target:
                print(f"k={k} T={threshold}: summary box/target {line[2]}/{line[3]} expected {box}/{target}")
                failures += 1
            if not stems:
                if line[-1] != "TRIVIAL" or 2 * (box - 1) + 1 >= target:
                    print(f"k={k} T={threshold}: expected TRIVIAL by 2D+1 < target, got {line[-1]}")
                    failures += 1
                checked_thresholds += 1
                continue
            bad = []
            for stem in stems:
                entries = records.get(stem, [])
                if not entries:
                    bad.append(f"{stem} missing")
                    continue
                good = [e for e in entries if e[3] == "UNSATISFIABLE" and e[6] == "VERIFIED" and len(e[9]) == 64]
                if not good:
                    bad.append(f"{stem} not verified: {[e[3] + '/' + e[6] for e in entries]}")
                sat = [e for e in entries if e[3] == "SATISFIABLE"]
                if sat:
                    bad.append(f"{stem} SAT")
            extra = [s for s in records if s.startswith(f"k{k}_n{box}_v{target}_") and s not in set(stems)]
            cube_total += len(stems)
            if line[-1] != "CERTIFIED" or int(line[5]) != len(stems) or int(line[6]) != len(stems) or int(line[7]) != 0:
                bad.append(f"summary says {line[5]} formulas {line[6]} verified {line[7]} unknown {line[-1]}, expected {len(stems)}")
            if bad:
                failures += 1
                print(f"k={k} T={threshold} box={box} target={target}: {len(bad)} problems, e.g. {bad[:3]}")
            else:
                print(f"k={k} T={threshold} box={box} target={target}: all {len(stems)} cubes UNSAT and VERIFIED"
                      f"{' (extra stems: ' + str(len(extra)) + ')' if extra else ''}")
            checked_thresholds += 1
        print(f"k={k}: {checked_thresholds} thresholds up to T={last_threshold} checked, {cube_total} cubes")
    print("DRAT LOG CHECK", "FAIL" if failures else "PASS")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
