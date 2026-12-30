import argparse
import itertools
import random
import subprocess
import sys
import time

import check_witness
import brute

PUBLISHED = {
    1: (3, [0]),
    2: (8, [0, 1]),
    3: (14, [0, 1, 7]),
    4: (26, [0, 2, 3, 5]),
    5: (39, [0, 1, 2, 5, 24]),
    6: (94, [0, 2, 3, 4, 5, 7]),
    7: (118, [0, 2, 3, 4, 5, 7, 93]),
    8: (149, [0, 2, 3, 7, 18, 25, 34, 35]),
    9: (179, [0, 2, 3, 10, 15, 18, 19, 35, 82]),
    10: (302, [0, 1, 4, 5, 8, 9, 72, 73, 86, 87]),
    11: (395, [0, 1, 2, 4, 5, 9, 58, 73, 77, 104, 216]),
    12: (534, [0, 1, 2, 5, 6, 8, 9, 55, 59, 63, 64, 166]),
    13: (591, [0, 1, 3, 4, 7, 11, 22, 32, 75, 96, 104, 107, 370]),
    14: (802, [0, 1, 7, 8, 9, 26, 32, 36, 41, 59, 95, 108, 243, 310]),
    15: (958, [0, 1, 2, 8, 9, 10, 16, 17, 63, 79, 174, 175, 333, 341, 532]),
}
WITNESS_16 = (1271, [0, 1, 5, 7, 8, 14, 16, 17, 21, 25, 45, 60, 144, 206, 208, 279])
WITNESS_16_1270 = (1270, [0, 1, 4, 5, 6, 7, 16, 17, 20, 21, 24, 25, 44, 45, 278, 279])

failures = []


def report(ok, text):
    print(("PASS " if ok else "FAIL ") + text, flush=True)
    if not ok:
        failures.append(text)


def run_main(binary, n, k, threads, extra=()):
    cmd = [binary, str(n), str(k), "--threads", str(threads), *extra]
    start = time.time()
    out = subprocess.run(cmd, capture_output=True, text=True, check=False)
    elapsed = time.time() - start
    result = None
    shifts = None
    nodes = None
    for line in out.stdout.splitlines():
        if line.startswith("RESULT FOUND"):
            result = "FOUND"
            shifts = [int(x) for x in line.split("shifts=")[1].split(",")]
        elif line.startswith("RESULT NONE"):
            result = "NONE"
            nodes = int(line.split("nodes=")[1].split()[0])
    if result is None:
        raise RuntimeError(f"no result from {' '.join(cmd)}:\n{out.stdout}\n{out.stderr}")
    return result, shifts, nodes, elapsed


def covers(shifts, n):
    return check_witness.first_uncovered(shifts, n) is None


def found_and_valid(result, shifts, n, k):
    return result == "FOUND" and len(shifts) <= k and len(set(shifts)) == len(shifts) and covers(shifts, n)


def checker_controls():
    for k, (m, wit) in sorted(PUBLISHED.items()):
        report(covers(wit, m), f"checker accepts published k={k} witness at N={m}")
        report(not covers(wit, m + 1), f"checker rejects published k={k} witness at N={m + 1}")
        for i in range(len(wit)):
            removed = wit[:i] + wit[i + 1 :]
            report(not covers(removed, m), f"checker rejects k={k} witness without shift {wit[i]}")
        changed = sorted(set(wit[:-1] + [wit[-1] + 1]))
        report(not covers(changed, m), f"checker rejects k={k} witness with {wit[-1]} changed to {wit[-1] + 1}")
    n16, w16 = WITNESS_16
    report(covers(w16, n16), f"checker accepts the 16-shift witness at N={n16}")
    report(not covers(w16, n16 + 1), f"checker rejects the 16-shift witness at N={n16 + 1}")
    for i in range(len(w16)):
        removed = w16[:i] + w16[i + 1 :]
        report(not covers(removed, n16), f"checker rejects the 16-shift witness without shift {w16[i]}")


def brute_controls(binary, threads, kmax_brute):
    for k in range(1, kmax_brute + 1):
        m = PUBLISHED[k][0]
        if k <= 4:
            n_values = range(2, m + 4)
        else:
            n_values = range(m - 2, m + 3)
        for n in n_values:
            expected = brute.coverable(n, k)
            result, shifts, _, _ = run_main(binary, n, k, threads)
            agree = (result == "FOUND") == expected
            if result == "FOUND":
                agree = agree and found_and_valid(result, shifts, n, k)
            report(agree, f"brute force k={k} N={n}: brute={'cover' if expected else 'none'} main={result}")


def threshold_controls(binary, threads, kmax, split, times):
    for k in range(1, kmax + 1):
        m, _ = PUBLISHED[k]
        extra = ["--split", str(split)] if k >= 12 else []
        result, shifts, _, t1 = run_main(binary, m, k, threads, extra)
        report(found_and_valid(result, shifts, m, k), f"M({k}): cover of [2,{m}] found in {t1:.2f}s: {shifts}")
        result, _, nodes, t2 = run_main(binary, m + 1, k, threads, extra)
        report(result == "NONE", f"M({k}): no cover of [2,{m + 1}], {nodes} nodes, {t2:.2f}s")
        times.append((k, m, t1, m + 1, t2, nodes))


