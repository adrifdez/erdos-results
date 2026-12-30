#!/usr/bin/env python3
import concurrent.futures
import json
import os
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import check_witness
import derive
import summarize

BINARY = os.environ.get("BIN", os.path.join(HERE, "build", "sweep711"))
OUT = os.environ.get("CONTROLS_DIR", os.path.join(HERE, "controls"))
THREADS = int(os.environ.get("THREADS", "8"))
GROUPS = os.environ.get("CONTROL_GROUPS", "brute,verify,table,derivation,witness,sample,mustfail").split(",")
TABLE_RANGE = [int(v) for v in os.environ.get("TABLE_RANGE", "17-28").split("-")]

PUBLISHED_M = {1: 2, 13: 25, 14: 27, 15: 29, 16: 31, 17: 34, 18: 35, 19: 40, 20: 43, 21: 43, 22: 49, 23: 52, 24: 52,
               25: 58, 26: 61, 27: 64, 28: 67}
PUBLISHED_M.update({n: 2 * n - 1 for n in range(2, 13)})
SMALL_COUNTS = {1: 1, 2: 2, 3: 1, 4: 1, 5: 3, 6: 2, 7: 10, 8: 15, 9: 35, 10: 28, 11: 254, 12: 210}
TABLE_COUNTS = {13: 2312, 14: 2000, 15: 1716, 16: 3021, 17: 32, 18: 40252, 19: 264, 20: 286, 21: 286, 22: 624,
                23: 1664, 24: 11596, 25: 2652, 26: 19380, 27: 1292, 28: 41344}
EXPECTED_COUNTS = dict(SMALL_COUNTS)
EXPECTED_COUNTS.update(TABLE_COUNTS)

results = []


def log(message):
    stamp = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    line = f"{stamp} {message}"
    print(line, flush=True)
    with open(os.path.join(OUT, "controls.log"), "a") as handle:
        handle.write(line + "\n")


def record(name, passed, detail):
    results.append({"control": name, "passed": bool(passed), "detail": detail})
    log(f"{'PASS' if passed else 'FAIL'} {name} {json.dumps(detail)}")


def single_piece(n, t, flags=()):
    output = subprocess.run([BINARY, "sweep", str(n), str(t), "1", "0", *flags], capture_output=True, text=True)
    if output.returncode != 0:
        return None, output.stdout + output.stderr
    starts = [int(line.split()[1]) for line in output.stdout.splitlines() if line.startswith("D ")]
    summary = [line for line in output.stdout.splitlines() if line.startswith("S ")][0]
    return starts, summary


def full_sweep(n, t, tag, flags=(), pieces=240):
    directory = os.path.join(OUT, "sweeps", f"n{n}_t{t}{tag}")
    env = dict(os.environ, THREADS=str(THREADS), PIECES=str(pieces), BIN=BINARY)
    begin = time.time()
    status = subprocess.run([os.path.join(HERE, "sweep.sh"), str(n), str(t), directory, *flags], env=env,
                            capture_output=True, text=True)
    wall = time.time() - begin
    if status.returncode != 0:
        return None, {"error": status.stdout[-2000:] + status.stderr[-2000:], "wall_seconds": round(wall, 2)}
    result = summarize.summarize(directory, n, t, pieces)
    result["wall_seconds"] = round(wall, 2)
    result["threads"] = THREADS
    return result, directory


def brute_job(n, t):
    return n, t, check_witness.brute_deficient(n, t)


def group_brute():
    for n in range(1, 13):
        value, largest = check_witness.brute_maximum(n)
        count = len(check_witness.brute_deficient(n, value - 2))
        record(f"brute_M_n{n}", value == PUBLISHED_M[n] and count == SMALL_COUNTS[n],
               {"M": value, "expected_M": PUBLISHED_M[n], "count_at_M-2": count, "expected": SMALL_COUNTS[n]})
    for n in range(2, 13):
        mismatched = []
        for t in range(1, PUBLISHED_M[n]):
            python_list = check_witness.brute_deficient(n, t)
            c_list, summary = single_piece(n, t, ["--verify"])
            if c_list != python_list:
                mismatched.append(t)
        record(f"brute_vs_c_n{n}_all_t", not mismatched,
               {"lengths": f"1..{PUBLISHED_M[n] - 1}", "mismatched_lengths": mismatched})
    jobs = [(n, PUBLISHED_M[n] - d) for n in range(13, 17) for d in (2, 1)]
    begin = time.time()
    with concurrent.futures.ProcessPoolExecutor(max_workers=THREADS) as pool:
        brute_lists = {(n, t): found for n, t, found in pool.map(brute_job, *zip(*jobs))}
    log(f"python brute force for n=13..16 took {time.time() - begin:.1f} s")
    for n, t in jobs:
        expected = TABLE_COUNTS[n] if t == PUBLISHED_M[n] - 2 else 0
        c_list, summary = single_piece(n, t, ["--verify"])
        python_list = brute_lists[(n, t)]
        record(f"brute_vs_c_n{n}_t{t}", c_list == python_list and len(python_list) == expected,
               {"python": len(python_list), "c": None if c_list is None else len(c_list), "expected": expected,
                "identical_lists": c_list == python_list})


