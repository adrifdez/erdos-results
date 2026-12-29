import os
import shutil
import subprocess
import sys

CELLGRID = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cellgrid.py")


def readDissection(path):
    with open(path) as f:
        dimension, side, size = map(int, f.readline().split())
        cubes = [list(map(int, line.split())) for line in f if line.split()]
    return dimension, side, size, cubes


def writeDissection(path, dimension, side, size, cubes):
    with open(path, "w") as f:
        f.write(f"{dimension} {side} {size}\n")
        for cube in cubes:
            f.write(" ".join(map(str, cube)) + "\n")


def guillotinePlane(dimension, side, cubes):
    for axis in range(dimension):
        crossed = bytearray(side + 1)
        for cube in cubes:
            for c in range(cube[axis] + 1, cube[axis] + cube[-1]):
                crossed[c] = 1
        for c in range(side // 2, side):
            if not crossed[c]:
                return axis, c
        for c in range(side // 2, 0, -1):
            if not crossed[c]:
                return axis, c
    raise ValueError("no guillotine plane")


def shiftedCut(dimension, side, size, cubes):
    axis, plane = guillotinePlane(dimension, side, cubes)
    moved = [list(cube) for cube in cubes]
    for cube in moved:
        if cube[axis] >= plane:
            cube[axis] -= 1
    return dimension, side, size, moved


def shiftedCube(dimension, side, size, cubes):
    moved = [list(cube) for cube in cubes]
    for cube in moved:
        if cube[0] + cube[-1] < side:
            cube[0] += 1
            return dimension, side, size, moved
    raise ValueError("no cube to shift")


def missingCube(dimension, side, size, cubes):
    return dimension, side, size, [list(cube) for cube in cubes[:-1]]


def missingCubesSameResidue(dimension, side, size, cubes):
    modulus = 2 ** dimension - 1
    return dimension, side, size - modulus, [list(cube) for cube in cubes[:-modulus]]


def stackedCube(dimension, side, size, cubes):
    moved = [list(cube) for cube in cubes]
    for i, cube in enumerate(moved):
        for other in moved[i + 1:]:
            if other[-1] == cube[-1] and other[:-1] != cube[:-1]:
                other[:-1] = cube[:-1]
                return dimension, side, size, moved
    raise ValueError("no two cubes of equal side")


def outsideCube(dimension, side, size, cubes):
    moved = [list(cube) for cube in cubes]
    for cube in moved:
        if cube[0] + cube[-1] == side:
            cube[0] += 1
            return dimension, side, size, moved
    raise ValueError("no cube on the boundary")


def duplicatedCubes(dimension, side, size, cubes):
    modulus = 2 ** dimension - 1
    return dimension, side, size + modulus, [list(cube) for cube in cubes] + [list(cubes[0])] * modulus


def copyDirectory(source, target):
    if os.path.exists(target):
        shutil.rmtree(target)
    shutil.copytree(source, target)


def readSummary(directory):
    with open(f"{directory}/summary.txt") as f:
        return [list(map(int, line.split())) for line in f if line.split()]


def writeSummary(directory, rows):
    with open(f"{directory}/summary.txt", "w") as f:
        for row in rows:
            f.write(" ".join(map(str, row)) + "\n")


def mutatedDirectory(source, work, name, dimension, cls, mutation):
    target = f"{work}/{name}"
    copyDirectory(source, target)
    path = f"{target}/r{cls}.txt"
    d, s, k, cubes = mutation(*readDissection(path))
    writeDissection(path, d, s, k, cubes)
    rows = readSummary(target)
    for row in rows:
        if row[0] == cls:
            row[1], row[2] = k, s
    writeSummary(target, rows)
    return target


def residueDirectory(source, work, dimension, cls):
    target = f"{work}/wrong_residue"
    copyDirectory(source, target)
    modulus = 2 ** dimension - 1
    other = (cls + 1) % modulus
    shutil.copy(f"{source}/r{cls}.txt", f"{target}/r{other}.txt")
    rows = readSummary(target)
    sizes = {row[0]: row for row in rows}
    for row in rows:
        if row[0] == other:
            row[1], row[2] = sizes[cls][1], sizes[cls][2]
    writeSummary(target, rows)
    return target


def missingClassDirectory(source, work, cls):
    target = f"{work}/missing_class"
    copyDirectory(source, target)
    os.remove(f"{target}/r{cls}.txt")
    writeSummary(target, [row for row in readSummary(target) if row[0] != cls])
    return target


def runVerifiers(tools, dimension, directory, useCellgrid):
    results = {}
    commands = {
        "verify": [f"{tools}/verify", str(dimension), directory],
        "cells": [f"{tools}/cells", str(dimension), directory],
    }
    if useCellgrid:
        commands["cellgrid"] = [sys.executable, CELLGRID, str(dimension), directory]
    for name, command in commands.items():
        completed = subprocess.run(command, capture_output=True, text=True)
        failures = [line for line in completed.stdout.splitlines() if "FAIL" in line and not line.startswith("FAILED")]
        results[name] = (completed.returncode, failures)
    return results


def report(name, results, expected):
    verdicts = []
    passed = True
    for verifier, (code, failures) in results.items():
        text = " | ".join(failures)
        if expected is None:
            good = code == 0 and not failures
            verdicts.append(f"{verifier}: {'accepted' if code == 0 else 'rejected'}")
        else:
            good = code != 0 and any(word in text for word in expected)
            verdicts.append(f"{verifier}: {text if text else 'accepted'}")
        passed = passed and good
    print(f"{'PASS' if passed else 'FAIL'} {name}: " + "; ".join(verdicts), flush=True)
    return passed


def mutatedFile(source, work, name, mutation):
    target = f"{work}/{name}.txt"
    writeDissection(target, *mutation(*readDissection(source)))
    return target


def runFileVerifiers(tools, path, residue, useCellgrid):
    commands = {
        "verify": [f"{tools}/verify", "file", path, str(residue)],
        "cells": [f"{tools}/cells", "file", path, str(residue)],
    }
    if useCellgrid:
        commands["cellgrid"] = [sys.executable, CELLGRID, "file", path, str(residue)]
    results = {}
    for name, command in commands.items():
        completed = subprocess.run(command, capture_output=True, text=True)
        failures = [line for line in completed.stdout.splitlines() if "FAIL" in line]
        results[name] = (completed.returncode, failures)
    return results


def directoryControls(tools, source, dimension, cls, work, useCellgrid):
    label = f"n={dimension} class {cls}"
    controls = [
        (f"untouched dissections ({label}) are accepted", source, None),
        (f"cut shifted by one unit ({label}) is rejected as an overlap",
         mutatedDirectory(source, work, "shifted_cut", dimension, cls, shiftedCut), ["overlap"]),
        (f"one cube shifted by one unit ({label}) is rejected as an overlap",
         mutatedDirectory(source, work, "shifted_cube", dimension, cls, shiftedCube), ["overlap"]),
        (f"one cube moved onto another of the same side ({label}) is rejected as an overlap",
         mutatedDirectory(source, work, "stacked_cube", dimension, cls, stackedCube), ["overlap"]),
        (f"last cube line deleted, header unchanged ({label}) is rejected for its size",
         mutatedDirectory(source, work, "missing_cube", dimension, cls, missingCube), ["size"]),
        (f"last 2^n-1 cubes deleted, header and summary adjusted so the residue still agrees ({label}) is rejected for its volume",
         mutatedDirectory(source, work, "missing_cubes", dimension, cls, missingCubesSameResidue), ["volume"]),
        (f"cube moved outside ({label}) is rejected",
         mutatedDirectory(source, work, "outside_cube", dimension, cls, outsideCube), ["outside"]),
        (f"2^n-1 copies of a cube added, header and summary adjusted ({label}) is rejected for its volume",
         mutatedDirectory(source, work, "duplicated_cubes", dimension, cls, duplicatedCubes), ["volume", "overlap"]),
        (f"file stated as class {cls + 1} ({label}) is rejected for its residue",
         residueDirectory(source, work, dimension, cls), ["residue"]),
        (f"class {cls} missing from the summary ({label}) is rejected",
         missingClassDirectory(source, work, cls), ["missing class"]),
    ]
    allPassed = True
    for name, directory, expected in controls:
        allPassed &= report(name, runVerifiers(tools, dimension, directory, useCellgrid), expected)
    return allPassed


def fileControls(tools, source, cls, work, useCellgrid):
    dimension = readDissection(source)[0]
    modulus = 2 ** dimension - 1
    label = f"n={dimension} class {cls}"
    controls = [
        (f"untouched file ({label}) is accepted", source, cls, None),
        (f"cut shifted by one unit ({label}) is rejected as an overlap",
         mutatedFile(source, work, "shifted_cut", shiftedCut), cls, ["overlap"]),
        (f"one cube moved onto another of the same side ({label}) is rejected as an overlap",
         mutatedFile(source, work, "stacked_cube", stackedCube), cls, ["overlap"]),
        (f"last 2^n-1 cubes deleted with the header adjusted ({label}) is rejected for its volume",
         mutatedFile(source, work, "missing_cubes", missingCubesSameResidue), cls, ["volume"]),
        (f"cube moved outside ({label}) is rejected",
         mutatedFile(source, work, "outside_cube", outsideCube), cls, ["outside"]),
        (f"file stated as class {(cls + 1) % modulus} ({label}) is rejected for its residue",
         source, (cls + 1) % modulus, ["residue"]),
    ]
    allPassed = True
    for name, path, residue, expected in controls:
        allPassed &= report(name, runFileVerifiers(tools, path, residue, useCellgrid), expected)
    return allPassed


def main():
    tools, mode = sys.argv[1], sys.argv[2]
    if mode == "directory":
        source, dimension, cls, work, useCellgrid = sys.argv[3], int(sys.argv[4]), int(sys.argv[5]), sys.argv[6], sys.argv[7] == "1"
        os.makedirs(work, exist_ok=True)
        passed = directoryControls(tools, source, dimension, cls, work, useCellgrid)
    else:
        source, cls, work, useCellgrid = sys.argv[3], int(sys.argv[4]), sys.argv[5], sys.argv[6] == "1"
        os.makedirs(work, exist_ok=True)
        passed = fileControls(tools, source, cls, work, useCellgrid)
    sys.exit(0 if passed else 1)


main()
