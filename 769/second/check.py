import sys
from pathlib import Path


def read_numbers(path):
    rows = []
    for line in Path(path).read_text().splitlines():
        parts = line.split()
        if parts:
            rows.append([int(p) for p in parts])
    return rows


def disjoint_by_sweep(cubes, n):
    ordered = sorted(cubes, key=lambda c: c[0])
    for i, first in enumerate(ordered):
        first_end = first[0] + first[n]
        for second in ordered[i + 1:]:
            if second[0] >= first_end:
                break
            if all(
                second[a] < first[a] + first[n] and first[a] < second[a] + second[n]
                for a in range(1, n)
            ):
                return False
    return True


def covered_once_by_cells(cubes, n, side):
    counts = bytearray(side ** n)
    strides = [side ** (n - 1 - a) for a in range(n)]

    def paint(axis, base, cube):
        if axis == n:
            counts[base] += 1
            return
        for x in range(cube[axis], cube[axis] + cube[n]):
            paint(axis + 1, base + x * strides[axis], cube)

    for cube in cubes:
        paint(0, 0, cube)
    return all(c == 1 for c in counts)


def verify(path, n, residue, size, side, cell_limit):
    rows = read_numbers(path)
    if rows and len(rows[0]) == 3 and size is None:
        size, side = rows[0][2], rows[0][1]
    if not rows or rows[0] != [n, side, size]:
        return "header differs from summary"
    cubes = rows[1:]
    if len(cubes) != size:
        return "line count differs from size"
    modulus = 2 ** n - 1
    if size % modulus != residue:
        return "wrong residue"
    volume = 0
    for cube in cubes:
        if len(cube) != n + 1:
            return "malformed cube line"
        t = cube[n]
        if t < 1 or any(x < 0 or x + t > side for x in cube[:n]):
            return "cube outside the big cube"
        volume += t ** n
    if volume != side ** n:
        return "total volume differs from side^n"
    if not disjoint_by_sweep(cubes, n):
        return "two cubes overlap"
    if side ** n <= cell_limit and not covered_once_by_cells(cubes, n, side):
        return "cell painting found a cell not covered exactly once"
    return None


def main():
    if sys.argv[1] == "--file":
        path, n, residue = Path(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
        problem = verify(path, n, residue, None, None, int(sys.argv[5]) if len(sys.argv) > 5 else 2_000_000)
        print(f"FAIL {path} {problem}" if problem else f"OK {path}")
        return 1 if problem else 0
    directory, n = Path(sys.argv[1]), int(sys.argv[2])
    cell_limit = int(sys.argv[3]) if len(sys.argv) > 3 else 2_000_000
    modulus = 2 ** n - 1
    entries = {}
    for row in read_numbers(directory / "summary.txt"):
        if len(row) != 3 or row[0] in entries or not 0 <= row[0] < modulus:
            print("FAIL malformed summary")
            return 1
        entries[row[0]] = (row[1], row[2])
    if len(entries) != modulus:
        print("FAIL summary does not list every residue")
        return 1
    failed = False
    for residue in sorted(entries):
        size, side = entries[residue]
        problem = verify(directory / f"r{residue}.txt", n, residue, size, side, cell_limit)
        if problem:
            failed = True
            print(f"FAIL r={residue} {problem}")
        else:
            print(f"OK r={residue} size={size} s={side}")
    if failed:
        print("RESULT FAIL")
        return 1
    worst = max(size for size, _ in entries.values())
    print(f"RESULT OK n={n} worst={worst} bound={worst - modulus + 1}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