def group_verify():
    for n in range(13, 23):
        for d in (2, 1):
            t = PUBLISHED_M[n] - d
            expected = EXPECTED_COUNTS[n] if d == 2 else 0
            result, directory = full_sweep(n, t, "_verify", ["--verify"])
            if result is None:
                record(f"verify_n{n}_t{t}", False, directory)
                continue
            record(f"verify_n{n}_t{t}", not result["problems"] and result["deficient"] == expected,
                   {"deficient": result["deficient"], "expected": expected, "wall_seconds": result["wall_seconds"]})
    for n in range(13, 27):
        t = PUBLISHED_M[n] - 2
        fast, fast_dir = full_sweep(n, t, "")
        generic, generic_dir = full_sweep(n, t, "_generic", ["--generic"])
        if fast is None or generic is None:
            record(f"generic_vs_fast_n{n}_t{t}", False, {"fast": fast_dir, "generic": generic_dir})
            continue
        same = open(os.path.join(fast_dir, "deficient.txt")).read() == open(
            os.path.join(generic_dir, "deficient.txt")).read()
        record(f"generic_vs_fast_n{n}_t{t}", same and fast["deficient"] == EXPECTED_COUNTS[n],
               {"fast": fast["deficient"], "generic": generic["deficient"], "identical_lists": same,
                "fast_cpu_seconds": fast["cpu_seconds"], "generic_cpu_seconds": generic["cpu_seconds"]})


def group_table():
    timings = []
    for n in range(TABLE_RANGE[0], TABLE_RANGE[1] + 1):
        t_low = PUBLISHED_M[n] - 2
        low, low_dir = full_sweep(n, t_low, "")
        high, high_dir = full_sweep(n, t_low + 1, "")
        if low is None or high is None:
            record(f"table_n{n}", False, {"low": low_dir, "high": high_dir})
            continue
        derived_path = os.path.join(OUT, "sweeps", f"n{n}_t{t_low + 1}_derived.txt")
        derived = derive.derive(BINARY, os.path.join(low_dir, "deficient.txt"), n, t_low, derived_path)
        verified = subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), "file", str(n), str(t_low),
                                   os.path.join(low_dir, "deficient.txt")], capture_output=True, text=True)
        detail = {"t": t_low, "deficient": low["deficient"], "expected": TABLE_COUNTS[n],
                  "deficient_at_t+1": high["deficient"], "derived_at_t+1": derived["deficient"],
                  "derivation_candidates": derived["candidates"], "reflection_symmetric": low["reflection_symmetric"],
                  "checker": verified.stdout.strip(), "wall_seconds": [low["wall_seconds"], high["wall_seconds"]],
                  "cpu_seconds": [low["cpu_seconds"], high["cpu_seconds"]], "threads": THREADS}
        passed = (not low["problems"] and not high["problems"] and low["deficient"] == TABLE_COUNTS[n] and
                  high["deficient"] == 0 and derived["deficient"] == 0 and low["reflection_symmetric"] and
                  verified.returncode == 0)
        record(f"table_n{n}", passed, detail)
        timings.append({"n": n, "t": t_low, "windows": low["windows"], "wall_seconds": low["wall_seconds"],
                        "cpu_seconds": low["cpu_seconds"], "t+1_wall_seconds": high["wall_seconds"],
                        "t+1_cpu_seconds": high["cpu_seconds"], "threads": THREADS})
        if n == 27:
            record("fine_n27_t62", low["first"] == 4686508 and low["last"] == 80308746631 and
                   low["eighths"] == [161, 162, 162, 161, 161, 162, 162, 161] and
                   low["minimal_obstacle_patterns"] == {"21.22.23.24.25.26.27": 1292},
                   {"first": low["first"], "last": low["last"], "eighths": low["eighths"],
                    "patterns": low["minimal_obstacle_patterns"]})
        if n == 28:
            record("fine_n28_t65", low["eighths"] == [5168] * 8 and
                   low["minimal_obstacle_patterns"] == {"22.24.25.26.27.28": 29716, "22.23.24.25.26.28": 11628},
                   {"eighths": low["eighths"], "patterns": low["minimal_obstacle_patterns"]})
    with open(os.path.join(OUT, "timings.json"), "w") as handle:
        json.dump(timings, handle, indent=1)


def check_line(n, t, a):
    output = subprocess.run([BINARY, "check", str(n), str(t), str(a)], capture_output=True, text=True, check=True)
    return output.stdout.strip()


