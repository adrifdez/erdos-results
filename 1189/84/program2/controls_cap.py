import argparse
import random
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from math import lcm

import bruteforce
import verify

CLASSICAL = [
    ([2, 3, 4, 6, 12], "IRREDUCIBLE"),
    ([2, 3, 4, 6], "NOT_COVERING"),
    ([2, 3, 4, 6, 12, 24], "REDUCIBLE"),
    ([3, 4, 6, 8, 12, 24], "NOT_COVERING"),
]

MODES = [
    [],
    ["--prefix", "13"],
    ["--no-split"],
    ["--split-all"],
    ["--prefix", "0"],
    ["--no-split", "--prefix", "0"],
    ["--cell-last"],
    ["--split-all", "--cell-last", "--prefix", "2"],
    ["--prefix", "13", "--cache-max", "1"],
    ["--cache-max", "5"],
    ["--no-split", "--cache-max", "3"],
]


def run_cover(binary, moduli, extra=(), mode="solve", timeout=None):
    command = [binary, *extra, mode, *map(str, moduli)]
    completed = subprocess.run(command, capture_output=True, text=True, timeout=timeout)
    if completed.returncode not in (0, 2):
        return "ERROR", completed.stdout + completed.stderr
    return completed.stdout, completed.stdout


def solve_verdict(binary, moduli, extra=()):
    out, raw = run_cover(binary, moduli, extra)
    if out == "ERROR":
        return "ERROR"
    match = re.search(r"verdict=(\S+)", out)
    if not match:
        return "ERROR"
    if match.group(1) == "COVERS" and verify.check_line(out, moduli) != "ok":
        return "BAD_COVERING"
    return match.group(1)


def irr_verdict(binary, moduli, extra=()):
    out, raw = run_cover(binary, moduli, extra, mode="irr")
    if out == "ERROR":
        return "ERROR"
    match = re.search(r"irreducibility .* result=(\S+)", out)
    return match.group(1) if match else "ERROR"


def random_sets(count, seed, max_product=300000):
    rng = random.Random(seed)
    bases = [24, 36, 48, 60, 72, 90, 120, 180, 360, 420, 240, 144, 210, 1260]
    produced = []
    attempts = 0
    while len(produced) < count and attempts < 500000:
        attempts += 1
        L = rng.choice(bases)
        divisors = [d for d in range(2, min(L, 127) + 1) if L % d == 0]
        small = [d for d in divisors if d <= 12]
        size = rng.randint(3, 9)
        pool = small if rng.random() < 0.5 else divisors
        if size > len(pool):
            continue
        moduli = sorted(rng.sample(pool, size))
        product = 1
        for m in moduli:
            product *= m
        if product > max_product:
            continue
        density = sum(1 / m for m in moduli)
        if density < 1 and rng.random() < 0.85:
            continue
        produced.append(moduli)
    return produced


def brute_force_comparison(binaries, count, seed, modes):
    sets = random_sets(count, seed)
    disagreements = {}
    covering = 0
    for moduli in sets:
        truth = "COVERS" if bruteforce.covers(moduli) else "NOT_COVERING"
        covering += truth == "COVERS"
        for name, binary in binaries.items():
            for extra in modes:
                got = solve_verdict(binary, moduli, extra)
                if got != truth:
                    disagreements.setdefault((name, " ".join(extra) or "default"), []).append((moduli, truth, got))
    return sets, covering, disagreements


def count_comparison(binary, count, seed):
    sets = [s for s in random_sets(count * 3, seed + 7, max_product=100000) if sum(1 / m for m in s) >= 1][:count]
    wrong = []
    total = 0
    for moduli in sets:
        truth = bruteforce.count_coverings(moduli)
        total += truth
        out, raw = run_cover(binary, moduli, mode="count")
        match = re.search(r"coverings=(\d+) complete", out) if out != "ERROR" else None
        got = int(match.group(1)) if match else None
        if got != truth:
            wrong.append((moduli, truth, got))
    return len(sets), total, wrong


