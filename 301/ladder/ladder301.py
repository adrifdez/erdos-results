import json
import os
import re
import subprocess
import sys
import time

BINARY = os.environ.get("CEGAR_BINARY", "./cegar301")
OUT = os.environ.get("OUT_DIR", "out")
START_N = int(os.environ.get("START_N", "2"))
START_F = int(os.environ.get("START_F", "1"))
START_POOL = os.environ.get("START_POOL", "")
FINAL_N = int(os.environ.get("FINAL_N", "100"))
PROOF = os.environ.get("PROOF", "1")
HOURS = float(os.environ.get("HOURS", "20"))
PER_A = os.environ.get("PER_A", "200")
TOTAL_LIMIT = os.environ.get("TOTAL_LIMIT", "100000")


def read_state():
    path = os.path.join(OUT, "state.jsonl")
    if not os.path.exists(path):
        return []
    with open(path) as handle:
        return [json.loads(line) for line in handle if line.strip()]


def append_state(record):
    with open(os.path.join(OUT, "state.jsonl"), "a") as handle:
        handle.write(json.dumps(record) + "\n")


def pool_path(n):
    return os.path.join(OUT, "pools", f"pool_{n}.txt")


def run_case(n, k, pool_in):
    prefix = os.path.join(OUT, "work", f"case_{n}_{k}")
    started = time.time()
    result = subprocess.run(
        [BINARY, str(n), str(k), pool_in, pool_path(n), prefix, PER_A, TOTAL_LIMIT, PROOF],
        capture_output=True,
        text=True,
    )
    elapsed = time.time() - started
    with open(os.path.join(OUT, "logs", f"case_{n}_{k}.log"), "w") as handle:
        handle.write(result.stdout)
        handle.write(result.stderr)
    if result.returncode != 0:
        raise SystemExit(f"case {n} {k} failed with {result.returncode}")
    done = re.search(r"verdict (NONE|FOUND)", result.stdout)
    witness = re.search(r"WITNESS N=\d+ K=\d+ A=\[([^\]]*)\]", result.stdout)
    summary = re.search(r"iterations (\d+) pool (\d+)", result.stdout)
    nodes = re.search(r"oracle_nodes (\d+)", result.stdout)
    record = {
        "N": n,
        "K": k,
        "verdict": done.group(1),
        "iterations": int(summary.group(1)),
        "pool": int(summary.group(2)),
        "seconds": round(elapsed, 2),
    }
    if nodes:
        record["oracle_nodes"] = int(nodes.group(1))
    if witness:
        record["witness"] = [int(x) for x in witness.group(1).split(",")]
    if done.group(1) == "NONE":
        for suffix in (".cnf", ".drat"):
            source = prefix + suffix
            if os.path.exists(source):
                os.replace(source, os.path.join(OUT, "certificates", f"case_{n}_{k}{suffix}"))
    for suffix in (".cnf", ".model", ".drat"):
        leftover = prefix + suffix
        if os.path.exists(leftover):
            os.remove(leftover)
    return record


def main():
    for folder in ("pools", "work", "logs", "certificates"):
        os.makedirs(os.path.join(OUT, folder), exist_ok=True)
    records = read_state()
    if records:
        last = records[-1]
        n = last["N"] + 1
        f_prev = last["f"]
        pool_in = pool_path(last["N"])
    else:
        n = START_N
        f_prev = START_F
        pool_in = START_POOL or os.path.join(OUT, "pools", "empty.txt")
        if not START_POOL:
            open(pool_in, "w").close()
    deadline = time.time() + HOURS * 3600
    while n <= FINAL_N and time.time() < deadline:
        record = run_case(n, f_prev + 1, pool_in)
        record["f"] = f_prev + 1 if record["verdict"] == "FOUND" else f_prev
        append_state(record)
        print(json.dumps(record), flush=True)
        f_prev = record["f"]
        pool_in = pool_path(n)
        n += 1


if __name__ == "__main__":
    main()