def python_obstacle(n, t, a, moduli):
    return subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), "obstacle", str(n), str(t), str(a),
                           ",".join(map(str, moduli))], capture_output=True, text=True)


def python_system(n, t, a, values):
    return subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), "system", str(n), str(t), str(a),
                           *map(str, values)], capture_output=True, text=True)


def listed(n, t, a):
    path = os.path.join(OUT, "sweeps", f"n{n}_t{t}", "deficient.txt")
    if not os.path.exists(path):
        return None
    with open(path) as handle:
        return any(line.split()[1] == str(a) for line in handle)


def group_derivation():
    for n, t in ((18, 32), (24, 49)):
        low, low_dir = full_sweep(n, t, "")
        high, high_dir = full_sweep(n, t + 1, "")
        if low is None or high is None:
            record(f"derivation_n{n}_t{t}", False, {"low": low_dir, "high": high_dir})
            continue
        derived_path = os.path.join(OUT, "sweeps", f"n{n}_t{t + 1}_derived.txt")
        derived = derive.derive(BINARY, os.path.join(low_dir, "deficient.txt"), n, t, derived_path)
        same = derive.read_starts(derived_path) == derive.read_starts(os.path.join(high_dir, "deficient.txt"))
        record(f"derivation_n{n}_t{t}_to_t{t + 1}", same and high["deficient"] == TABLE_COUNTS[n],
               {"deficient_at_t": low["deficient"], "candidates": derived["candidates"],
                "derived_at_t+1": derived["deficient"], "full_sweep_at_t+1": high["deficient"],
                "expected_at_t+1": TABLE_COUNTS[n], "identical_lists": same})


def group_witness():
    cases = [(17, 32, 485750, None), (27, 62, 37550594908, None), (27, 62, 4686508, None),
             (27, 62, 80308746631, None), (28, 65, 421829, [22, 24, 25, 26, 27, 28]),
             (28, 65, 57399520707, None), (29, 68, 21348171603, [23, 24, 25, 26, 27, 29]),
             (29, 68, 3298730, [23, 24, 25, 26, 27, 29]), (30, 68, 3298730, [23, 24, 25, 26, 27, 29])]
    for n, t, a, published in cases:
        line = check_line(n, t, a)
        is_deficient = line.startswith("D ")
        start, konig, minimal = check_witness.parse_deficient_line(line) if is_deficient else (a, [], [])
        konig_ok = is_deficient and python_obstacle(n, t, a, konig).returncode == 0
        published_ok = published is None or python_obstacle(n, t, a, published).returncode == 0
        in_list = listed(n, t, a)
        record(f"witness_deficient_n{n}_t{t}_a{a}", is_deficient and konig_ok and published_ok and in_list is not False,
               {"line": line, "python_obstacle_check": konig_ok, "published_obstacle_check": published_ok,
                "in_sweep_list": in_list})
    line = check_line(29, 69, 21348171603)
    values = [int(v) for v in line.split()[2:]] if line.startswith("G ") else []
    system_ok = bool(values) and python_system(29, 69, 21348171603, values).returncode == 0
    record("witness_good_n29_t69_a21348171603", system_ok, {"line": line})
    line68 = check_line(29, 68, 21348171603)
    record("f29_at_21348171602_is_70", line68.startswith("D ") and system_ok,
           {"W68": line68.split()[0], "W69": line.split()[0]})


def piece_run(job):
    n, t, piece, flags = job
    begin = time.time()
    output = subprocess.run([BINARY, "sweep", str(n), str(t), "240", str(piece), *flags], capture_output=True,
                            text=True)
    wall = time.time() - begin
    lines = output.stdout.splitlines()
    starts = [int(line.split()[1]) for line in lines if line.startswith("D ")]
    summary = [summarize.parse_summary(line) for line in lines if line.startswith("S ")]
    tag = "generic" if flags else "fast"
    with open(os.path.join(OUT, "samples", f"n{n}_t{t}_p{piece:03d}_{tag}.txt"), "w") as handle:
        handle.write(output.stdout)
    return job, output.returncode, starts, (summary[0] if summary else None), wall


