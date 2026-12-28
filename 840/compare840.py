import argparse
import sys
from math import comb
from pathlib import Path


def sumset_size(elements):
    return len({a + b for a in elements for b in elements})


def read_rows(path, k):
    rows = {}
    for line in Path(path).read_text().split("\n"):
        fields = line.split()
        if not fields:
            continue
        fields = [field for field in fields if field != "witness"]
        diameter, value = int(fields[0]), int(fields[1])
        witness = [int(x) for x in fields[2:2 + k]]
        count = fields[2 + k] if len(fields) > 2 + k else "-"
        rows[diameter] = (value, witness, count)
    return rows


def witness_problems(diameter, value, witness, k):
    problems = []
    if len(witness) != k or len(set(witness)) != k:
        problems.append("witness does not have k distinct elements")
    if min(witness) != 0 or max(witness) != diameter:
        problems.append("witness does not span [0, D]")
    if sumset_size(witness) != value:
        problems.append(f"witness has |A+A| = {sumset_size(witness)}")
    return problems


def column_thresholds(rows, k):
    thresholds = []
    best = 0
    for diameter in sorted(rows):
        value = rows[diameter][0]
        if value > best:
            best = value
            thresholds.append((value, diameter + 1, rows[diameter][2]))
    return thresholds


def compare_column(first_dir, second_dir, k):
    first = read_rows(Path(first_dir) / f"k{k}.txt", k)
    second = read_rows(Path(second_dir) / f"k{k}.txt", k)
    expected = set(range(k - 1, golomb_length(first, second, k) + 1))
    problems = []
    for name, rows in (("first", first), ("second", second)):
        missing = expected - set(rows)
        if missing:
            problems.append(f"k={k}: {name} lacks D = {sorted(missing)}")
        for diameter, (value, witness, _) in rows.items():
            for problem in witness_problems(diameter, value, witness, k):
                problems.append(f"k={k} D={diameter}: {name} {problem}")
    counts_compared = 0
    for diameter in sorted(set(first) & set(second)):
        first_value, _, first_count = first[diameter]
        second_value, _, second_count = second[diameter]
        if first_value != second_value:
            problems.append(f"k={k} D={diameter}: g differs, {first_value} vs {second_value}")
        if first_count != "-" and second_count != "-":
            counts_compared += 1
            if first_count != second_count:
                problems.append(f"k={k} D={diameter}: count differs, {first_count} vs {second_count}")
    top = max(value for value, _, _ in first.values())
    if top != comb(k + 1, 2):
        problems.append(f"k={k}: first never reaches C(k+1,2)")
    return first, second, problems, counts_compared


def golomb_length(first, second, k):
    saturated = [d for d, row in {**second, **first}.items() if row[0] == comb(k + 1, 2)]
    return min(saturated) if saturated else max(max(first), max(second))


def minimal_diameters(rows, k, losses):
    full = comb(k + 1, 2)
    return [min(d for d, row in rows.items() if row[0] >= full - loss) for loss in losses]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("first_dir")
    parser.add_argument("second_dir")
    parser.add_argument("--marks", default="10,11,12,13")
    args = parser.parse_args()
    all_problems = []
    for k in [int(x) for x in args.marks.split(",")]:
        first, second, problems, counts_compared = compare_column(args.first_dir, args.second_dir, k)
        all_problems += problems
        shared = sorted(set(first) & set(second))
        print(f"k={k}: D {shared[0]}..{shared[-1]}, {len(shared)} shared diameters, {counts_compared} counts compared, {len(problems)} problems")
        thresholds = column_thresholds(first, k)
        print(f"k={k} thresholds v->n(count): " + " ".join(f"{v}->{n}({c})" for v, n, c in thresholds))
        losses = range(0, 7)
        print(f"k={k} least diameter for loss <= L, L = 0..6: " + " ".join(str(d) for d in minimal_diameters(first, k, losses)))
    for problem in all_problems:
        print("PROBLEM", problem)
    print("RESULT", "EQUAL" if not all_problems else f"{len(all_problems)} PROBLEMS")
    sys.exit(1 if all_problems else 0)


if __name__ == "__main__":
    main()
