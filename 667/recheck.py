import argparse
import csv
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "first"))

import check667
import cnf667

CADICAL = os.environ.get("CADICAL", "cadical")
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")


def sha256_of(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def load_cells():
    with open(HERE / "data" / "cells.tsv") as handle:
        rows = list(csv.DictReader(handle, delimiter="\t"))
    witnesses = {}
    with open(HERE / "data" / "table.txt") as handle:
        for line in handle:
            p, q, m, big_n, count, graph6 = line.split()
            witnesses[(int(p), int(q), int(m))] = graph6
    cells = {}
    for row in rows:
        key = (int(row["p"]), int(row["q"]), int(row["m"]))
        cells[key] = {"N": int(row["N"]), "class": row["class"], "program1": row["program1"], "witness": witnesses[key]}
    return cells


def record_for(p, q, m, n):
    path = HERE / "logs" / "first_long" / "cells" / f"p{p}_q{q}_m{m}_n{n}.json"
    if not path.exists():
        return None
    return json.loads(path.read_text())


def program1_witness(p, q, m):
    path = HERE / "logs" / "first_long" / "witnesses" / f"p{p}_q{q}_m{m}.g6"
    if not path.exists():
        return None
    return path.read_text().split()[0]


def witness_problems(graph6, p, q, m, expected_vertices):
    neighbours = check667.parse_graph6(graph6)
    problems = check667.check_witness(neighbours, p, q, m)
    if len(neighbours) != expected_vertices:
        problems.append(f"{len(neighbours)} vertices, expected {expected_vertices}")
    return problems


def recheck(key, cell, scratch):
    p, q, m = key
    big_n = cell["N"]
    unsat_record = record_for(p, q, m, big_n)
    lines = []
    ok = True
    for label, graph6 in (("table witness", cell["witness"]), ("program 1 witness", program1_witness(p, q, m))):
        if graph6 is None:
            lines.append(f"{label} missing")
            ok = False
            continue
        problems = witness_problems(graph6, p, q, m, big_n - 1)
        lines.append(f"{label} on {big_n - 1} vertices {'accepted' if not problems else 'REJECTED: ' + '; '.join(problems)}")
        ok &= not problems
    folder = Path(tempfile.mkdtemp(prefix=f"p{p}_q{q}_m{m}_", dir=scratch))
    cnf_path = folder / "cell.cnf"
    proof_path = folder / "cell.drat"
    try:
        cnf667.write_cnf(str(cnf_path), p, q, m, big_n, unsat_record["symmetry"], unsat_record["encoding"])
        same_cnf = sha256_of(cnf_path) == unsat_record["cnf_sha256"]
        lines.append(f"CNF SHA-256 {'as recorded' if same_cnf else 'DIFFERENT'}")
        ok &= same_cnf
        started = time.monotonic()
        solver = subprocess.run([CADICAL, "-q", str(cnf_path), str(proof_path)], capture_output=True, text=True)
        solve_seconds = time.monotonic() - started
        unsat = solver.returncode == 20 and "s UNSATISFIABLE" in solver.stdout
        lines.append(f"CaDiCaL {'UNSAT' if unsat else 'did not answer UNSAT'} in {solve_seconds:.1f} s")
        ok &= unsat
        if unsat:
            same_proof = sha256_of(proof_path) == unsat_record["proof_sha256"]
            started = time.monotonic()
            checker = subprocess.run([DRAT_TRIM, str(cnf_path), str(proof_path)], capture_output=True, text=True)
            check_seconds = time.monotonic() - started
            output = [line.strip() for line in checker.stdout.splitlines()]
            verified = checker.returncode == 0 and "s VERIFIED" in output and "s NOT VERIFIED" not in output
            lines.append(f"drat-trim {'s VERIFIED' if verified else 'did NOT verify'} in {check_seconds:.1f} s")
            lines.append(f"proof SHA-256 {'as recorded' if same_proof else 'different from the record'}")
            ok &= verified
    finally:
        shutil.rmtree(folder, ignore_errors=True)
    return ok, f"{'PASS' if ok else 'FAIL'} {p} {q} {m} N={big_n} [{cell['class']}]: " + ", ".join(lines)


def recorded_cost(key, cell):
    record = record_for(*key, cell["N"])
    return record["solve_seconds"] + record["check_seconds"]


def select(cells, args):
    drat_cells = {key: cell for key, cell in cells.items() if cell["program1"] == "DRAT"}
    chosen = []
    if args.all:
        chosen = [key for key in sorted(drat_cells) if args.max_seconds is None or recorded_cost(key, drat_cells[key]) <= args.max_seconds]
        if args.classes:
            chosen = [key for key in chosen if drat_cells[key]["class"] in args.classes]
    numbers = args.cell
    if len(numbers) % 3:
        sys.exit("cells are given as triples p q m")
    for index in range(0, len(numbers), 3):
        key = tuple(numbers[index:index + 3])
        if key not in drat_cells:
            sys.exit(f"cell {key} has no DRAT record from program 1")
        chosen.append(key)
    return list(dict.fromkeys(chosen)), drat_cells


def main():
    parser = argparse.ArgumentParser(description="Re-encode, solve and DRAT-check program 1's cells, and check both witnesses of each.")
    parser.add_argument("cell", nargs="*", type=int, help="cells as triples p q m, e.g. 5 4 4")
    parser.add_argument("--all", action="store_true", help="every cell with a DRAT record")
    parser.add_argument("--classes", default="", help="with --all, keep only these classes, e.g. A or AB")
    parser.add_argument("--max-seconds", type=float, default=None, help="with --all, keep cells whose recorded solve + check time is at most this")
    parser.add_argument("--workers", type=int, default=4)
    args = parser.parse_args()
    for tool in (CADICAL, DRAT_TRIM):
        if shutil.which(tool) is None:
            sys.exit(f"missing tool {tool}: put it on the PATH or set CADICAL and DRAT_TRIM")
    cells = load_cells()
    chosen, drat_cells = select(cells, args)
    if not chosen:
        sys.exit("no cell selected")
    scratch = tempfile.mkdtemp(prefix="recheck667-")
    started = time.monotonic()
    try:
        with ThreadPoolExecutor(max_workers=args.workers) as pool:
            outcomes = []
            for ok, line in pool.map(lambda key: recheck(key, drat_cells[key], scratch), chosen):
                outcomes.append(ok)
                print(line, flush=True)
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    print(f"RESULT {sum(outcomes)}/{len(outcomes)} cells: both witnesses accepted, CNF as recorded, UNSAT at N, proof verified by drat-trim ({time.monotonic() - started:.0f} s)")
    sys.exit(0 if all(outcomes) else 1)


if __name__ == "__main__":
    main()
