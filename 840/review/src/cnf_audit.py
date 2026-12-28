import argparse
import hashlib
import itertools
import os
import random
import subprocess
import sys
import tempfile
from pathlib import Path


def sumset_size(elements):
    return len({a + b for a in elements for b in elements})


def sha256_of(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def solver_status(solver, path, proof=None, limit=None):
    command = [solver, "-q"]
    if limit:
        command += ["-t", str(limit)]
    command.append(str(path))
    if proof:
        command.append(str(proof))
    result = subprocess.run(command, capture_output=True, text=True)
    for line in result.stdout.splitlines():
        if line.startswith("s "):
            return line.split()[1]
    return "UNKNOWN"


def cube_expected(k, diameter, target, second):
    for middle in itertools.combinations(range(second + 1, diameter - second + 1), k - 3):
        chosen = (0, second, *middle, diameter)
        if len(chosen) != k or (k > 3 and max(middle) >= diameter):
            continue
        if sumset_size(chosen) >= target:
            return True
    return False


def semantics(cnf840, solver, cases):
    mismatches = 0
    tested = 0
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "f.cnf"
        for k, diameter in cases:
            best = max(sumset_size((0, *m, diameter)) for m in itertools.combinations(range(1, diameter), k - 2))
            for target in (best, best + 1):
                any_sat = False
                for second in range(1, diameter // 2 + 1):
                    formula, _ = cnf840.build_diameter(k, diameter, target, second)
                    formula.write(path, [])
                    status = solver_status(solver, path)
                    expected = cube_expected(k, diameter, target, second)
                    tested += 1
                    any_sat |= status == "SATISFIABLE"
                    if (status == "SATISFIABLE") != expected or status == "UNKNOWN":
                        mismatches += 1
                        print(f"cube mismatch k={k} D={diameter} target={target} s={second}: {status} expected {expected}")
                if any_sat != (target <= best):
                    mismatches += 1
                    print(f"union mismatch k={k} D={diameter} target={target}")
            box = diameter + 1
            best_box = max(sumset_size((0, *m)) for m in itertools.combinations(range(1, box), k - 1))
            for target in (best_box, best_box + 1):
                formula, _ = cnf840.build(k, box, target, True)
                formula.write(path, [])
                status = solver_status(solver, path)
                tested += 1
                if (status == "SATISFIABLE") != (target <= best_box):
                    mismatches += 1
                    print(f"box mismatch k={k} box={box} target={target}: {status}")
    print(f"semantics: {tested} formulas, {mismatches} mismatches", flush=True)
    return mismatches


def parse_stem(stem):
    parts = stem.split("_")
    k = int(parts[0][1:])
    box = int(parts[1][1:])
    target = int(parts[2][1:])
    diameter = int(parts[3][1:])
    second = int(parts[4][1:])
    return k, box, target, diameter, second


def regenerate_hashes(cnf840, detail_paths, work):
    total = 0
    mismatched = 0
    path = Path(work) / "regen.cnf"
    for detail in detail_paths:
        for line in Path(detail).read_text().splitlines():
            fields = line.split()
            stem = fields[0]
            k, box, target, diameter, second = parse_stem(stem)
            formula, _ = cnf840.build_diameter(k, diameter, target, second, None)
            header = (f"exists A, min 0, max {diameter}, |A|={k}, |A+A|>={target}, "
                      f"second={second} penultimate=None")
            formula.write(path, [header])
            total += 1
            if sha256_of(path) != fields[8] or formula.variable_count != int(fields[1]) or len(formula.clauses) != int(fields[2]):
                mismatched += 1
                print(f"hash mismatch {stem}")
    path.unlink(missing_ok=True)
    print(f"regenerated {total} formulas, {mismatched} hash mismatches", flush=True)
    return mismatched


def reproduce(cnf840, solver, checker, detail_paths, work, sample, min_seconds, max_seconds, seed):
    rows = []
    for detail in detail_paths:
        for line in Path(detail).read_text().splitlines():
            fields = line.split()
            if min_seconds <= float(fields[4]) <= max_seconds:
                rows.append(fields)
    random.Random(seed).shuffle(rows)
    rows = rows[:sample]
    failures = 0
    same_proof = 0
    for fields in rows:
        stem = fields[0]
        k, box, target, diameter, second = parse_stem(stem)
        formula, _ = cnf840.build_diameter(k, diameter, target, second, None)
        header = (f"exists A, min 0, max {diameter}, |A|={k}, |A+A|>={target}, "
                  f"second={second} penultimate=None")
        cnf = Path(work) / f"{stem}.cnf"
        proof = Path(work) / f"{stem}.drat"
        formula.write(cnf, [header])
        status = solver_status(solver, cnf, proof, 900)
        result = subprocess.run([checker, str(cnf), str(proof), "-t", "3600", "-w"], capture_output=True, text=True)
        verified = any(l.strip() == "s VERIFIED" for l in result.stdout.splitlines())
        proof_hash = sha256_of(proof) if proof.exists() else "-"
        identical = proof_hash == fields[9]
        same_proof += identical
        if status != "UNSATISFIABLE" or not verified:
            failures += 1
        print(f"reproduce {stem} solve={status} drat={'VERIFIED' if verified else 'NOT-VERIFIED'} "
              f"proof_identical={identical} logged_solve_s={fields[4]}", flush=True)
        cnf.unlink(missing_ok=True)
        proof.unlink(missing_ok=True)
    print(f"reproduced {len(rows)} cubes: {failures} failures, {same_proof} identical proof hashes", flush=True)
    return failures


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("cnf_module_directory")
    parser.add_argument("command", choices=["semantics", "hashes", "reproduce"])
    parser.add_argument("--solver", default="cadical")
    parser.add_argument("--checker", default="drat-trim")
    parser.add_argument("--details", nargs="*", default=[])
    parser.add_argument("--work", default=".")
    parser.add_argument("--sample", type=int, default=20)
    parser.add_argument("--min-seconds", type=float, default=0.0)
    parser.add_argument("--max-seconds", type=float, default=20.0)
    parser.add_argument("--seed", type=int, default=840)
    arguments = parser.parse_args()
    sys.path.insert(0, arguments.cnf_module_directory)
    import cnf840
    if arguments.command == "semantics":
        cases = [(k, d) for k in (6, 7) for d in range(k + 2, 19)] + [(8, d) for d in range(12, 19)]
        return 1 if semantics(cnf840, arguments.solver, cases) else 0
    if arguments.command == "hashes":
        return 1 if regenerate_hashes(cnf840, arguments.details, arguments.work) else 0
    return 1 if reproduce(cnf840, arguments.solver, arguments.checker, arguments.details, arguments.work,
                          arguments.sample, arguments.min_seconds, arguments.max_seconds, arguments.seed) else 0


if __name__ == "__main__":
    sys.exit(main())