def must_succeed_controls(binary, threads, split, n_list):
    for n in n_list:
        result, shifts, _, t = run_main(binary, n, 16, threads, ["--split", str(split)])
        report(found_and_valid(result, shifts, n, 16), f"k=16 N={n}: cover found in {t:.1f}s: {shifts}")


def random_cover(k, rng, n_limit):
    shifts = [0]
    while len(shifts) < k:
        n = check_witness.first_uncovered(shifts, n_limit)
        if n is None:
            break
        options = [n - p for p in range(2, n + 1) if check_witness.is_prime(p) and n - p not in shifts]
        shifts.append(rng.choice(options))
    return sorted(shifts)


def follow_controls(binary, seed, count):
    cases = [(k, m, wit) for k, (m, wit) in sorted(PUBLISHED.items())]
    cases.append((16, WITNESS_16[0], WITNESS_16[1]))
    cases.append((16, WITNESS_16_1270[0], WITNESS_16_1270[1]))
    rng = random.Random(seed)
    for _ in range(count):
        k = rng.randint(6, 16)
        shifts = random_cover(k, rng, 2000)
        cases.append((k, check_witness.largest_covered(shifts), shifts))
    for k, n, wit in cases:
        result, found, _, t = run_main(binary, n, k, 1, ["--follow", ",".join(map(str, wit))])
        report(found_and_valid(result, found, n, k), f"follow k={k} N={n}: the search along the path of {wit} keeps it and finds {found}")


def planted_controls(binary, threads, count, seed):
    rng = random.Random(seed + 1)
    for _ in range(count):
        k = rng.randint(6, 13)
        shifts = random_cover(k, rng, 2000)
        n = check_witness.largest_covered(shifts)
        result, found, _, t = run_main(binary, n, k, threads, ["--split", "6"])
        report(found_and_valid(result, found, n, k), f"planted k={k} shifts={shifts} cover [2,{n}]: main found {found} in {t:.2f}s")


def ablation_controls(binary, threads, kmax):
    variants = [
        ["--no-pair-exclusion"],
        ["--pair", "0"],
        ["--no-mod6"],
        ["--no-precheck"],
        ["--lazy", "0"],
        ["--no-exclusion", "--pair", "0"],
        ["--rounds", "1", "--order", "1"],
    ]
    for variant in variants:
        for k in range(1, kmax + 1):
            m, _ = PUBLISHED[k]
            r1, s1, _, _ = run_main(binary, m, k, threads, variant)
            r2, _, _, _ = run_main(binary, m + 1, k, threads, variant)
            ok = found_and_valid(r1, s1, m, k) and r2 == "NONE"
            report(ok, f"variant {' '.join(variant)} reproduces M({k}) = {m}")


def broken_control(binary, threads, kmax):
    disagreements = []
    for k in range(1, kmax + 1):
        m, _ = PUBLISHED[k]
        r1, s1, _, _ = run_main(binary, m, k, threads, ["--broken"])
        r2, _, _, _ = run_main(binary, m + 1, k, threads, ["--broken"])
        if not (found_and_valid(r1, s1, m, k) and r2 == "NONE"):
            disagreements.append(k)
    report(bool(disagreements), f"--broken (single-element terms dropped from the parity bound) disagrees for k in {disagreements}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin", default="./cover32")
    parser.add_argument("--threads", type=int, default=2)
    parser.add_argument("--kmax", type=int, default=13)
    parser.add_argument("--kmax-brute", type=int, default=5)
    parser.add_argument("--kmax-ablation", type=int, default=11)
    parser.add_argument("--split", type=int, default=6)
    parser.add_argument("--must-succeed", default="1210,1270")
    parser.add_argument("--planted", type=int, default=6)
    parser.add_argument("--seed", type=int, default=32)
    parser.add_argument("--follow", type=int, default=20)
    args = parser.parse_args()
    times = []
    checker_controls()
    brute_controls(args.bin, args.threads, args.kmax_brute)
    broken_control(args.bin, args.threads, 9)
    ablation_controls(args.bin, args.threads, args.kmax_ablation)
    follow_controls(args.bin, args.seed, args.follow)
    planted_controls(args.bin, args.threads, args.planted, args.seed)
    threshold_controls(args.bin, args.threads, args.kmax, args.split, times)
    if args.must_succeed:
        must_succeed_controls(args.bin, args.threads, args.split, [int(x) for x in args.must_succeed.split(",")])
    print("threshold times (k, N_cover, sec, N_none, sec, nodes):")
    for row in times:
        print("  " + " ".join(str(x) if not isinstance(x, float) else f"{x:.2f}" for x in row))
    if failures:
        print(f"CONTROLS FAILED: {len(failures)}")
        for f in failures:
            print("  " + f)
        sys.exit(1)
    print("CONTROLS PASSED")


if __name__ == "__main__":
    main()
