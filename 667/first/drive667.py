import argparse
import concurrent.futures
import gzip
import hashlib
import json
import os
import shutil
import subprocess
import sys
import time

import check667
import cnf667


def sha256_of(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def write_json_atomic(path, data):
    temporary = f"{path}.tmp{os.getpid()}"
    with open(temporary, "w") as handle:
        json.dump(data, handle, indent=1, sort_keys=True)
    os.replace(temporary, path)


def cell_name(p, q, m, n):
    return f"p{p}_q{q}_m{m}_n{n}"


class Config:
    def __init__(self, args):
        self.cadical = args.cadical
        self.drat_trim = args.drat_trim
        self.limit = args.limit
        self.check_limit = args.check_limit
        self.max_clauses = args.max_clauses
        self.max_literals = args.max_literals
        self.proof_max_mb = args.proof_max_mb
        self.keep_proof_mb = args.keep_proof_mb
        self.keep_proofs = args.keep_proofs
        self.symmetry = args.symmetry
        self.encoding = args.encoding
        self.direct_limit = args.direct_limit
        self.max_m = args.max_m
        self.deadline = time.time() + args.deadline if args.deadline > 0 else None
        self.root = os.path.abspath(args.root)
        self.cells = os.path.join(self.root, "logs", "cells")
        self.checks = os.path.join(self.root, "logs", "checks")
        self.work = os.path.join(self.root, "work")
        self.certs = os.path.join(self.root, "out", "certs")
        for folder in (self.cells, self.checks, self.work, self.certs):
            os.makedirs(folder, exist_ok=True)

    def remaining(self):
        return float("inf") if self.deadline is None else self.deadline - time.time()


def run_solver(config, limit, cnf_path, proof_path):
    command = [config.cadical, "-q", "-t", str(limit), cnf_path, proof_path]
    started = time.monotonic()
    output_path = f"{proof_path}.out"
    with open(output_path, "w") as output:
        process = subprocess.Popen(command, stdout=output, stderr=subprocess.STDOUT)
        oversized = False
        while process.poll() is None:
            time.sleep(0.5)
            if os.path.exists(proof_path) and os.path.getsize(proof_path) > config.proof_max_mb << 20:
                process.kill()
                process.wait()
                oversized = True
            elif time.monotonic() - started > limit + 60:
                process.kill()
                process.wait()
    elapsed = time.monotonic() - started
    with open(output_path) as handle:
        text = handle.read()
    os.remove(output_path)
    status = "UNKNOWN"
    if "s SATISFIABLE" in text:
        status = "SAT"
    elif "s UNSATISFIABLE" in text:
        status = "UNSAT"
    reason = "proof_too_large" if oversized else ("" if status != "UNKNOWN" else "solver_limit")
    return status, reason, elapsed, text, process.returncode


def run_checker(config, limit, cnf_path, proof_path, log_path):
    command = [config.drat_trim, cnf_path, proof_path, "-t", str(limit)]
    started = time.monotonic()
    killed = False
    with open(log_path, "w") as output:
        process = subprocess.Popen(command, stdout=output, stderr=subprocess.STDOUT)
        try:
            process.wait(timeout=limit + 30)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
            killed = True
    elapsed = time.monotonic() - started
    with open(log_path) as handle:
        lines = [line.strip() for line in handle]
    verified = not killed and process.returncode == 0 and "s VERIFIED" in lines and "s NOT VERIFIED" not in lines
    timed_out = killed or any("TIMEOUT" in line.upper() for line in lines)
    return verified, timed_out, elapsed, process.returncode


def gzip_copy(source, target):
    with open(source, "rb") as reader, gzip.open(target, "wb", compresslevel=6) as writer:
        shutil.copyfileobj(reader, writer, 1 << 20)


def solve(config, p, q, m, n):
    name = cell_name(p, q, m, n)
    record_path = os.path.join(config.cells, f"{name}.json")
    if os.path.exists(record_path):
        with open(record_path) as handle:
            record = json.load(handle)
        if record["status"] in ("SAT", "UNSAT"):
            return record
        if record.get("reason") == "too_large":
            if record["estimated_clauses"] > config.max_clauses or record["estimated_literals"] > config.max_literals:
                return record
        elif record["status"] == "UNKNOWN" and record.get("limit", 0) >= config.limit and record.get("check_limit", 0) >= config.check_limit:
            return record
    remaining = config.remaining()
    if remaining < 60:
        return {"p": p, "q": q, "m": m, "n": n, "status": "UNKNOWN", "reason": "deadline"}
    limit = int(min(config.limit, remaining))
    record = {"p": p, "q": q, "m": m, "n": n, "limit": limit, "check_limit": config.check_limit}
    encoding = cnf667.choose_encoding(p, q, config.encoding, config.direct_limit)
    estimate, literals = cnf667.estimate_size(p, q, m, n, encoding, config.symmetry)
    record.update({"encoding": encoding, "symmetry": config.symmetry, "estimated_clauses": estimate, "estimated_literals": literals})
    if estimate > config.max_clauses or literals > config.max_literals:
        record.update({"status": "UNKNOWN", "reason": "too_large"})
        write_json_atomic(record_path, record)
        return record
    cnf_path = os.path.join(config.work, f"{name}.cnf")
    proof_path = os.path.join(config.work, f"{name}.drat")
    started = time.monotonic()
    stats = cnf667.write_cnf(cnf_path, p, q, m, n, config.symmetry, encoding, config.direct_limit)
    record["encode_seconds"] = round(time.monotonic() - started, 3)
    record.update({"cnf_vars": stats["vars"], "cnf_clauses": stats["clauses"], "cnf_bytes": os.path.getsize(cnf_path)})
    record["cnf_sha256"] = sha256_of(cnf_path)
    status, reason, elapsed, text, returncode = run_solver(config, limit, cnf_path, proof_path)
    record.update({"status": status, "reason": reason, "solve_seconds": round(elapsed, 3), "solver_returncode": returncode})
    if status == "SAT":
        adjacency = cnf667.model_to_adjacency(cnf667.parse_model(text), n)
        graph6 = cnf667.to_graph6(adjacency)
        problems = check667.check_witness(check667.parse_graph6(graph6), p, q, m)
        record.update({"graph6": graph6, "witness_ok": not problems, "witness_problems": problems})
        if problems:
            record["status"] = "ERROR"
            record["reason"] = "invalid_model"
    elif status == "UNSAT":
        record["proof_bytes"] = os.path.getsize(proof_path)
        record["proof_sha256"] = sha256_of(proof_path)
        check_limit = int(min(config.check_limit, max(300, config.remaining())))
        record["check_limit"] = check_limit
        verified, timed_out, check_seconds, check_code = run_checker(config, check_limit, cnf_path, proof_path, os.path.join(config.checks, f"{name}.log"))
        record.update({"proof_verified": verified, "check_seconds": round(check_seconds, 3), "check_returncode": check_code})
        if not verified:
            record["status"] = "UNKNOWN" if timed_out else "ERROR"
            record["reason"] = "check_limit" if timed_out else "proof_rejected"
        elif config.keep_proofs or record["proof_bytes"] <= config.keep_proof_mb << 20:
            gzip_copy(cnf_path, os.path.join(config.certs, f"{name}.cnf.gz"))
            gzip_copy(proof_path, os.path.join(config.certs, f"{name}.drat.gz"))
            record["kept"] = True
    for path in (cnf_path, proof_path):
        if os.path.exists(path):
            os.remove(path)
    write_json_atomic(record_path, record)
    return record


def universal_extension(graph6):
    neighbours = check667.parse_graph6(graph6)
    n = len(neighbours)
    adjacency = [[bool(neighbours[i] >> j & 1) for j in range(n)] + [True] for i in range(n)]
    adjacency.append([True] * n + [False])
    return adjacency


def induced_prefix(adjacency, size):
    return [row[:size] for row in adjacency[:size]]


def construction_adjacency(p, q, m):
    neighbours = check667.construction_graph(p, q, m)
    if neighbours is None:
        return None
    n = len(neighbours)
    return [[bool(neighbours[i] >> j & 1) for j in range(n)] for i in range(n)]


def fallback_witness(p, q, m, size, previous_graph6):
    candidates = []
    built = construction_adjacency(p, q, m)
    if built is not None:
        candidates.append(("construction", built))
    if previous_graph6:
        candidates.append(("universal_extension", universal_extension(previous_graph6)))
    if size < p:
        candidates.append(("small_empty", [[False] * size for _ in range(size)]))
    for source, adjacency in candidates:
        if len(adjacency) < size:
            continue
        graph6 = cnf667.to_graph6(induced_prefix(adjacency, size))
        if not check667.check_witness(check667.parse_graph6(graph6), p, q, m):
            return source, graph6
    return None, None


def start_point(p, q, m, previous_n):
    construction_n, _ = check667.best_construction(p, q, m)
    start = max(m + 1, construction_n + 1)
    if previous_n is not None:
        start = max(start, previous_n + 1 if previous_n != p else previous_n)
    return start


def decide_cell(config, p, q, m, previous):
    previous_n = previous["N"] if previous else None
    start = start_point(p, q, m, previous_n)
    outcome = {"p": p, "q": q, "m": m, "start": start, "solves": []}
    records = {}

    def attempt(n):
        record = solve(config, p, q, m, n)
        records[n] = record
        outcome["solves"].append(n)
        return record["status"]

    def give_up(lower, upper, reason):
        outcome.update({"decided": False, "lower": lower, "upper": upper, "reason": reason})
        return outcome

    status = attempt(start)
    if status == "ERROR":
        return give_up(None, None, "error")
    if status == "SAT":
        n = start
        while True:
            n += 1
            status = attempt(n)
            if status == "SAT":
                continue
            if status == "UNSAT":
                return finish(outcome, n, records[n - 1]["graph6"], "sat")
            return give_up(n, None, records[n].get("reason") or status.lower())
    if status == "UNSAT":
        n = start
        while n - 1 >= 1:
            status = attempt(n - 1)
            if status == "UNSAT":
                n -= 1
                continue
            if status == "SAT":
                return finish(outcome, n, records[n - 1]["graph6"], "sat")
            if status == "ERROR":
                return give_up(None, n, "error")
            source, graph6 = fallback_witness(p, q, m, n - 1, previous["graph6"] if previous else None)
            if graph6:
                return finish(outcome, n, graph6, source)
            return give_up(None, n, records[n - 1].get("reason") or status.lower())
        return give_up(None, n, "no_sat_side")
    source, graph6 = fallback_witness(p, q, m, start - 1, previous["graph6"] if previous else None)
    reason = records[start].get("reason") or "unknown"
    return give_up(start if graph6 else None, None, reason)


def finish(outcome, big_n, graph6, source):
    outcome.update({"decided": True, "N": big_n, "graph6": graph6, "witness_source": source})
    return outcome


def run_chain(config, p, q):
    results = []
    previous = None
    for m in range(2, config.max_m + 1):
        outcome = decide_cell(config, p, q, m, previous)
        results.append(outcome)
        if not outcome["decided"]:
            break
        previous = outcome
    return results


def parse_pairs(text):
    pairs = []
    for chunk in text.split(","):
        p_text, q_range = chunk.split(":")
        p = int(p_text)
        low, _, high = q_range.partition("-")
        for q in range(int(low), int(high or low) + 1):
            pairs.append((p, q))
    return pairs


def write_outputs(config, chains):
    out = os.path.join(config.root, "out")
    witnesses = os.path.join(out, "witnesses")
    os.makedirs(witnesses, exist_ok=True)
    rows = []
    undecided = []
    for chain in chains:
        for outcome in chain:
            if outcome["decided"]:
                rows.append(outcome)
                with open(os.path.join(witnesses, f"p{outcome['p']}_q{outcome['q']}_m{outcome['m']}.g6"), "w") as handle:
                    handle.write(f"{outcome['graph6']} {outcome['witness_source']}\n")
            else:
                undecided.append(outcome)
    rows.sort(key=lambda row: (row["p"], row["q"], row["m"]))
    with open(os.path.join(out, "table.txt"), "w") as handle:
        for row in rows:
            handle.write(f"{row['p']} {row['q']} {row['m']} {row['N']} - {row['graph6']}\n")
    with open(os.path.join(out, "undecided.txt"), "w") as handle:
        for row in sorted(undecided, key=lambda row: (row["p"], row["q"], row["m"])):
            lower = row["lower"] if row["lower"] is not None else "?"
            upper = row["upper"] if row["upper"] is not None else "?"
            handle.write(f"{row['p']} {row['q']} {row['m']} lower={lower} upper={upper} reason={row['reason']}\n")
    with open(os.path.join(out, "sources.txt"), "w") as handle:
        for row in rows:
            handle.write(f"{row['p']} {row['q']} {row['m']} {row['N']} witness_source={row['witness_source']}\n")
    write_times(config)
    errors = []
    for name in sorted(os.listdir(config.cells)):
        with open(os.path.join(config.cells, name)) as handle:
            record = json.load(handle)
        if record["status"] == "ERROR":
            errors.append(f"{name}: {record.get('reason')}")
    return rows, undecided, errors


def write_times(config):
    columns = ["p", "q", "m", "n", "status", "reason", "encoding", "symmetry", "cnf_vars", "cnf_clauses",
               "encode_seconds", "solve_seconds", "check_seconds", "proof_bytes", "cnf_sha256", "proof_sha256"]
    records = []
    for name in os.listdir(config.cells):
        with open(os.path.join(config.cells, name)) as handle:
            records.append(json.load(handle))
    records.sort(key=lambda r: (r["p"], r["q"], r["m"], r["n"]))
    with open(os.path.join(config.root, "logs", "times.tsv"), "w") as handle:
        handle.write("\t".join(columns) + "\n")
        for record in records:
            handle.write("\t".join(str(record.get(column, "")) for column in columns) + "\n")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=".")
    parser.add_argument("--pairs", default="5:3-7,6:3-11,7:3-16")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--limit", type=int, default=600)
    parser.add_argument("--check-limit", type=int, default=3600)
    parser.add_argument("--max-m", type=int, default=40)
    parser.add_argument("--deadline", type=int, default=0)
    parser.add_argument("--max-clauses", type=int, default=12_000_000)
    parser.add_argument("--max-literals", type=int, default=100_000_000)
    parser.add_argument("--proof-max-mb", type=int, default=600)
    parser.add_argument("--keep-proof-mb", type=int, default=20)
    parser.add_argument("--keep-proofs", action="store_true")
    parser.add_argument("--symmetry", choices=cnf667.SYMMETRY_MODES, default="all")
    parser.add_argument("--encoding", choices=cnf667.ENCODINGS, default="auto")
    parser.add_argument("--direct-limit", type=int, default=300)
    parser.add_argument("--cadical", default=os.environ.get("CADICAL", "cadical"))
    parser.add_argument("--drat-trim", default=os.environ.get("DRAT_TRIM", "drat-trim"))
    args = parser.parse_args()
    config = Config(args)
    pairs = parse_pairs(args.pairs)
    chains = []
    failed_chains = []
    with concurrent.futures.ProcessPoolExecutor(max_workers=args.jobs) as pool:
        futures = {pool.submit(run_chain, config, p, q): (p, q) for p, q in pairs}
        for future in concurrent.futures.as_completed(futures):
            p, q = futures[future]
            try:
                chain = future.result()
            except Exception as error:
                failed_chains.append(f"chain p={p} q={q} raised {error!r}")
                print(f"ERROR chain p={p} q={q} raised {error!r}", flush=True)
                continue
            chains.append(chain)
            last = chain[-1]
            summary = " ".join(f"m{o['m']}:{o['N']}" for o in chain if o["decided"])
            print(f"chain p={p} q={q}: {summary} | stop m={last['m']} {last.get('reason', '')}", flush=True)
    rows, undecided, errors = write_outputs(config, chains)
    errors.extend(failed_chains)
    print(f"certified cells: {len(rows)}, undecided: {len(undecided)}, errors: {len(errors)}")
    for error in errors:
        print(f"ERROR {error}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