def irreducibility_comparison(binary, count, seed):
    rng = random.Random(seed)
    sets = [s for s in random_sets(count * 4, seed + 1) if sum(1 / m for m in s) >= 1][:count]
    tally = {}
    wrong = []
    for moduli in sets:
        truth = bruteforce.irreducibility(moduli)
        tally[truth] = tally.get(truth, 0) + 1
        got = irr_verdict(binary, moduli)
        if got != truth:
            wrong.append((moduli, truth, got))
    return tally, wrong


def medium_sets(count, seed):
    rng = random.Random(seed)
    bases = [360, 720, 1440, 2520, 5040, 1260, 840]
    produced = []
    while len(produced) < count:
        L = rng.choice(bases)
        divisors = [d for d in range(2, 81) if L % d == 0]
        size = rng.randint(8, min(16, len(divisors)))
        moduli = sorted(rng.sample(divisors, size))
        density = sum(1 / m for m in moduli)
        if 1.0 <= density <= 1.7:
            produced.append(moduli)
    return produced


def cross_mode_comparison(binary, count, seed, workers, limit):
    sets = medium_sets(count, seed)
    reference_mode = ["--no-split", "--prefix", "0", "--time", str(limit)]
    other_modes = [["--time", str(limit)], ["--prefix", "13", "--time", str(limit)], ["--split-all", "--time", str(limit)], ["--prefix", "0", "--time", str(limit)], ["--prefix", "6", "--time", str(limit)]]

    def evaluate(moduli):
        reference = solve_verdict(binary, moduli, reference_mode)
        others = [solve_verdict(binary, moduli, mode) for mode in other_modes]
        return moduli, reference, others

    with ThreadPoolExecutor(workers) as pool:
        results = list(pool.map(evaluate, sets))
    decided = [r for r in results if r[1] in ("COVERS", "NOT_COVERING")]
    conflicts = []
    for moduli, reference, others in decided:
        for mode, verdict in zip(other_modes, others):
            if verdict in ("COVERS", "NOT_COVERING") and verdict != reference:
                conflicts.append((moduli, reference, " ".join(mode), verdict))
            if verdict not in ("COVERS", "NOT_COVERING", "TIMEOUT"):
                conflicts.append((moduli, reference, " ".join(mode), verdict))
    tally = {}
    for _, reference, _ in decided:
        tally[reference] = tally.get(reference, 0) + 1
    return len(sets), tally, conflicts


