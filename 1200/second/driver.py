#!/usr/bin/env python3
import argparse
import hashlib
import json
import os
import subprocess
import sys
from fractions import Fraction

from check_witness import check_record

HERE = os.path.dirname(os.path.abspath(__file__))


def is_prime(n):
    return n >= 2 and all(n % d for d in range(2, int(n**0.5) + 1))


def source_hash():
    with open(os.path.join(HERE, "mu1200.cpp"), "rb") as handle:
        return hashlib.sha256(handle.read()).hexdigest()[:16]


def load_records(path, stamp):
    records = {}
    if os.path.exists(path):
        with open(path) as handle:
            for line in handle:
                line = line.strip()
                if not line:
                    continue
                try:
                    record = json.loads(line)
                except json.JSONDecodeError:
                    continue
                if record.get("source") == stamp:
                    records[record["N"]] = record
    return records


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--from", dest="first", type=int, required=True)
    parser.add_argument("--to", dest="last", type=int, required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--state", required=True)
    parser.add_argument("--threads", type=int, default=int(os.environ.get("THREADS", "8")))
    parser.add_argument("--no-reuse", action="store_true")
    parser.add_argument("--no-seed", action="store_true")
    parser.add_argument("--no-probe", action="store_true")
    parser.add_argument("--extra", default="")
    args = parser.parse_args()
    stamp = source_hash()
    os.makedirs(args.state, exist_ok=True)
    records = load_records(args.out, stamp)
    binary = os.path.join(HERE, "mu1200")
    for n in range(args.first, args.last + 1):
        if n in records:
            continue
        command = [binary, "--N", str(n), "--threads", str(args.threads)]
        previous = records.get(n - 1)
        if not args.no_seed and previous and previous.get("status") == "optimal":
            command += ["--seed", ",".join(f"{p}:{a}" for p, a in previous["residues"])]
        previous_map = os.path.join(args.state, f"map_{n - 1}.txt")
        if not args.no_reuse and not is_prime(n) and os.path.exists(previous_map):
            command += ["--load-map", previous_map]
        if not args.no_probe and previous and previous.get("status") == "optimal" and not is_prime(n):
            base = Fraction(previous["mu"])
            caps = [base + Fraction(k, 250) for k in (1, 2, 4)]
            command += ["--caps", ",".join(f"{c.numerator}/{c.denominator}" for c in caps)]
        command += ["--save-map", os.path.join(args.state, f"map_{n}.txt")]
        command += args.extra.split()
        result = subprocess.run(command, capture_output=True, text=True)
        if result.returncode != 0:
            sys.stderr.write(result.stderr)
            sys.exit(f"N={n}: program failed with code {result.returncode}")
        record = json.loads(result.stdout.strip().splitlines()[-1])
        problems, _ = check_record(record)
        if problems:
            sys.exit(f"N={n}: witness check failed: {problems}")
        record["source"] = stamp
        with open(args.out, "a") as handle:
            handle.write(json.dumps(record) + "\n")
            handle.flush()
            os.fsync(handle.fileno())
        records[n] = record
        print(
            f"N={n} mu={record.get('mu_decimal', record.get('mu'))} omitted={record.get('omitted')} "
            f"sets={record['sets_checked']} wall={record['wall_s']}s cpu={record['cpu_s']}s",
            flush=True,
        )


if __name__ == "__main__":
    main()
