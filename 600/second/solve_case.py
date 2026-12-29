import hashlib
import json
import os
import subprocess
import sys
import time

from encode import build, edge_index, parse_case

HERE = os.path.dirname(os.path.abspath(__file__))
CADICAL = os.environ.get("CADICAL", "cadical")
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")


def sha256_of(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 22), b""):
            digest.update(block)
    return digest.hexdigest()


def model_edges(solver_output, n):
    true_vars = set()
    for line in solver_output.splitlines():
        if line.startswith("v "):
            true_vars.update(int(x) for x in line[2:].split() if int(x) > 0)
    return [
        (u, v)
        for u in range(n)
        for v in range(u + 1, n)
        if edge_index(u, v, n) in true_vars
    ]


def write_atomic(path, text):
    temporary = f"{path}.tmp{os.getpid()}"
    with open(temporary, "w") as handle:
        handle.write(text)
    os.replace(temporary, path)


def result_path(out_dir, name):
    return os.path.join(out_dir, f"{name}.json")


def check_proof(cnf_path, proof_path, record):
    record["proof_bytes"] = os.path.getsize(proof_path)
    record["proof_sha256"] = sha256_of(proof_path)
    started = time.time()
    checked = subprocess.run(
        [DRAT_TRIM, cnf_path, proof_path, "-t", "2000000"],
        capture_output=True,
        text=True,
    )
    record["check_seconds"] = round(time.time() - started, 3)
    verdict_lines = [line for line in checked.stdout.splitlines() if line.startswith("s ")]
    record["drat_trim"] = verdict_lines[-1] if verdict_lines else "no verdict"
    record["verified"] = record["drat_trim"] == "s VERIFIED"


def check_witness(solver_output, n, k, degrees, out_dir, name, record):
    edges = model_edges(solver_output, n)
    witness_path = os.path.join(out_dir, f"{name}.witness")
    write_atomic(witness_path, f"{n} {len(edges)}\n" + "".join(f"{u} {v}\n" for u, v in edges))
    checked = subprocess.run(
        [sys.executable, os.path.join(HERE, "checker.py"), witness_path, str(k), str(sum(degrees) // 2)],
        capture_output=True,
        text=True,
    )
    record["checker"] = checked.stdout.strip()
    observed = sorted((sum(1 for e in edges if u in e) for u in range(n)), reverse=True)
    record["degree_sequence_matches"] = observed == degrees
    record["verified"] = checked.returncode == 0 and observed == degrees


def solve(n, k, name, out_dir, work_dir, options=None):
    options = options or {}
    mutant = options.get("mutant")
    solver_limit = options.get("solver_limit")
    keep_files = options.get("keep_files", False)
    final_path = result_path(out_dir, name)
    if os.path.exists(final_path):
        with open(final_path) as handle:
            return json.loads(handle.read())
    degrees = parse_case(name)
    cnf_path = os.path.join(work_dir, f"{name}.cnf")
    proof_path = os.path.join(work_dir, f"{name}.drat")
    started = time.time()
    formula = build(n, k, degrees, mutant=mutant)
    with open(cnf_path, "w") as handle:
        handle.write(formula.dimacs())
    record = {
        "n": n,
        "k": k,
        "case": name,
        "edges": sum(degrees) // 2,
        "mutant": mutant,
        "cnf_vars": formula.next_var - 1,
        "cnf_clauses": len(formula.clauses),
        "cnf_sha256": sha256_of(cnf_path),
        "encode_seconds": round(time.time() - started, 3),
    }
    command = [CADICAL, "-q", cnf_path, proof_path]
    if solver_limit:
        command[1:1] = ["-t", str(solver_limit)]
    started = time.time()
    solved = subprocess.run(command, capture_output=True, text=True)
    record["solve_seconds"] = round(time.time() - started, 3)
    record["solver_exit"] = solved.returncode
    if solved.returncode == 20:
        record["status"] = "UNSAT"
        check_proof(cnf_path, proof_path, record)
    elif solved.returncode == 10:
        record["status"] = "SAT"
        check_witness(solved.stdout, n, k, degrees, out_dir, name, record)
    else:
        record["status"] = "UNKNOWN"
        record["verified"] = False
    if not keep_files:
        for path in (cnf_path, proof_path):
            if os.path.exists(path):
                os.remove(path)
    if record["status"] != "UNKNOWN":
        write_atomic(final_path, json.dumps(record) + "\n")
    return record


def main():
    n, k = int(sys.argv[1]), int(sys.argv[2])
    options = {
        "mutant": os.environ.get("MUTANT") or None,
        "solver_limit": os.environ.get("SOLVER_LIMIT"),
        "keep_files": os.environ.get("KEEP_FILES") == "1",
    }
    print(json.dumps(solve(n, k, sys.argv[3], sys.argv[4], sys.argv[5], options)))


if __name__ == "__main__":
    main()
