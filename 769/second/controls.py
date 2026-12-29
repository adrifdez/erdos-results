import sys
from pathlib import Path


def load(path):
    lines = Path(path).read_text().split("\n")
    header = [int(v) for v in lines[0].split()]
    cubes = [[int(v) for v in line.split()] for line in lines[1:] if line.strip()]
    return header, cubes


def save(path, n, side, cubes):
    body = "\n".join(" ".join(str(v) for v in cube) for cube in cubes)
    Path(path).write_text(f"{n} {side} {len(cubes)}\n{body}\n")


def pick_cube(cubes, n, smallest=False):
    order = sorted(range(len(cubes)), key=lambda i: cubes[i][n], reverse=not smallest)
    return order[len(order) // 3]


def main():
    source, n, residue, target = Path(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), Path(sys.argv[4])
    modulus = 2 ** n - 1
    target.mkdir(parents=True, exist_ok=True)
    (n_header, side, size), cubes = load(source)
    assert n_header == n and size == len(cubes)
    manifest = []

    save(target / "original.txt", n, side, cubes)
    manifest.append(("original.txt", residue, "pass"))

    shifted = [list(c) for c in cubes]
    i = pick_cube(shifted, n)
    t = shifted[i][n]
    shifted[i][0] += 1 if shifted[i][0] + t + 1 <= side else -1
    save(target / "shifted.txt", n, side, shifted)
    manifest.append(("shifted.txt", residue, "fail"))

    removed = pick_cube(cubes, n, smallest=True)
    missing = [list(c) for k, c in enumerate(cubes) if k != removed]
    save(target / "missing.txt", n, side, missing)
    manifest.append(("missing.txt", len(missing) % modulus, "fail"))

    missing_line = target / "missing_keep_header.txt"
    text = (target / "missing.txt").read_text().split("\n", 1)
    missing_line.write_text(f"{n} {side} {size}\n{text[1]}")
    manifest.append(("missing_keep_header.txt", residue, "fail"))

    save(target / "wrong_residue.txt", n, side, cubes)
    manifest.append(("wrong_residue.txt", (residue + 1) % modulus, "fail"))

    duplicated = [list(c) for c in cubes] + [list(cubes[pick_cube(cubes, n, smallest=True)])]
    save(target / "duplicated.txt", n, side, duplicated)
    manifest.append(("duplicated.txt", len(duplicated) % modulus, "fail"))

    outside = [list(c) for c in cubes]
    j = pick_cube(outside, n, smallest=True)
    outside[j][n - 1] = side - outside[j][n] + 1
    save(target / "outside.txt", n, side, outside)
    manifest.append(("outside.txt", residue, "fail"))

    moved = [list(c) for c in cubes]
    a = pick_cube(moved, n, smallest=True)
    b = next(k for k in range(len(moved)) if k != a and moved[k][n] == moved[a][n] and moved[k][:n] != moved[a][:n])
    moved[a][:n] = moved[b][:n]
    save(target / "moved_onto_twin.txt", n, side, moved)
    manifest.append(("moved_onto_twin.txt", residue, "fail"))

    (target / "manifest.txt").write_text("".join(f"{name} {r} {expect}\n" for name, r, expect in manifest))


if __name__ == "__main__":
    main()
