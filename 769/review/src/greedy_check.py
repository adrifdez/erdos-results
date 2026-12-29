import itertools
import sys


def read_cubes(path, dim):
    with open(path, "rb") as handle:
        raw = handle.read()
    if not raw.endswith(b"\n"):
        raise ValueError("missing final newline")
    lines = raw[:-1].split(b"\n")
    header = lines[0].split()
    if len(header) != 3:
        raise ValueError("bad header")
    header_dim, box, size = (int(token) for token in header)
    if header_dim != dim:
        raise ValueError("dimension mismatch")
    cubes = []
    for number, line in enumerate(lines[1:], start=2):
        tokens = line.split()
        if len(tokens) != dim + 1:
            raise ValueError(f"line {number}: {len(tokens)} fields")
        values = tuple(int(token) for token in tokens)
        cubes.append(values)
    return box, size, cubes


def verify(path, dim, expected_residue):
    modulus = 2**dim - 1
    box, size, cubes = read_cubes(path, dim)
    problems = []
    if len(cubes) != size:
        problems.append(f"count {len(cubes)} != header {size}")
    if size % modulus != expected_residue:
        problems.append(f"residue {size % modulus} != {expected_residue}")
    for values in cubes:
        side = values[dim]
        if side < 1 or any(c < 0 or c + side > box for c in values[:dim]):
            problems.append(f"outside {values}")
            return problems, box, size
    stride = [box ** (dim - 1 - i) for i in range(dim)]
    run_offsets = {}
    ordered = sorted(cubes, key=lambda v: v[:dim])
    grid = bytearray(box**dim)
    cursor = 0
    for values in ordered:
        side = values[dim]
        corner_index = sum(c * w for c, w in zip(values[:dim], stride))
        first_free = grid.find(0, cursor)
        if first_free != corner_index:
            problems.append(f"greedy order broken at {values}: first free cell {first_free}")
            return problems, box, size
        cursor = first_free
        if side not in run_offsets:
            run_offsets[side] = [
                sum(o * w for o, w in zip(prefix, stride[:-1]))
                for prefix in itertools.product(range(side), repeat=dim - 1)
            ]
        empty = bytes(side)
        full = b"\x01" * side
        for rel in run_offsets[side]:
            start = corner_index + rel
            if grid[start:start + side] != empty:
                problems.append(f"overlap at {values}")
                return problems, box, size
            grid[start:start + side] = full
    if grid.find(0) != -1:
        problems.append(f"gap at cell {grid.find(0)}")
    return problems, box, size


def main():
    path, dim, expected_residue = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    try:
        problems, box, size = verify(path, dim, expected_residue)
    except ValueError as error:
        print(f"FAIL {path} parse: {error}")
        return 1
    status = "PASS" if not problems else "FAIL"
    print(f"{status} {path} n={dim} s={box} size={size} residue={size % (2**dim - 1)} {'; '.join(problems)}".rstrip())
    return 0 if not problems else 1


if __name__ == "__main__":
    sys.exit(main())
