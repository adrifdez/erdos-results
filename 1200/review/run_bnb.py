import argparse
import bisect
import json
import subprocess
import sys
import time
from decimal import Decimal, getcontext
from fractions import Fraction
from math import prod

getcontext().prec = 60


def primes_up_to(n):
    return [q for q in range(2, n + 1) if all(q % d for d in range(2, int(q**0.5) + 1))]


def reciprocal_sum(primes):
    return sum((Fraction(1, p) for p in primes), Fraction(0))


def fraction_to_decimal_string(value):
    return str(Decimal(value.numerator) / Decimal(value.denominator))


def subset_sums(primes):
    sums = [(0.0, 0)]
    for i, p in enumerate(primes):
        sums += [(s + 1.0 / p, m | 1 << i) for s, m in sums]
    return sums


def sets_in_window(primes, low, high):
    half = len(primes) // 2
    left, right = primes[:half], primes[half:]
    left_sums = subset_sums(left)
    right_sums = sorted(subset_sums(right))
    right_values = [s for s, _ in right_sums]
    slack = 1e-9
    low_f, high_f = float(low), float(high)
    found = []
    for s, m in left_sums:
        start = bisect.bisect_left(right_values, low_f - s - slack)
        stop = bisect.bisect_right(right_values, high_f - s + slack)
        for t, r in right_sums[start:stop]:
            chosen = [left[i] for i in range(len(left)) if m >> i & 1] + [right[i] for i in range(len(right)) if r >> i & 1]
            total = reciprocal_sum(chosen)
            if low <= total < high:
                found.append(sorted(chosen))
    return found


def parse_found(line):
    tokens = line.split()
    residues = {}
    for token in tokens[2:]:
        p, a = token.split(":")
        p, a = int(p), int(a)
        if p in residues:
            raise ValueError(f"prime {p} used twice")
        residues[p] = a
    return residues


def verify_cover(n_max, residues):
    allowed = set(primes_up_to(n_max))
    if not set(residues) <= allowed:
        return False
    return all(any(n % p == a % p for p, a in residues.items()) for n in range(1, n_max + 1))


def run_parts(binary, n_max, limit_string, parts, split_depth, extra, cpu_list):
    processes = []
    for index in range(parts):
        command = [binary, str(n_max), limit_string, *extra]
        if parts > 1:
            command += ["--split", str(split_depth), str(parts), str(index)]
        if cpu_list:
            command = ["taskset", "-c", cpu_list[index % len(cpu_list)], "nice", "-n", "10", *command]
        processes.append(subprocess.Popen(command, stdout=subprocess.PIPE, text=True))
    found_lines, done_lines = [], []
    for process in processes:
        out, _ = process.communicate()
        for line in out.splitlines():
            if line.startswith("FOUND"):
                found_lines.append(line)
            elif line.startswith("DONE") or line.startswith("CAP"):
                done_lines.append(line)
        if process.returncode != 0:
            raise RuntimeError(f"part exited with {process.returncode}")
    return found_lines, done_lines


def done_stats(done_lines):
    nodes = 0
    seconds = []
    complete = True
    for line in done_lines:
        if line.startswith("CAP"):
            complete = False
            continue
        fields = dict(token.split("=") for token in line.split()[1:])
        nodes += int(fields["nodes"])
        seconds.append(float(fields["seconds"]))
    return nodes, seconds, complete


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("n_max", type=int)
    parser.add_argument("--claim", required=True)
    parser.add_argument("--binary", default="./bnb2")
    parser.add_argument("--flags", default="")
    parser.add_argument("--parts", type=int, default=1)
    parser.add_argument("--split-depth", type=int, default=8)
    parser.add_argument("--cpus", default="")
    parser.add_argument("--window", default="1/1000000000")
    parser.add_argument("--out", required=True)
    args = parser.parse_args()
    n_max = args.n_max
    claim = Fraction(args.claim)
    delta = Fraction(args.window)
    cpu_list = [c for c in args.cpus.split(";") if c]
    started = time.time()
    primes = primes_up_to(n_max)
    window_sets = sets_in_window(primes, claim - delta, claim)
    limit = claim - delta / 2
    limit_string = fraction_to_decimal_string(limit)
    flags = args.flags.split()
    found_lines, done_lines = run_parts(args.binary, n_max, limit_string, args.parts, args.split_depth, ["--cap", "100000", *flags], cpu_list)
    nodes, part_seconds, complete = done_stats(done_lines)
    covers_below = []
    reported = []
    for line in found_lines:
        residues = parse_found(line)
        ok = verify_cover(n_max, residues)
        value = reciprocal_sum(residues)
        reported.append({"P": sorted(residues), "value": str(value), "decimal": f"{float(value):.12f}", "covers": ok})
        if ok and value < claim:
            covers_below.append({"P": sorted(residues), "value": str(value), "decimal": f"{float(value):.12f}",
                                 "residues": sorted(residues.items())})
        if not ok:
            raise RuntimeError(f"reported cover does not verify: {line}")
    window_results = []
    for chosen in window_sets:
        found, done = run_parts(args.binary, n_max, "100", 1, 0, ["--cap", "1", "--allowed", ",".join(map(str, chosen)), *flags], cpu_list)
        feasible = False
        for line in found:
            residues = parse_found(line)
            if verify_cover(n_max, residues) and set(residues) <= set(chosen):
                feasible = True
                covers_below.append({"P": sorted(residues), "value": str(reciprocal_sum(residues)),
                                     "residues": sorted(residues.items()), "from_window": True})
        window_results.append({"set": chosen, "value": str(reciprocal_sum(chosen)), "feasible": feasible})
    result = {
        "N": n_max,
        "claim": str(claim),
        "claim_decimal": f"{float(claim):.12f}",
        "window_delta": str(delta),
        "limit_used": limit_string,
        "window_sets": window_results,
        "binary": args.binary,
        "flags": flags,
        "parts": args.parts,
        "split_depth": args.split_depth,
        "nodes": nodes,
        "part_seconds": part_seconds,
        "complete": complete,
        "reported_count": len(reported),
        "covers_below_claim": covers_below,
        "verdict": "REFUTED" if covers_below else ("NO_COVER_BELOW_CLAIM" if complete else "INCOMPLETE"),
        "wall_seconds": round(time.time() - started, 2),
    }
    with open(args.out, "w") as handle:
        json.dump(result, handle, indent=1)
    print(json.dumps({k: result[k] for k in ["N", "claim_decimal", "verdict", "nodes", "wall_seconds", "complete"]}
                     | {"window_sets": len(window_sets), "reported": len(reported)}))


if __name__ == "__main__":
    main()
