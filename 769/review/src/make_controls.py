import os
import random
import sys


def load(path):
    with open(path) as handle:
        lines = handle.read().split("\n")
    header = [int(v) for v in lines[0].split()]
    cubes = [[int(v) for v in line.split()] for line in lines[1:] if line.strip()]
    return header, cubes


def dump(path, header, cubes, raw_tail=""):
    with open(path, "w") as handle:
        handle.write(" ".join(map(str, header)) + "\n")
        for cube in cubes:
            handle.write(" ".join(map(str, cube)) + "\n")
        handle.write(raw_tail)


def pick(cubes, rng, predicate):
    candidates = [i for i, c in enumerate(cubes) if predicate(c)]
    return rng.choice(candidates)


def build(source, dim, residue, out_dir, tag, rng, manifest):
    header, cubes = load(source)
    box = header[1]
    modulus = 2**dim - 1

    def emit(name, new_header, new_cubes, expected_residue, expect, tail=""):
        path = os.path.join(out_dir, f"{tag}_{name}.txt")
        dump(path, new_header, new_cubes, tail)
        manifest.append((path, dim, expected_residue, expect, name))

    emit("identity", header, cubes, residue, "PASS")

    i = pick(cubes, rng, lambda c: c[dim] % 2 == 0)
    split = [row[:] for row in cubes]
    big = split.pop(i)
    half = big[dim] // 2
    if big[dim] % 2 == 0:
        for mask in range(2**dim):
            split.append([big[k] + half * ((mask >> k) & 1) for k in range(dim)] + [half])
        emit("positive_split_into_2n", [dim, box, header[2] + modulus], split, residue, "PASS")

    i = pick(cubes, rng, lambda c: c[0] + c[dim] < box)
    shifted = [row[:] for row in cubes]
    shifted[i][0] += 1
    emit("shift_x1_by_one", header, shifted, residue, "FAIL")

    i = pick(cubes, rng, lambda c: c[dim - 1] + c[dim] < box)
    shifted_last = [row[:] for row in cubes]
    shifted_last[i][dim - 1] += 1
    emit("shift_last_axis_by_one", header, shifted_last, residue, "FAIL")

    i = pick(cubes, rng, lambda c: c[dim] == 1)
    j = pick(cubes, rng, lambda c: c[dim] == 1 and c is not cubes[i])
    dup_swap = [row[:] for row in cubes]
    dup_swap[j] = dup_swap[i][:]
    emit("duplicate_replaces_same_size_cube", header, dup_swap, residue, "FAIL")

    duplicated = [row[:] for row in cubes] + [cubes[i][:]]
    emit("duplicate_appended_header_plus_one", [dim, box, header[2] + 1], duplicated, (header[2] + 1) % modulus, "FAIL")

    removed = [row[:] for row in cubes]
    del removed[rng.randrange(len(removed))]
    emit("removed_header_minus_one", [dim, box, header[2] - 1], removed, (header[2] - 1) % modulus, "FAIL")
    emit("removed_header_unchanged", header, removed, residue, "FAIL")

    outside = [row[:] for row in cubes]
    k = pick(outside, rng, lambda c: c[0] + c[dim] == box)
    outside[k][0] += 1
    emit("cube_sticks_out", header, outside, residue, "FAIL")

    negative = [row[:] for row in cubes]
    k = pick(negative, rng, lambda c: c[1] == 0)
    negative[k][1] = -1
    emit("negative_coordinate", header, negative, residue, "FAIL")

    zero_side = [row[:] for row in cubes] + [[0] * dim + [0]]
    emit("zero_side_cube_added", [dim, box, header[2] + 1], zero_side, (header[2] + 1) % modulus, "FAIL")

    emit("header_size_plus_m", [dim, box, header[2] + modulus], cubes, residue, "FAIL")
    emit("wrong_expected_residue", header, cubes, (residue + 1) % modulus, "FAIL")
    emit("header_box_plus_one", [dim, box + 1, header[2]], cubes, residue, "FAIL")

    grown = [row[:] for row in cubes]
    g = pick(grown, rng, lambda c: all(x + c[dim] < box for x in c[:dim]) and c[dim] == 1)
    grown[g][dim] = 2
    emit("cube_grown_by_one", header, grown, residue, "FAIL")

    swapped = [row[:] for row in cubes]
    a = pick(swapped, rng, lambda c: c[dim] == 1)
    b = pick(swapped, rng, lambda c: c[dim] == 2)
    pa = swapped[a][:dim]
    swapped[a][:dim] = swapped[b][:dim]
    swapped[b][:dim] = [min(x, box - 2) for x in pa]
    emit("small_and_large_corners_swapped", header, swapped, residue, "FAIL")

    emit("trailing_garbage_line", header, cubes, residue, "FAIL", tail="0 0 0\n")
    extra_field = [row[:] for row in cubes]
    extra_field[0] = extra_field[0] + [0]
    emit("extra_field_on_line", header, extra_field, residue, "FAIL")


def main():
    data_dir, out_dir, seed = sys.argv[1], sys.argv[2], int(sys.argv[3])
    os.makedirs(out_dir, exist_ok=True)
    rng = random.Random(seed)
    manifest = []
    for dim, residue in [(5, 6), (5, 30), (6, 38), (6, 2), (6, 36), (6, 0)]:
        source = os.path.join(data_dir, f"n{dim}", f"r{residue}.txt")
        build(source, dim, residue, out_dir, f"n{dim}r{residue}", rng, manifest)
    with open(os.path.join(out_dir, "manifest.tsv"), "w") as handle:
        for path, dim, residue, expect, name in manifest:
            handle.write(f"{path}\t{dim}\t{residue}\t{expect}\t{name}\n")
    print(len(manifest), "control files")


if __name__ == "__main__":
    main()
