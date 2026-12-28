import argparse
import csv
import glob
import os
import re
import sys


def prime_count(n):
    return sum(1 for p in range(2, n + 1) if all(p % d for d in range(2, int(p**0.5) + 1)))


def read_claim(path):
    fields = {}
    with open(path) as handle:
        for line in handle:
            key, _, rest = line.partition(" ")
            if key in ("n", "r", "M") and key not in fields:
                fields[key] = int(rest.split()[0])
    return fields


def check_passed(check_dir, name, n, r, M):
    path = os.path.join(check_dir, name)
    if not os.path.exists(path):
        return False
    with open(path) as handle:
        first = handle.readline().split()
    return first[:1] == ["PASS"] and f"n={n}" in first and f"r={r}" in first and f"M={M}" in first


def load_rows(directory, check_dir=None):
    values = {}
    problems = []
    for path in glob.glob(os.path.join(directory, "n*_r*.txt")):
        match = re.search(r"n(\d+)_r(\d+)\.txt$", path)
        if not match:
            continue
        fields = read_claim(path)
        name = os.path.basename(path)
        if set(fields) != {"n", "r", "M"}:
            problems.append(f"{name}: missing n, r or M")
            continue
        n, r, M = fields["n"], fields["r"], fields["M"]
        if (n, r) != (int(match.group(1)), int(match.group(2))):
            problems.append(f"{name}: contents say n={n} r={r}")
            continue
        if check_dir is not None and not check_passed(check_dir, name, n, r, M):
            problems.append(f"{name}: no PASS report with the same n, r and M in {check_dir}")
            continue
        values[(n, r)] = M
    rows = {}
    for n in sorted({n for n, _ in values}):
        pi = prime_count(n)
        row = []
        r = 0
        while (n, r) in values:
            row.append(values[(n, r)])
            if values[(n, r)] <= pi:
                break
            r += 1
        if not row or row[-1] > pi:
            problems.append(f"n={n}: row incomplete (have r=0..{len(row) - 1})")
            continue
        extra = sorted(r for m, r in values if m == n and r >= len(row))
        if extra:
            problems.append(f"n={n}: files beyond the end of the row: r={extra}")
        rows[n] = row
    return rows, problems


def formula_r(n):
    primes = [p for p in range(2, n + 1) if all(p % d for d in range(2, int(p**0.5) + 1))]
    s = sum(1 for p in primes if p * p <= n)
    candidates = [2 * s + 1] + [prime_count(n // primes[i - 1]) + i - 1 for i in range(1, s + 1)]
    return min(candidates)


def f_value(row, k):
    return next(r for r, m in enumerate(row) if m < k)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("directory")
    parser.add_argument("--balsa", required=True)
    parser.add_argument("--oeis", required=True)
    parser.add_argument("--f-table")
    parser.add_argument("--check-dir")
    args = parser.parse_args()
    rows, problems = load_rows(args.directory, args.check_dir)
    if args.f_table:
        with open(args.f_table, "w") as handle:
            handle.write("# n pi(n) | f(k,n) for k = pi(n)+1, ..., n   (f(k,n) = min{r >= 0 : M_r(n) < k})\n")
            for n, row in rows.items():
                pi = prime_count(n)
                values = [f_value(row, k) for k in range(pi + 1, n + 1)]
                handle.write(f"{n} {pi} | {' '.join(map(str, values))}\n")
    for problem in problems:
        print("ROW-PROBLEM", problem)
    print("n pi | M_0(n) M_1(n) ... (row ends at the first r with M_r(n) <= pi(n))")
    for n, row in rows.items():
        print(f"{n} {prime_count(n)} | {' '.join(map(str, row))}")
    disagreements = 0
    compared = 0
    with open(args.balsa) as handle:
        reader = csv.reader(handle)
        header = next(reader)
        for record in reader:
            n = int(record[0])
            if n not in rows:
                continue
            pi = int(record[1])
            if pi != prime_count(n):
                print(f"BALSA pi mismatch n={n}")
            theirs = [int(x) for x in record[2:6]]
            ours = [f_value(rows[n], pi + j) for j in range(1, 5)]
            compared += 4
            if theirs != ours:
                disagreements += 1
                print(f"DISAGREE-BALSA n={n} columns={header[2:6]} theirs={theirs} ours={ours}")
            if int(record[6]) != formula_r(n):
                print(f"NOTE-BALSA n={n}: their R(n) column says {record[6]}, the formula R(n) gives {formula_r(n)}")
    print(f"Balsa: compared {compared} f-cells, {disagreements} rows disagree")
    disagreements = 0
    compared = 0
    with open(args.oeis) as handle:
        for line in handle:
            if line.startswith("#") or not line.strip():
                continue
            n, value = map(int, line.split())
            if n not in rows:
                continue
            compared += 1
            ours = f_value(rows[n], prime_count(n) + 1)
            if ours != value:
                disagreements += 1
                print(f"DISAGREE-OEIS n={n} A400042={value} ours={ours}")
    print(f"OEIS A400042: compared {compared} terms, {disagreements} disagree")
    exceptions = [(n, f_value(row, prime_count(n) + 1), formula_r(n)) for n, row in rows.items()
                  if f_value(row, prime_count(n) + 1) != formula_r(n)]
    print(f"f(pi+1,n) vs R(n) = min(2s+1, min_i pi(n/p_i)+i-1): {len(rows) - len(exceptions)} equal, "
          f"exceptions (n, f, R): {exceptions}")


if __name__ == "__main__":
    main()
