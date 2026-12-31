import json
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_ruler import ruler_score

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.join(HERE, "ruler2")
OUT = os.path.join(HERE, "out")
RESULTS = os.path.join(OUT, "confirm.jsonl")
LADDER = os.path.join(HERE, "ladder_state.jsonl")
WORKERS = int(os.environ.get("WORKERS", "8"))
PARTS = int(os.environ.get("PARTS", "256"))
SPLIT_LEVEL = int(os.environ.get("SPLIT_LEVEL", "2"))


def run_part(n, value, part):
    args = [PROGRAM, str(n), str(value.numerator), str(value.denominator), "1", str(SPLIT_LEVEL), str(part), str(PARTS)]
    started = time.time()
    result = subprocess.run(args, capture_output=True, text=True, check=True)
    match = re.search(r"visited (\d+) verdict (NONE|FOUND)", result.stdout)
    if not match:
        raise RuntimeError(f"part {part} output malformed")
    return {"part": part, "visited": int(match.group(1)), "verdict": match.group(2),
            "seconds": round(time.time() - started, 2)}


def done_values():
    if not os.path.exists(RESULTS):
        return set()
    with open(RESULTS) as handle:
        return {json.loads(line)["N"] for line in handle if line.strip()}


def main():
    os.makedirs(OUT, exist_ok=True)
    with open(LADDER) as handle:
        rows = [json.loads(line) for line in handle if line.strip()]
    finished = done_values()
    for row in rows:
        if "R" not in row or row["how"] != "optimized" or row["N"] in finished:
            continue
        n = row["N"]
        value = Fraction(row["R"])
        if ruler_score(n, row["marks"]) != value:
            raise SystemExit(f"witness mismatch at N={n}")
        started = time.time()
        with ThreadPoolExecutor(WORKERS) as pool:
            parts = list(pool.map(lambda part: run_part(n, value, part), range(PARTS)))
        verdict = "NONE" if all(p["verdict"] == "NONE" for p in parts) else "FOUND"
        record = {"N": n, "strict_below": row["R"], "verdict": verdict, "parts": PARTS, "split_level": SPLIT_LEVEL,
                  "visited": sum(p["visited"] for p in parts), "seconds": round(time.time() - started, 1),
                  "part_seconds_max": max(p["seconds"] for p in parts)}
        with open(RESULTS, "a") as handle:
            handle.write(json.dumps(record) + "\n")
            handle.flush()
            os.fsync(handle.fileno())
        print(json.dumps(record), flush=True)


if __name__ == "__main__":
    main()
