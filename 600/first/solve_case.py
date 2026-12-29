import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
CADICAL = os.environ.get("CADICAL", "cadical")
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")
KEEP_PROOF_BYTES = int(os.environ.get("KEEP_PROOF_BYTES", str(4 * 1024 * 1024)))
SOLVE_TIMEOUT = int(os.environ.get("SOLVE_TIMEOUT", "0"))
DRAT_TIMEOUT = int(os.environ.get("DRAT_TIMEOUT", "2000000"))
MIN_FREE_BYTES = int(float(os.environ.get("MIN_FREE_GB", "3")) * 1024**3)
FINAL_STATUSES = {"UNSAT_VERIFIED", "SAT_CHECKED"}


def wait_for_disk(folder):
    while True:
        stats = os.statvfs(folder)
        if stats.f_bavail * stats.f_frsize >= MIN_FREE_BYTES:
            return
        time.sleep(60)


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def case_name(n, k, min_edges, max_degree, inner_edges, outer_edges):
    name = f"n{n}_k{k}_E{min_edges}_D{max_degree}"
    if inner_edges is not None:
        name += f"_m{inner_edges}"
    return name if outer_edges is None else f"{name}_j{outer_edges}"


def encoder_command(n, k, min_edges, max_degree, inner_edges, outer_edges, cnf):
    command = [sys.executable, str(HERE / "encode.py"), str(n), str(k), str(min_edges), str(cnf), "--max-degree", str(max_degree)]
    if inner_edges is not None:
        command += ["--inner-edges", str(inner_edges), "--top-triangles"]
    if outer_edges is not None:
        command += ["--outer-edges", str(outer_edges)]
    return command


def decode_model(solver_output, map_path, witness_path):
    true_vars = set()
    for line in solver_output.splitlines():
        if line.startswith("v "):
            true_vars.update(int(token) for token in line.split()[1:] if int(token) > 0)
    with open(map_path) as handle:
        mapping = json.load(handle)
    edges = [(u, v) for u, v, var in mapping["edges"] if var in true_vars]
    with open(witness_path, "w") as handle:
        handle.write(f"n {mapping['n']}\n")
        for u, v in edges:
            handle.write(f"{u} {v}\n")
    return len(edges)


def solve(args):
    root = Path(args.root).resolve()
    name = case_name(args.n, args.k, args.min_edges, args.max_degree, args.inner_edges, args.outer_edges)
    result_path = root / "cases" / f"{name}.json"
    if result_path.exists():
        previous = json.loads(result_path.read_text())
        if previous.get("status") in FINAL_STATUSES:
            print(f"{name}: already {previous['status']}")
            return previous
    if os.environ.get("STOP_ON_SAT") == "1" and any(
        json.loads(path.read_text()).get("status") == "SAT_CHECKED" for path in (root / "cases").glob("*.json")
    ):
        print(f"{name}: skipped, a witness exists")
        return None
    for folder in ("cases", "work", "witness", "proofs", "logs"):
        (root / folder).mkdir(parents=True, exist_ok=True)
    wait_for_disk(root)
    cnf = root / "work" / f"{name}.cnf"
    proof = root / "work" / f"{name}.drat"
    for stale in (cnf, proof):
        stale.unlink(missing_ok=True)
    record = {
        "case": name,
        "n": args.n,
        "k": args.k,
        "min_edges": args.min_edges,
        "max_degree": args.max_degree,
        "inner_edges": args.inner_edges,
        "outer_edges": args.outer_edges,
        "started": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
    }
    command = encoder_command(args.n, args.k, args.min_edges, args.max_degree, args.inner_edges, args.outer_edges, cnf)
    encode_start = time.time()
    encoded = subprocess.run(command, capture_output=True, text=True, check=True)
    record["encoder"] = " ".join(command[1:]).replace(str(HERE) + "/", "").replace(str(root) + "/", "")
    record["encode_seconds"] = round(time.time() - encode_start, 2)
    record["cnf_stats"] = encoded.stderr.strip()
    record["cnf_bytes"] = cnf.stat().st_size
    record["cnf_sha256"] = sha256(cnf)
    solver = [CADICAL, "-q"]
    if SOLVE_TIMEOUT:
        solver += ["-t", str(SOLVE_TIMEOUT)]
    solver += [str(cnf), str(proof)]
    solve_start = time.time()
    solved = subprocess.run(solver, capture_output=True, text=True)
    record["solve_seconds"] = round(time.time() - solve_start, 2)
    record["solver_exit"] = solved.returncode
    if solved.returncode == 20:
        record["proof_bytes"] = proof.stat().st_size
        record["proof_sha256"] = sha256(proof)
        check_start = time.time()
        checked = subprocess.run([DRAT_TRIM, str(cnf), str(proof), "-t", str(DRAT_TIMEOUT), "-w"], capture_output=True, text=True)
        record["drat_seconds"] = round(time.time() - check_start, 2)
        verdict_lines = [line for line in checked.stdout.splitlines() if line.startswith("s ")]
        record["drat_verdict"] = verdict_lines[-1] if verdict_lines else "none"
        record["drat_exit"] = checked.returncode
        (root / "logs" / f"{name}.drat-trim.log").write_text(checked.stdout[-4000:] + checked.stderr[-2000:])
        verified = record["drat_verdict"] == "s VERIFIED"
        record["status"] = "UNSAT_VERIFIED" if verified else "UNSAT_PROOF_REJECTED"
        if verified and record["proof_bytes"] <= KEEP_PROOF_BYTES:
            kept = root / "proofs" / f"{name}.drat"
            proof.replace(kept)
            subprocess.run(["xz", "-f", "-9", str(kept)], check=True)
            record["proof_kept"] = f"proofs/{name}.drat.xz"
        else:
            record["proof_kept"] = None
    elif solved.returncode == 10:
        witness = root / "witness" / f"{name}.txt"
        record["witness_edges"] = decode_model(solved.stdout, str(cnf) + ".map", witness)
        checked = subprocess.run([sys.executable, str(HERE / "check_graph.py"), str(witness), str(args.k), str(args.min_edges)], capture_output=True, text=True)
        record["checker"] = checked.stdout.strip().splitlines()
        record["status"] = "SAT_CHECKED" if checked.returncode == 0 else "SAT_CHECK_FAILED"
        record["witness"] = f"witness/{name}.txt"
    else:
        record["status"] = "TIMEOUT" if SOLVE_TIMEOUT else f"SOLVER_EXIT_{solved.returncode}"
    proof.unlink(missing_ok=True)
    if record["status"] in FINAL_STATUSES:
        cnf.unlink(missing_ok=True)
        Path(str(cnf) + ".map").unlink(missing_ok=True)
    record["finished"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    temporary = result_path.with_suffix(".json.tmp")
    temporary.write_text(json.dumps(record, indent=1) + "\n")
    temporary.replace(result_path)
    print(f"{name}: {record['status']} solve={record['solve_seconds']}s drat={record.get('drat_seconds', '-')}")
    return record


def optional_number(value):
    return None if value == "-" else int(value)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("root")
    parser.add_argument("n", type=int)
    parser.add_argument("k", type=int)
    parser.add_argument("min_edges", type=int)
    parser.add_argument("max_degree", type=int)
    parser.add_argument("inner_edges", nargs="?", type=optional_number)
    parser.add_argument("outer_edges", nargs="?", type=optional_number)
    solve(parser.parse_args())


if __name__ == "__main__":
    main()