def published_irreducibility(binary, moduli, workers, search):
    moduli = sorted(moduli)
    full = solve_verdict(binary, moduli, search)
    subsets = [[x for x in moduli if x != m] for m in moduli]
    with ThreadPoolExecutor(workers) as pool:
        verdicts = list(pool.map(lambda s: solve_verdict(binary, s, search), subsets))
    if full != "COVERS":
        return f"full set {full}"
    covering = [m for m, v in zip(moduli, verdicts) if v == "COVERS"]
    if covering:
        return f"REDUCIBLE (covering without {covering})"
    if all(v == "NOT_COVERING" for v in verdicts):
        return "IRREDUCIBLE"
    return f"UNKNOWN {verdicts}"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--binary", default="./cover")
    parser.add_argument("--broken", nargs="*", default=[])
    parser.add_argument("--random", type=int, default=300)
    parser.add_argument("--irr", type=int, default=60)
    parser.add_argument("--count", type=int, default=60)
    parser.add_argument("--seed", type=int, default=1189)
    parser.add_argument("--witness", default=None)
    parser.add_argument("--residues", default=None)
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--search", nargs="*", default=["--prefix", "13"])
    parser.add_argument("--cross", type=int, default=0)
    parser.add_argument("--cross-limit", type=int, default=30)
    args = parser.parse_args()

    failures = 0
    print("== classical controls")
    for moduli, expected in CLASSICAL:
        got = irr_verdict(args.binary, moduli)
        status = "ok" if got == expected else "FAIL"
        failures += status != "ok"
        print(f"{status} {moduli} expected {expected} got {got}")

    print(f"== brute force comparison on {args.random} random sets, {len(MODES)} search modes")
    t0 = time.time()
    sets, covering, disagreements = brute_force_comparison({"cover": args.binary}, args.random, args.seed, MODES)
    print(f"{len(sets)} sets, {covering} covering, {len(sets) - covering} not covering, {time.time() - t0:.1f}s")
    for key, items in disagreements.items():
        failures += 1
        print(f"FAIL {key}: {len(items)} disagreements, first {items[:3]}")
    if not disagreements:
        print("ok all modes agree with brute force")

    print(f"== exhaustive count of covering residue choices, plain search against brute force, {args.count} sets")
    sets_counted, total, wrong = count_comparison(args.binary, args.count, args.seed)
    print(f"{sets_counted} sets, {total} covering residue choices in total")
    if wrong:
        failures += 1
        print(f"FAIL {len(wrong)} disagreements, first {wrong[:3]}")
    else:
        print("ok counts agree")

    print(f"== brute force irreducibility comparison on {args.irr} random sets")
    tally, wrong = irreducibility_comparison(args.binary, args.irr, args.seed)
    print(f"brute force verdicts {tally}")
    if wrong:
        failures += 1
        print(f"FAIL {len(wrong)} disagreements, first {wrong[:3]}")
    else:
        print("ok irreducibility verdicts agree")

    if args.cross:
        print(f"== cross-mode comparison on {args.cross} medium sets (plain search as reference, {args.cross_limit}s limit)")
        t0 = time.time()
        total, tally, conflicts = cross_mode_comparison(args.binary, args.cross, args.seed, args.workers, args.cross_limit)
        print(f"{total} sets, plain search decided {tally}, {time.time() - t0:.1f}s")
        if conflicts:
            failures += 1
            print(f"FAIL {len(conflicts)} conflicts, first {conflicts[:3]}")
        else:
            print("ok no conflicts")

    if args.residues:
        print("== published residues")
        with open(args.residues) as handle:
            for line in handle:
                if line.startswith("#") or not line.strip():
                    continue
                outcome = verify.check_line(line)
                failures += outcome != "ok"
                print(f"{outcome} {line.strip()[:60]}...")

    if args.witness:
        print("== published irreducible coverings")
        with open(args.witness) as handle:
            for line in handle:
                parts = line.split()
                if not parts:
                    continue
                name, moduli = parts[0], [int(v) for v in parts[1:]]
                t0 = time.time()
                outcome = published_irreducibility(args.binary, moduli, args.workers, args.search)
                failures += outcome != "IRREDUCIBLE"
                print(f"{name} ({len(moduli)} moduli, max {max(moduli)}): {outcome} in {time.time() - t0:.1f}s")

    for broken in args.broken:
        print(f"== broken variant {broken}")
        bad = 0
        for moduli, expected in CLASSICAL:
            if irr_verdict(broken, moduli) != expected:
                bad += 1
        _, _, disagreements = brute_force_comparison({"broken": broken}, args.random, args.seed, [[], ["--split-all", "--prefix", "2"], ["--no-split"]])
        wrong = sum(len(v) for v in disagreements.values())
        _, _, count_wrong = count_comparison(broken, args.count, args.seed)
        print(f"classical controls failed: {bad}; brute force disagreements: {wrong}; count disagreements: {len(count_wrong)}")
        if count_wrong:
            print(f"  count example: {count_wrong[0]}")
        wrong += len(count_wrong)
        if disagreements:
            key, items = next(iter(disagreements.items()))
            print(f"  example ({key[1]}): {items[0]}")
        if bad == 0 and wrong == 0:
            failures += 1
            print("FAIL broken variant was not detected")
        else:
            print("ok broken variant detected")

    print(f"== {'ALL CONTROLS PASSED' if failures == 0 else f'{failures} FAILURES'}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
