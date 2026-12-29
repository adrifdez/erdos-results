import sys
from itertools import product


def readDissection(path):
    with open(path) as f:
        header = f.readline().split()
        if len(header) != 3:
            raise ValueError("bad header")
        dimension, side, size = map(int, header)
        cubes = []
        for line in f:
            parts = line.split()
            if not parts:
                continue
            if len(parts) != dimension + 1:
                raise ValueError("malformed cube line")
            numbers = list(map(int, parts))
            cubes.append((tuple(numbers[:dimension]), numbers[dimension]))
    return dimension, side, size, cubes


def cellCheck(dimension, side, cubes):
    cover = bytearray(side ** dimension)
    strides = [side ** (dimension - 1 - i) for i in range(dimension)]
    for origin, length in cubes:
        zeros = bytes(length)
        ones = b"\x01" * length
        for prefix in product(*(range(c, c + length) for c in origin[:-1])):
            base = sum(p * s for p, s in zip(prefix, strides)) + origin[-1]
            if cover[base:base + length] != zeros:
                return "overlap: a cell is covered twice"
            cover[base:base + length] = ones
    if cover.count(0):
        return "gap: some cell is not covered"
    return None


def checkFile(path, residue, maxCells):
    try:
        dimension, side, size, cubes = readDissection(path)
    except (OSError, ValueError) as error:
        return False, f"FAIL {error}"
    modulus = 2 ** dimension - 1
    if len(cubes) != size:
        return False, f"FAIL size: {len(cubes)} cube lines, header says {size}"
    if residue is not None and size % modulus != residue:
        return False, f"FAIL residue: size {size} is {size % modulus} mod {modulus}, stated {residue}"
    for origin, length in cubes:
        if length < 1 or any(c < 0 or c + length > side for c in origin):
            return False, "FAIL outside: cube leaves [0, s)^n"
    if sum(length ** dimension for _, length in cubes) != side ** dimension:
        return False, "FAIL volume: the cubes' volumes do not sum to s^n"
    if side ** dimension > maxCells:
        return None, f"SKIPPED cells (grid {side}^{dimension} too large), inside and volume OK, size {size}"
    problem = cellCheck(dimension, side, cubes)
    if problem:
        return False, f"FAIL {problem}"
    return True, f"OK cell by cell, side {side}, size {size}"


def checkDirectory(dimension, directory, maxCells):
    modulus = 2 ** dimension - 1
    stated = {}
    failures = skipped = 0
    with open(f"{directory}/summary.txt") as f:
        for line in f:
            if not line.split():
                continue
            r, size, side = map(int, line.split())
            if r in stated or not 0 <= r < modulus:
                print(f"{directory}: FAIL summary: class {r} out of range or repeated")
                failures += 1
            stated[r] = (size, side)
    worst = 0
    for r in range(modulus):
        if r not in stated:
            print(f"{directory}: FAIL missing class {r}")
            failures += 1
            continue
        path = f"{directory}/r{r}.txt"
        ok, message = checkFile(path, r, maxCells)
        if ok is not False:
            with open(path) as f:
                header = tuple(map(int, f.readline().split()))
            if header != (dimension, stated[r][1], stated[r][0]):
                ok, message = False, "FAIL header does not match the summary"
        print(f"{path}: {message}", flush=True)
        if ok is False:
            failures += 1
        elif ok is None:
            skipped += 1
        worst = max(worst, stated[r][0])
    if failures:
        print(f"FAILED: {failures} classes rejected")
        return False
    print(f"ALL OK: dimension {dimension}, {modulus} classes ({skipped} without the cell check), "
          f"worst size {worst}, c({dimension}) <= {worst - modulus + 1}")
    return True


def main():
    if sys.argv[1] == "file":
        ok, message = checkFile(sys.argv[2], int(sys.argv[3]), int(float(sys.argv[4])) if len(sys.argv) > 4 else 2 ** 26)
        print(f"{sys.argv[2]}: {message}")
        sys.exit(0 if ok else 1)
    maxCells = int(float(sys.argv[3])) if len(sys.argv) > 3 else 2 ** 26
    sys.exit(0 if checkDirectory(int(sys.argv[1]), sys.argv[2], maxCells) else 1)


main()
