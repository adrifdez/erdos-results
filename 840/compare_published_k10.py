import csv
import sys
from math import comb
from pathlib import Path


def load_column(data_dir, k):
    rows = {}
    for line in (Path(data_dir) / f"k{k}.txt").read_text().split("\n"):
        fields = line.split()
        if fields:
            rows[int(fields[0])] = (int(fields[1]), int(fields[-1]))
    return rows


def compare_column(data_dir, column_csv):
    rows = load_column(data_dir, 10)
    problems, checked = [], 0
    for record in csv.DictReader(open(column_csv)):
        n = int(record["n"])
        value = max(rows[d][0] for d in rows if d <= n - 1)
        maximizers = sum(rows[d][1] * (n - d) for d in rows if d <= n - 1 and rows[d][0] == value)
        checked += 1
        if (value, maximizers) != (int(record["s_10_n"]), int(record["maximizers"])):
            problems.append(f"n={n}: ours {value} ({maximizers}), published {record['s_10_n']} ({record['maximizers']})")
    return checked, problems


def compare_diameters(data_dir, diameters_csv):
    problems, checked = [], 0
    for record in csv.DictReader(open(diameters_csv)):
        k, loss = int(record["k"]), int(record["loss_d"])
        rows = load_column(data_dir, k)
        least = min(d for d in rows if rows[d][0] >= comb(k + 1, 2) - loss)
        checked += 1
        if least != int(record["diameter_at_most_d"]):
            problems.append(f"k={k} L={loss}: ours {least}, published {record['diameter_at_most_d']}")
    return checked, problems


def main():
    data_dir, column_csv, diameters_csv = sys.argv[1:4]
    column_checked, column_problems = compare_column(data_dir, column_csv)
    diameter_checked, diameter_problems = compare_diameters(data_dir, diameters_csv)
    print(f"s(10, n) and its maximizers (A within [1, n], translates counted): {column_checked} values of n compared, {len(column_problems)} differences")
    print(f"least diameter with loss at most L: {diameter_checked} pairs (k, L) compared, {len(diameter_problems)} differences")
    for problem in column_problems + diameter_problems:
        print("DIFFERENCE", problem)
    sys.exit(1 if column_problems or diameter_problems else 0)


if __name__ == "__main__":
    main()
