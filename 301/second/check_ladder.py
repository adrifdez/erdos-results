import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
HS = os.environ.get("HS_BINARY", os.path.join(HERE, "hs301"))


def run(command):
    return subprocess.run(command, capture_output=True, text=True)


def check_record(record, previous_f, out_dir, scratch):
    n, k, verdict = record["N"], record["K"], record["verdict"]
    problems = []
    if previous_f is not None and k != previous_f + 1:
        problems.append(f"K={k} but f(N-1)={previous_f}")
    expected_f = k if verdict == "FOUND" else k - 1
    if record["f"] != expected_f:
        problems.append("f does not follow from the verdict")
    if verdict == "FOUND":
        witness = sorted(set(record["witness"]))
        if len(witness) < k or min(witness) < 1 or max(witness) > n:
            problems.append("witness has the wrong size or range")
        with open(scratch, "w") as handle:
            handle.write(" ".join(map(str, witness)))
        result = run([sys.executable, os.path.join(HERE, "free_check.py"), str(n), scratch])
        if "verdict FREE" not in result.stdout:
            problems.append("witness is not free: " + result.stdout.strip())
        detail = f"witness size {len(witness)} free"
    else:
        pool = os.path.join(out_dir, "pools", f"pool_{n}.txt")
        result = run([sys.executable, os.path.join(HERE, "verify_pool.py"), str(n), pool])
        if result.returncode != 0:
            problems.append("pool check failed: " + result.stdout.strip()[-200:])
        relations = result.stdout.strip().split("relations ")[-1].split()[0] if "relations" in result.stdout else "?"
        result = run([HS, str(n), str(n - k), pool])
        if "verdict NONE" not in result.stdout:
            problems.append("hitting set check did not give NONE: " + result.stdout.strip())
        nodes = result.stdout.split("nodes ")[-1].split()[0] if "nodes" in result.stdout else "?"
        detail = f"relations {relations} genuine, no hitting set of size {n - k} ({nodes} nodes)"
    return problems, detail


def main():
    out_dir = sys.argv[1]
    first = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    scratch = os.path.join(out_dir, "check_witness.txt")
    previous_f = None
    failures = 0
    with open(os.path.join(out_dir, "state.jsonl")) as handle:
        records = [json.loads(line) for line in handle if line.strip()]
    for record in records:
        if record["N"] >= first:
            problems, detail = check_record(record, previous_f, out_dir, scratch)
            status = "FAIL " + "; ".join(problems) if problems else "PASS"
            failures += bool(problems)
            print(f"N={record['N']} K={record['K']} {record['verdict']} f={record['f']} {detail} {status}", flush=True)
        previous_f = record["f"]
    print(f"ladder check failures {failures}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
