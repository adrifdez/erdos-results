import csv
import glob
import os
import sys


def sieve(limit):
    flags = [True] * (limit + 1)
    flags[0] = flags[1] = False
    for i in range(2, int(limit ** 0.5) + 1):
        if flags[i]:
            for j in range(i * i, limit + 1, i):
                flags[j] = False
    return [i for i, f in enumerate(flags) if f]


PRIMES = sieve(1000)


def pi(x):
    return sum(1 for p in PRIMES if p <= x)


def read_first(directory):
    values = {}
    for path in glob.glob(os.path.join(directory, "n*_r*.txt")):
        data = {}
        with open(path) as handle:
            for line in handle:
                parts = line.split()
                if parts and parts[0] in ("n", "r", "M"):
                    data[parts[0]] = int(parts[1])
        name = os.path.basename(path)
        if name != f"n{data['n']:03d}_r{data['r']:02d}.txt":
            print("NAME-MISMATCH", name, data)
        values[(data["n"], data["r"])] = data["M"]
    return values


def read_second(directory):
    values = {}
    for path in glob.glob(os.path.join(directory, "n*.txt")):
        with open(path) as handle:
            for line in handle:
                head = line.split()
                if len(head) >= 3:
                    values[(int(head[0]), int(head[1]))] = int(head[2])
    return values


def build_rows(values, start_r):
    rows = {}
    for n in sorted({n for n, _ in values}):
        row = {}
        r = start_r
        while (n, r) in values:
            row[r] = values[(n, r)]
            if values[(n, r)] <= pi(n):
                break
            r += 1
        complete = bool(row) and row[max(row)] <= pi(n)
        extra = [r for (m, r) in values if m == n and r not in row]
        rows[n] = (row, complete, extra)
    return rows


def f_value(row, k, start_r):
    r = start_r
    while r in row:
        if row[r] < k:
            return r
        r += 1
    return None


def closed_formula(n):
    small = [p for p in PRIMES if p * p <= n]
    s = len(small)
    return min([2 * s + 1] + [pi(n // small[i - 1]) + i - 1 for i in range(1, s + 1)])


def main():
    first_dir, second_dir, balsa_csv, oeis_file = sys.argv[1:5]
    first = read_first(first_dir)
    second = read_second(second_dir)
    first_rows = build_rows(first, 0)
    second_rows = build_rows(second, 1)
    for label, rows in (("first", first_rows), ("second", second_rows)):
        incomplete = [n for n, (row, complete, extra) in rows.items() if not complete]
        extras = [(n, extra) for n, (row, complete, extra) in rows.items() if extra]
        print(f"{label}: n range {min(rows)}..{max(rows)}, {len(rows)} rows, incomplete={incomplete}, extra files={extras}")
    zero_rule = [n for n in first_rows if first.get((n, 0)) != n - 1]
    print(f"first: rows where M_0(n) != n-1: {zero_rule}")
    shared = sorted(set(first) & set(second))
    disagreements = [(key, first[key], second[key]) for key in shared if first[key] != second[key]]
    print(f"first vs second: {len(shared)} shared (n,r), disagreements={disagreements}")
    only_first = sorted(key for key in first if key not in second and key[1] >= 1 and key[0] <= max(n for n, _ in second))
    print(f"(n,r) with r>=1 in first but not in second (n within second's range): {only_first[:20]}{'...' if len(only_first) > 20 else ''} count={len(only_first)}")
    f_first = {}
    for n, (row, complete, extra) in first_rows.items():
        for k in range(pi(n) + 1, n + 1):
            f_first[(k, n)] = f_value(row, k, 0)
    f_second = {}
    for n, (row, complete, extra) in second_rows.items():
        for k in range(pi(n) + 1, n + 1):
            f_second[(k, n)] = f_value(row, k, 1)
    shared_f = sorted(set(f_first) & set(f_second))
    differ = [(key, f_first[key], f_second[key]) for key in shared_f if f_first[key] != f_second[key]]
    only_k_equal_n = all(k == n and a == 0 for (k, n), a, b in differ)
    print(f"f first(r>=0) vs second(r>=1): {len(shared_f)} shared, {len(differ)} differ, all differences at k=n with f=0: {only_k_equal_n}")
    oeis = []
    with open(oeis_file) as handle:
        for line in handle:
            if line.startswith("#") or not line.strip():
                continue
            n, value = map(int, line.split())
            oeis.append((n, value))
    bad = [(n, v, f_first.get((pi(n) + 1, n))) for n, v in oeis if f_first.get((pi(n) + 1, n)) != v]
    print(f"A400042: {len(oeis)} terms n={oeis[0][0]}..{oeis[-1][0]}, mismatches={bad}")
    compared = 0
    mismatches = []
    stale_r = []
    with open(balsa_csv) as handle:
        reader = csv.reader(handle)
        header = next(reader)
        for record in reader:
            n = int(record[0])
            if int(record[1]) != pi(n):
                mismatches.append(("pi", n))
            for t in range(1, 5):
                theirs = int(record[1 + t])
                ours = f_first.get((pi(n) + t, n))
                compared += 1
                if theirs != ours:
                    mismatches.append((n, t, theirs, ours))
            if int(record[6]) != closed_formula(n):
                stale_r.append((n, int(record[6]), closed_formula(n)))
    print(f"Balsa: header={header}, cells compared={compared}, mismatches={mismatches}, R column != formula at {stale_r}")
    formula_bad = []
    for n in sorted(first_rows):
        if n < 4:
            continue
        if f_first[(pi(n) + 1, n)] != closed_formula(n):
            formula_bad.append((n, f_first[(pi(n) + 1, n)], closed_formula(n)))
    print(f"R(n) vs f(pi+1,n), 4<=n<={max(first_rows)}: mismatches={formula_bad}")
    formula_bad2 = []
    for n in sorted(second_rows):
        if n < 4:
            continue
        if f_second[(pi(n) + 1, n)] != closed_formula(n):
            formula_bad2.append((n, f_second[(pi(n) + 1, n)], closed_formula(n)))
    print(f"R(n) vs second f(pi+1,n), 4<=n<={max(second_rows)}: mismatches={formula_bad2}")
    print("small n: " + "; ".join(f"n={n} f(pi+1)={f_first[(pi(n) + 1, n)]} R={closed_formula(n)}" for n in (2, 3, 4, 5)))
    for n in (40, 60, 80, 100, 120):
        row, _, _ = first_rows[n]
        print(f"row n={n}: {[row[r] for r in sorted(row)]}")


if __name__ == "__main__":
    main()
