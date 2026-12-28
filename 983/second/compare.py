import csv
import os
import re
import sys

A400042 = [0, 0, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5]


def is_prime(p):
    return p >= 2 and all(p % d for d in range(2, int(p ** 0.5) + 1))


def prime_count(n):
    return sum(1 for p in range(2, n + 1) if is_prime(p))


def load_table(out_dir):
    table = {}
    for name in sorted(os.listdir(out_dir)):
        match = re.fullmatch(r"n(\d+)\.txt", name)
        if not match:
            continue
        values = {}
        with open(os.path.join(out_dir, name)) as handle:
            for line in handle:
                parts = line.split()
                values[int(parts[1])] = int(parts[2])
        table[int(match.group(1))] = values
    return table


def f_from_program(n, values, k, allow_zero):
    if allow_zero and k == n:
        return 0
    r = 1
    while values.get(r, -1) >= k:
        r += 1
    if r not in values:
        raise ValueError(f"row r={r} missing for n={n}")
    return r


def main():
    out_dir, brute_path, balsa_path = sys.argv[1], sys.argv[2], sys.argv[3]
    table = load_table(out_dir)
    problems = 0

    brute_ns = []
    with open(brute_path) as handle:
        for line in handle:
            if not line.startswith("n="):
                continue
            fields = dict(item.split("=", 1) for item in line.split())
            n = int(fields["n"])
            pi_n = int(fields["pi"])
            brute_m = [int(x) for x in fields["M"].split(",")]
            brute_f = [int(x) for x in fields["f"].split(",")]
            brute_f0 = [int(x) for x in fields["f_r0"].split(",")]
            values = table[n]
            for r, value in values.items():
                if brute_m[r - 1] != value:
                    problems += 1
                    print(f"brute M mismatch n={n} r={r}: brute {brute_m[r - 1]} program {value}")
            for index, k in enumerate(range(pi_n + 1, n + 1)):
                if brute_f[index] != f_from_program(n, values, k, False):
                    problems += 1
                    print(f"brute f mismatch n={n} k={k}")
                if brute_f0[index] != f_from_program(n, values, k, True):
                    problems += 1
                    print(f"brute f_r0 mismatch n={n} k={k}")
            brute_ns.append(n)
    print(f"brute: compared n = {min(brute_ns)}..{max(brute_ns)}")

    for n, expected in zip(range(2, 29), A400042):
        got = f_from_program(n, table[n], prime_count(n) + 1, True)
        if got != expected:
            problems += 1
            print(f"A400042 mismatch n={n}: OEIS {expected} program {got}")
    print("A400042: compared n = 2..28 (r >= 0 convention)")

    compared = 0
    stale_r_column = []
    with open(balsa_path, newline="") as handle:
        reader = csv.reader(handle)
        next(reader)
        for row in reader:
            n, pi_n = int(row[0]), int(row[1])
            if n not in table:
                continue
            if pi_n != prime_count(n):
                problems += 1
                print(f"Balsa pi mismatch n={n}")
            for t in range(1, 5):
                got = f_from_program(n, table[n], pi_n + t, False)
                if got != int(row[1 + t]):
                    problems += 1
                    print(f"Balsa mismatch n={n} k=pi+{t}: Balsa {row[1 + t]} program {got}")
                compared += 1
            if int(row[6]) != f_from_program(n, table[n], pi_n + 1, False):
                stale_r_column.append(n)
    print(f"Balsa: compared {compared} cells; its R(n) column differs from f(pi+1,n) at {stale_r_column}")

    formula_mismatches = []
    for n in sorted(table):
        small = [p for p in range(2, n + 1) if is_prime(p) and p * p <= n]
        formula = min([2 * len(small) + 1] + [prime_count(n // p) + i for i, p in enumerate(small)])
        if formula != f_from_program(n, table[n], prime_count(n) + 1, False):
            formula_mismatches.append(n)
    print(f"formula R(n) for f(pi+1,n): compared n = {min(table)}..{max(table)}, differs at {formula_mismatches}")
    print(f"total disagreements with brute, A400042 and Balsa: {problems}")


if __name__ == "__main__":
    main()
