import re
import sys
from math import factorial
from pathlib import Path


def published(path):
    rows = {}
    for line in Path(path).read_text().split("\n"):
        if line.strip():
            value, indices = line.split()
            rows[int(value)] = tuple(int(i) for i in indices.split(","))
    return rows


def found(directory, last):
    rows = {}
    complete = set()
    for n in range(1, last + 1):
        text = (Path(directory) / f"n{n}.txt").read_text()
        if re.search(rf"^RESULT N={n} .* inconsistent=0 ", text, re.M):
            complete.add(n)
        for match in re.finditer(r"^HIT N=(\d+) m=(\d+) S=([\d,]+)$", text, re.M):
            rows[int(match.group(2))] = (int(match.group(1)), tuple(int(i) for i in match.group(3).split(",")))
    return rows, complete


def main(published_path, directory, last):
    expected = published(published_path)
    rows, complete = found(directory, last)
    ok = complete == set(range(1, last + 1))
    print(f"complete runs {len(complete)} of {last}")
    for value, (n, indices) in sorted(rows.items()):
        sums_right = sum(factorial(i) for i in indices) == value and max(indices) == n
        listed = expected.get(value) == indices
        ok = ok and sums_right and listed
        print(f"{value} N={n} S={','.join(map(str, indices))} sum_ok={sums_right} published={listed}")
    missing = sorted(set(expected) - set(rows))
    ok = ok and not missing and len(rows) == len(expected)
    print(f"found {len(rows)} published {len(expected)} missing {missing}")
    print("PASS" if ok else "FAIL")
    return ok


if __name__ == "__main__":
    sys.exit(0 if main(sys.argv[1], sys.argv[2], int(sys.argv[3])) else 1)
