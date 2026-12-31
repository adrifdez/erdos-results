import json
import os
import subprocess
import sys
import time
from fractions import Fraction


def parse_result(text):
    result = {}
    witness = None
    for line in text.splitlines():
        if line.startswith("RESULT "):
            for field in line.split()[1:]:
                if "=" in field:
                    key, value = field.split("=", 1)
                    result[key] = value
        if line.startswith("WITNESS "):
            inside = line[line.index("[") + 1 : line.index("]")]
            witness = [int(x) for x in inside.split(",") if x]
    return result, witness


def check_witness(n, witness, delta):
    total = sum(Fraction(1, k) for k in witness)
    return all(1 <= k <= n for k in witness) and len(set(witness)) == len(witness) and abs(total - 1) == delta


def last_state(path):
    if not os.path.exists(path):
        return None
    lines = [line for line in open(path) if line.strip()]
    return json.loads(lines[-1]) if lines else None


def main():
    binary, state_path, log_dir, start, end, num, den = sys.argv[1:8]
    extra = sys.argv[8:]
    start, end = int(start), int(end)
    bound = Fraction(int(num), int(den))
    previous = last_state(state_path)
    if previous:
        start = previous["N"] + 1
        bound = Fraction(previous["delta"])
    os.makedirs(log_dir, exist_ok=True)
    for n in range(start, end + 1):
        began = time.time()
        proc = subprocess.run([binary, str(n), str(bound.numerator), str(bound.denominator)] + extra,
                              capture_output=True, text=True)
        with open(os.path.join(log_dir, f"{n}.txt"), "w") as handle:
            handle.write(proc.stdout)
            handle.write(proc.stderr)
        result, witness = parse_result(proc.stdout)
        if proc.returncode != 0 or "delta" not in result or witness is None:
            print(f"STOP N={n} exit={proc.returncode}", flush=True)
            sys.exit(1)
        delta = Fraction(result["delta"])
        ok = (result.get("checked") == "1" and result.get("undecided_before") == "0" and delta <= bound
              and check_witness(n, witness, delta))
        record = {
            "N": n,
            "delta": f"{delta.numerator}/{delta.denominator}",
            "side": result.get("side"),
            "equals_bound": int(result.get("equals_bound", "0")),
            "size": len(witness),
            "candidates": int(result.get("candidates", "0")),
            "refuted_before": int(result.get("refuted_before", "0")),
            "undecided_before": int(result.get("undecided_before", "0")),
            "nodes": int(result.get("nodes", "0")),
            "residue_rejects": int(result.get("residue_rejects", "0")),
            "seconds": round(time.time() - began, 1),
            "witness": witness,
        }
        if not ok:
            print(f"STOP N={n} check failed {json.dumps(record)}", flush=True)
            sys.exit(1)
        with open(state_path, "a") as handle:
            handle.write(json.dumps(record) + "\n")
        print(f"N={n} delta={record['delta']} side={record['side']} same={record['equals_bound']} "
              f"candidates={record['candidates']} seconds={record['seconds']}", flush=True)
        bound = delta


if __name__ == "__main__":
    main()
