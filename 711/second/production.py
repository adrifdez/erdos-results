#!/usr/bin/env python3
import json
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import derive
import summarize

BINARY = os.environ.get("BIN", os.path.join(HERE, "build", "sweep711"))
RESULTS = os.environ.get("RESULTS_DIR", os.path.join(HERE, "results"))
THREADS = os.environ.get("THREADS", "8")
PIECES = int(os.environ.get("PIECES", "240"))
TARGETS = [int(v) for v in os.environ.get("PROD_N", "29 30").split()]
FIRST_T = int(os.environ.get("PROD_T0", "68"))
LAST_T = int(os.environ.get("PROD_TMAX", "120"))
DERIVE_ONLY = os.environ.get("DERIVE_ONLY", "0") == "1"


def log(message):
    stamp = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    line = f"{stamp} {message}"
    print(line, flush=True)
    with open(os.path.join(RESULTS, "production.log"), "a") as handle:
        handle.write(line + "\n")


def full_sweep(n, t):
    directory = os.path.join(RESULTS, f"n{n}_t{t}")
    env = dict(os.environ, THREADS=THREADS, PIECES=str(PIECES), BIN=BINARY)
    begin = time.time()
    subprocess.run([os.path.join(HERE, "sweep.sh"), str(n), str(t), directory], env=env, check=True)
    result = summarize.summarize(directory, n, t, PIECES)
    result["wall_seconds_this_run"] = round(time.time() - begin, 1)
    if result["problems"]:
        raise SystemExit(f"sweep n={n} t={t} has problems: {result['problems'][:5]}")
    return result, os.path.join(directory, "deficient.txt")


def starts_of(path):
    with open(path) as handle:
        return [int(line.split()[1]) for line in handle if line.startswith("D ")]


def run_target(n):
    history = []
    list_path = None
    t = FIRST_T
    while t <= LAST_T:
        derived = None
        if list_path is not None:
            derived_path = os.path.join(RESULTS, f"n{n}_t{t}_derived.txt")
            derived = derive.derive(BINARY, list_path, n, t - 1, derived_path)
            log(f"n={n} t={t} derived from t={t - 1}: {json.dumps(derived)}")
        if DERIVE_ONLY and derived is not None:
            count = derived["deficient"]
            entry = {"t": t, "deficient": count, "source": "derived", "candidates": derived["candidates"]}
            list_path = derived_path
        else:
            result, sweep_list = full_sweep(n, t)
            count = result["deficient"]
            entry = {"t": t, "deficient": count, "source": "full sweep", "cpu_seconds": result["cpu_seconds"],
                     "eighths": result["eighths"], "reflection_symmetric": result["reflection_symmetric"],
                     "minimal_obstacle_patterns": result["minimal_obstacle_patterns"], "first": result["first"],
                     "last": result["last"]}
            if derived is not None:
                agree = starts_of(derived_path) == starts_of(sweep_list)
                entry["derived_agrees"] = agree
                if not agree:
                    raise SystemExit(f"n={n} t={t}: derived list differs from full sweep")
            if not result["reflection_symmetric"]:
                raise SystemExit(f"n={n} t={t}: deficient set not reflection symmetric")
            list_path = sweep_list
        log(f"n={n} t={t} {json.dumps(entry)}")
        history.append(entry)
        if count == 0:
            break
        t += 1
    deficient_lengths = [e["t"] for e in history if e["deficient"] > 0]
    final = {"n": n, "lengths": history}
    if history and history[-1]["deficient"] == 0 and deficient_lengths:
        largest = max(deficient_lengths)
        final["largest_deficient_t"] = largest
        final["M"] = largest + 2
        source = os.path.join(RESULTS, f"n{n}_t{largest}", "deficient.txt")
        if not os.path.exists(source):
            source = os.path.join(RESULTS, f"n{n}_t{largest}_derived.txt")
        lines = open(source).read().splitlines()
        final["windows_at_largest_t_file"] = os.path.relpath(source, RESULTS)
        final["windows_at_largest_t_count"] = len(lines)
        if len(lines) <= 5000:
            final["windows_at_largest_t"] = lines
    with open(os.path.join(RESULTS, f"final_n{n}.json"), "w") as handle:
        json.dump(final, handle, indent=1)
    log(f"n={n} final M={final.get('M')} largest_deficient_t={final.get('largest_deficient_t')}")
    return final


def main():
    os.makedirs(RESULTS, exist_ok=True)
    log(f"production start targets={TARGETS} first_t={FIRST_T} threads={THREADS} derive_only={DERIVE_ONLY}")
    finals = {n: run_target(n) for n in TARGETS}
    if 29 in finals and 30 in finals:
        for entry in finals[29]["lengths"]:
            t = entry["t"]
            small = os.path.join(RESULTS, f"n29_t{t}", "deficient.txt")
            large = os.path.join(RESULTS, f"n30_t{t}", "deficient.txt")
            if os.path.exists(small) and os.path.exists(large):
                contained = set(starts_of(small)) <= set(starts_of(large))
                log(f"t={t} deficient(29) subset of deficient(30): {contained}")
                if not contained:
                    raise SystemExit("monotonicity in n violated")
    log("production done")
    return 0


if __name__ == "__main__":
    sys.exit(main())