def group_sample():
    os.makedirs(os.path.join(OUT, "samples"), exist_ok=True)
    witnesses = {(29, 68): [21348171603, 3298730], (30, 68): [3298730], (29, 69): [], (30, 69): []}
    pieces = (53, 152)
    jobs = [(n, t, piece, flags) for (n, t) in witnesses for piece in pieces for flags in ([], ["--generic"])]
    with concurrent.futures.ThreadPoolExecutor(max_workers=THREADS) as pool:
        outcomes = list(pool.map(piece_run, jobs))
    by_job = {(job[0], job[1], job[2], bool(job[3])): (code, starts, summary, wall)
              for job, code, starts, summary, wall in outcomes}
    sample_timings = []
    for (n, t), expected_present in witnesses.items():
        for piece in pieces:
            fast_code, fast_starts, fast_summary, fast_wall = by_job[(n, t, piece, False)]
            generic_code, generic_starts, generic_summary, generic_wall = by_job[(n, t, piece, True)]
            present = [a for a in expected_present if a in fast_starts]
            expected_here = [a for a in expected_present if (a % 75600) * 240 // 75600 == piece]
            passed = (fast_code == 0 and generic_code == 0 and fast_starts == generic_starts and
                      sorted(present) == sorted(expected_here))
            record(f"sample_n{n}_t{t}_piece{piece}", passed,
                   {"deficient": len(fast_starts), "generic_identical": fast_starts == generic_starts,
                    "witnesses_expected_here": expected_here, "witnesses_found": present,
                    "fast_seconds": float(fast_summary["seconds"]) if fast_summary else None,
                    "generic_seconds": float(generic_summary["seconds"]) if generic_summary else None,
                    "windows": int(fast_summary["windows"]) if fast_summary else None})
            if fast_summary:
                sample_timings.append({"n": n, "t": t, "piece": piece, "windows": int(fast_summary["windows"]),
                                       "seconds": float(fast_summary["seconds"])})
    with open(os.path.join(OUT, "sample_timings.json"), "w") as handle:
        json.dump(sample_timings, handle, indent=1)


def group_mustfail():
    for n, flags in ((22, ["--broken=1"]), (17, ["--broken=2", "--cap=2000"])):
        t = PUBLISHED_M[n] - 2
        output = subprocess.run([BINARY, "sweep", str(n), str(t), "1", "0", *flags], capture_output=True, text=True)
        summary_lines = [line for line in output.stdout.splitlines() if line.startswith("S ")]
        if not summary_lines:
            record(f"mustfail_{flags[0]}_n{n}_t{t}", False, {"stderr": output.stderr[-500:]})
            continue
        summary = summarize.parse_summary(summary_lines[0])
        with open(os.path.join(OUT, f"mustfail_n{n}_t{t}_{flags[0][2:]}.txt"), "w") as handle:
            handle.write(summary_lines[0] + "\n")
        changed = int(summary["deficient"]) != TABLE_COUNTS[n]
        record(f"mustfail_{flags[0]}_n{n}_t{t}", changed,
               {"deficient": int(summary["deficient"]), "expected": TABLE_COUNTS[n],
                "fresh_confirmed_of_listed": int(summary["confirmed"]), "listed": int(summary["listed"]),
                "disagreements": int(summary["disagreements"]), "exit_code": output.returncode})
    bad_obstacle = python_obstacle(29, 68, 21348171603, [23, 24, 25, 26, 27])
    record("mustfail_checker_rejects_non_obstacle", bad_obstacle.returncode == 1 and "REJECT" in bad_obstacle.stdout,
           {"output": bad_obstacle.stdout.strip()})
    shifted = python_obstacle(29, 68, 21348171604, [23, 24, 25, 26, 27, 29])
    record("mustfail_checker_rejects_shifted_window", shifted.returncode == 1, {"output": shifted.stdout.strip()})
    line = check_line(29, 69, 21348171603)
    values = [int(v) for v in line.split()[2:]]
    swapped = list(values)
    swapped[22], swapped[28] = swapped[28], swapped[22]
    duplicated = list(values)
    duplicated[0] = duplicated[1]
    shortened = python_system(29, 68, 21348171603, values)
    for name, candidate in (("swapped", swapped), ("duplicate", duplicated)):
        output = python_system(29, 69, 21348171603, candidate)
        record(f"mustfail_checker_rejects_{name}_system", output.returncode == 1, {"output": output.stdout.strip()})
    record("mustfail_checker_rejects_system_outside_shorter_window", shortened.returncode == 1,
           {"output": shortened.stdout.strip(), "max_offset": max(values) - 21348171603})


def main():
    os.makedirs(OUT, exist_ok=True)
    log(f"controls start binary={os.path.relpath(BINARY, HERE)} threads={THREADS} groups={GROUPS}")
    begin = time.time()
    for group in GROUPS:
        group_begin = time.time()
        globals()[f"group_{group}"]()
        log(f"group {group} finished in {time.time() - group_begin:.1f} s")
    passed = sum(1 for r in results if r["passed"])
    failed = [r["control"] for r in results if not r["passed"]]
    log(f"controls done: {passed} passed, {len(failed)} failed, {time.time() - begin:.1f} s; failed={failed}")
    with open(os.path.join(OUT, f"results_{'_'.join(GROUPS)}.json"), "w") as handle:
        json.dump(results, handle, indent=1)
    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())
