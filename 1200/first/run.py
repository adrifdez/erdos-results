#!/usr/bin/env python3
import argparse
import json
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_witness import check_record


def load_records(path):
    records = {}
    if not path or not os.path.exists(path):
        return records
    with open(path) as handle:
        for line in handle:
            line = line.strip()
            if not line:
                continue
            try:
                record = json.loads(line)
            except json.JSONDecodeError:
                continue
            records[record["N"]] = record
    return records


def append_record(path, record):
    with open(path, "a") as handle:
        handle.write(json.dumps(record, separators=(",", ":")) + "\n")
        handle.flush()
        os.fsync(handle.fileno())


def solve_one(binary, n, threads, previous, chain, heuristic_limit):
    command = [binary, "solve", str(n), "--threads", str(threads)]
    if heuristic_limit is not None:
        command += ["--heuristic-limit", str(heuristic_limit)]
    if previous is not None and previous.get("status") == "finite":
        command += ["--prev-set", ",".join(str(p) for p in previous["P"])]
        if chain:
            command.append("--chain")
    started = time.time()
    output = subprocess.run(command, capture_output=True, text=True)
    if output.returncode != 0:
        raise RuntimeError(f"N={n}: {binary} exited with {output.returncode}: {output.stderr.strip()}")
    lines = [line for line in output.stdout.splitlines() if line.startswith("{")]
    if len(lines) != 1:
        raise RuntimeError(f"N={n}: unexpected output {output.stdout!r}")
    record = json.loads(lines[0])
    record["driver_wall_s"] = round(time.time() - started, 3)
    record["mode"] = "chain" if chain and previous is not None and previous.get("status") == "finite" else "independent"
    record["prev_set_hint_from_N"] = previous["N"] if previous is not None and previous.get("status") == "finite" else None
    record["command"] = " ".join(["mu1200"] + command[1:])
    return record


def main():
    parser = argparse.ArgumentParser(description="Compute mu(N) for a range of N, one JSON record per N, resumable.")
    parser.add_argument("--from", dest="start", type=int, required=True)
    parser.add_argument("--to", dest="stop", type=int, required=True)
    parser.add_argument("--records", required=True)
    parser.add_argument("--seed", action="append", default=[], help="record files that may hold N-1 for the first N")
    parser.add_argument("--threads", type=int, default=int(os.environ.get("THREADS", "8")))
    parser.add_argument("--binary", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "mu1200"))
    parser.add_argument("--chain", action="store_true", help="use mu(N-1) as a lower bound when N is composite")
    parser.add_argument("--heuristic-limit", type=int, default=None)
    parser.add_argument("--quiet", action="store_true")
    args = parser.parse_args()

    known = {}
    for seed in args.seed:
        known.update(load_records(seed))
    done = load_records(args.records)
    known.update(done)
    os.makedirs(os.path.dirname(os.path.abspath(args.records)), exist_ok=True)

    for n in range(args.start, args.stop + 1):
        if n in done:
            problems, _, _ = check_record(done[n])
            if problems:
                raise SystemExit(f"existing record for N={n} fails the checker: {problems}")
            if not args.quiet:
                print(f"N={n}: already done, mu = {done[n].get('mu_decimal', done[n].get('status'))}", flush=True)
            continue
        previous = known.get(n - 1)
        record = solve_one(args.binary, n, args.threads, previous, args.chain, args.heuristic_limit)
        problems, _, _ = check_record(record)
        if problems:
            raise SystemExit(f"N={n}: the record fails the checker: {problems}")
        append_record(args.records, record)
        known[n] = record
        done[n] = record
        if not args.quiet:
            if record["status"] == "finite":
                print(
                    f"N={n}: mu = {record['mu_decimal']} = {record['mu_num']}/{record['mu_den']}, omit {record['omitted']}, "
                    f"{record['maximal_sets_final_pass']} maximal sets, {record['sets_checked']} checked, "
                    f"{record['passes']} passes, {record['wall_s']} s wall, {record['cpu_s']} s cpu",
                    flush=True,
                )
            else:
                print(f"N={n}: no covering exists (mu infinite)", flush=True)


if __name__ == "__main__":
    main()
