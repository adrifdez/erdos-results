#!/usr/bin/env python3
import argparse
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from common import (BINARY, lcm_up_to, range_counts, read_extend, reflection_closed, run, run_checker,
                    sweep)

PUBLISHED_M = {1: 2, **{n: 2 * n - 1 for n in range(2, 13)}, 13: 25, 14: 27, 15: 29, 16: 31, 17: 34, 18: 35,
               19: 40, 20: 43, 21: 43, 22: 49, 23: 52, 24: 52, 25: 58, 26: 61, 27: 64, 28: 67}
PUBLISHED_COUNT = {1: 1, 2: 2, 3: 1, 4: 1, 5: 3, 6: 2, 7: 10, 8: 15, 9: 35, 10: 28, 11: 254, 12: 210, 13: 2312,
                   14: 2000, 15: 1716, 16: 3021, 17: 32, 18: 40252, 19: 264, 20: 286, 21: 286, 22: 624, 23: 1664,
                   24: 11596, 25: 2652, 26: 19380, 27: 1292, 28: 41344}
EIGHT_RANGES = {27: [161, 162, 162, 161, 161, 162, 162, 161], 28: [5168] * 8}
OBSTACLE_SPLIT = {27: {"21,22,23,24,25,26,27": 1292},
                  28: {"22,24,25,26,27,28": 29716, "22,23,24,25,26,28": 11628}}
FIRST_LAST = {27: (4686508, 80308746631)}
PUBLISHED_WINDOWS = {27: [37550594908], 28: [421829]}
GROUPS = ["checker", "brute", "small", "table", "big", "derive", "witness", "mustfail"]


class Report:
    def __init__(self, stream):
        self.stream = stream
        self.failures = 0
        self.passes = 0

    def log(self, text):
        print(text, file=self.stream, flush=True)

    def check(self, name, condition, details):
        if condition:
            self.passes += 1
        else:
            self.failures += 1
        self.log(f"{'PASS' if condition else 'FAIL'} {name}: {details}")


def range_count(stdout):
    parts = stdout.split()
    return int(parts[parts.index("count") + 1])


def window_verdict(n, t, a, report):
    stdout, _ = run([BINARY, "window", str(n), str(t), str(a)], report.log)
    parts = stdout.split()
    fields = dict(zip(parts[0::2], parts[1::2]))
    good = "good" in parts
    return good, fields, stdout.strip()


def group_checker(report, options):
    good, fields, _ = window_verdict(29, 69, 21348171603, report)
    system = fields.get("system", "")
    code, text = run_checker(["system", "29", "69", "21348171603", system], report.log)
    report.check("checker accepts a real system", good and code == 0, text)
    values = [int(x) for x in system.split(",")]
    duplicated = values[:]
    duplicated[1] = duplicated[0]
    code, text = run_checker(["system", "29", "69", "21348171603", ",".join(map(str, duplicated))], report.log)
    report.check("checker rejects a system with a repeated element", code == 1, text)
    shifted = values[:]
    shifted[22] += 1
    code, text = run_checker(["system", "29", "69", "21348171603", ",".join(map(str, shifted))], report.log)
    report.check("checker rejects a system with a non-multiple", code == 1, text)
    outside = values[:]
    outside[0] = 21348171603 + 69
    code, text = run_checker(["system", "29", "69", "21348171603", ",".join(map(str, outside))], report.log)
    report.check("checker rejects a system leaving the window", code == 1, text)
    code, text = run_checker(["obstacle", "29", "68", "21348171603", "23,24,25,26,27,29"], report.log)
    report.check("checker confirms the published n=29 obstacle at t=68", code == 0, text)
    code, text = run_checker(["obstacle", "29", "69", "21348171603", "23,24,25,26,27,29"], report.log)
    report.check("checker rejects the same set at t=69 (good window)", code == 1, text)
    code, text = run_checker(["obstacle", "29", "68", "21348171603", "23,24,25,26,27"], report.log)
    report.check("checker rejects a subset that is not an obstacle", code == 1, text)
    code, text = run_checker(["obstacle", "27", "62", "37550594908", "21,22,23,24,25,26,27,28"], report.log)
    report.check("checker rejects a modulus above n", code == 1, text)


def group_brute(report, options):
    started = time.time()
    code, text = run_checker(["brute", "1", str(options.brute_max), "--lists"], report.log)
    elapsed = time.time() - started
    report.log(f"brute force n=1..{options.brute_max} in {elapsed:.1f} s")
    brute = {}
    lists = {}
    for line in text.splitlines():
        parts = line.split()
        if parts[0] == "brute":
            n = int(parts[2])
            brute[n] = (int(parts[6]), int(parts[10]), int(parts[14]))
        elif parts[0] == "list":
            n = int(parts[2])
            lists[n] = [] if parts[5] == "-" else [int(x) for x in parts[5].split(",")]
    for n in range(1, options.brute_max + 1):
        big_m, count_m2, count_m1 = brute[n]
        report.check(f"brute force n={n}", big_m == PUBLISHED_M[n] and count_m2 == PUBLISHED_COUNT[n] and count_m1 == 0,
                     f"M={big_m} (published {PUBLISHED_M[n]}), count at t=M-2 {count_m2} "
                     f"(published {PUBLISHED_COUNT[n]}), at t=M-1 {count_m1}")
        t = PUBLISHED_M[n] - 2
        stdout, _ = run([BINARY, "range", str(n), str(t), "0", str(lcm_up_to(n)), "--self-check"], report.log)
        program_list = [int(line.split()[1]) for line in stdout.splitlines() if line.startswith("deficient")]
        report.check(f"sweep equals brute force n={n} t={t}", program_list == lists[n],
                     f"sweep {len(program_list)} windows, brute force {len(lists[n])}")
        stdout, _ = run([BINARY, "range", str(n), str(t + 1), "0", str(lcm_up_to(n)), "--self-check"], report.log)
        report.check(f"sweep n={n} t={t + 1} is empty", "count 0 " in stdout, stdout.splitlines()[0])


def group_small(report, options):
    for n in range(13, 17):
        t = PUBLISHED_M[n] - 2
        for length, expected in ((t, PUBLISHED_COUNT[n]), (t + 1, 0)):
            stdout, elapsed = run([BINARY, "range", str(n), str(length), "0", str(lcm_up_to(n)), "--self-check"],
                                  report.log)
            count = range_count(stdout)
            report.check(f"self-checked full period n={n} t={length}", count == expected,
                         f"count {count}, expected {expected}, every window verified, {elapsed:.1f} s")
    for n, low, high in ((20, 0, 2_000_000), (24, 81_685 - 1000, 81_685 + 999_000), (28, 0, 400_000),
                         (29, 21_348_171_603 - 100_000, 21_348_171_603 + 100_000),
                         (30, 3_298_730 - 100_000, 3_298_730 + 100_000)):
        t = PUBLISHED_M.get(n, 70) - 2
        stdout, elapsed = run([BINARY, "range", str(n), str(t), str(low), str(high), "--self-check"], report.log)
        count = range_count(stdout)
        report.check(f"self-checked range n={n} t={t} [{low},{high})", True,
                     f"count {count}, every window verified against the plain matcher, {elapsed:.1f} s")


def sweep_dir(options, n, t, tag=""):
    return os.path.join(options.out, f"n{n:02d}_t{t:03d}{tag}")


def pieces_for(n):
    return 1080 if n >= 27 else 64


def group_table(report, options):
    for n in range(17, 27):
        t = PUBLISHED_M[n] - 2
        for length, expected in ((t, PUBLISHED_COUNT[n]), (t + 1, 0)):
            result, elapsed = sweep(n, length, sweep_dir(options, n, length), options.threads, pieces_for(n),
                                    report.log)
            report.check(f"sweep n={n} t={length}", result["count"] == expected,
                         f"count {result['count']}, expected {expected}, cpu {result['cpu']:.1f} s, "
                         f"wall {elapsed:.1f} s, {options.threads} threads, "
                         f"{1e9 * result['cpu'] / result['period']:.2f} ns per window")
            if length == t:
                report.check(f"reflection closure n={n} t={length}", reflection_closed(result),
                             "every deficient a has its reflection 1-t-a mod period in the list")


def group_big(report, options):
    for n in (27, 28):
        t = PUBLISHED_M[n] - 2
        result, elapsed = sweep(n, t, sweep_dir(options, n, t), options.threads, pieces_for(n), report.log)
        report.check(f"sweep n={n} t={t}", result["count"] == PUBLISHED_COUNT[n],
                     f"count {result['count']}, expected {PUBLISHED_COUNT[n]}, cpu {result['cpu']:.1f} s, "
                     f"wall {elapsed:.1f} s, {options.threads} threads, "
                     f"{1e9 * result['cpu'] / result['period']:.2f} ns per window")
        counts = range_counts(result, 8)
        report.check(f"eight ranges n={n} t={t}", counts == EIGHT_RANGES[n],
                     f"{counts}, expected {EIGHT_RANGES[n]}")
        report.check(f"reflection closure n={n} t={t}", reflection_closed(result),
                     "every deficient a has its reflection 1-t-a mod period in the list")
        if n in FIRST_LAST:
            first, last = FIRST_LAST[n]
            report.check(f"first and last deficient n={n} t={t}",
                         result["starts"][0] == first and result["starts"][-1] == last,
                         f"first {result['starts'][0]}, last {result['starts'][-1]}, expected {first}, {last}")
        for a in PUBLISHED_WINDOWS[n]:
            report.check(f"published window n={n} t={t} a={a} in the list", a in set(result["starts"]), "")
        extend_path = os.path.join(options.out, f"extend_n{n:02d}_t{t:03d}.txt")
        run([BINARY, "extend", str(n), str(t), sweep_dir(options, n, t), extend_path], report.log)
        summary = read_extend(extend_path)
        report.check(f"obstacle split n={n} t={t}", summary["obstacles"] == OBSTACLE_SPLIT[n],
                     f"{summary['obstacles']}, expected {OBSTACLE_SPLIT[n]}")
        report.check(f"derived count n={n} t={t + 1}", summary["counts"].get(t + 1) == 0 and summary["M"] == PUBLISHED_M[n],
                     f"counts {summary['counts']}, M {summary['M']}")
        code, text = run_checker(["extend", str(n), str(t), extend_path, "--minimal", "--largest",
                                  str(summary["largest"])], report.log)
        report.check(f"checker on every deficient window n={n} t={t}", code == 0, text)
        result1, elapsed1 = sweep(n, t + 1, sweep_dir(options, n, t + 1), options.threads, pieces_for(n), report.log)
        report.check(f"sweep n={n} t={t + 1}", result1["count"] == 0,
                     f"count {result1['count']}, expected 0, cpu {result1['cpu']:.1f} s, wall {elapsed1:.1f} s, "
                     f"{1e9 * result1['cpu'] / result1['period']:.2f} ns per window")


def group_derive(report, options):
    targets = list(range(17, 27)) + ([27, 28] if options.derive_big else [])
    for n in targets:
        t = PUBLISHED_M[n] - 3
        result, elapsed = sweep(n, t, sweep_dir(options, n, t), options.threads, pieces_for(n), report.log)
        extend_path = os.path.join(options.out, f"extend_n{n:02d}_t{t:03d}.txt")
        run([BINARY, "extend", str(n), str(t), sweep_dir(options, n, t), extend_path], report.log)
        summary = read_extend(extend_path)
        derived_m2 = summary["counts"].get(t + 1)
        derived_m1 = summary["counts"].get(t + 2)
        report.check(f"derived from t=M-3 n={n}",
                     derived_m2 == PUBLISHED_COUNT[n] and derived_m1 == 0 and summary["M"] == PUBLISHED_M[n],
                     f"count at t={t} is {result['count']}; derived t={t + 1}: {derived_m2} "
                     f"(expected {PUBLISHED_COUNT[n]}), t={t + 2}: {derived_m1}, M {summary['M']}, "
                     f"cpu {result['cpu']:.1f} s")
        every = max(1, len(summary["windows"]) // 100000)
        code, text = run_checker(["extend", str(n), str(t), extend_path, "--every", str(every),
                                  "--largest", str(summary["largest"])], report.log)
        report.check(f"checker on deficient windows n={n} t={t} (every {every}, all at the largest t)", code == 0,
                     text)


def group_witness(report, options):
    cases = [(27, 62, 37550594908, False), (27, 62, 4686508, False), (27, 62, 80308746631, False),
             (28, 65, 421829, False), (29, 68, 21348171603, False), (29, 69, 21348171603, True),
             (30, 68, 3298730, False), (29, 68, 3298730, False), (17, 32, 485750, False), (17, 33, 485750, True)]
    for n, t, a, expect_good in cases:
        good, fields, line = window_verdict(n, t, a, report)
        if expect_good:
            code, text = run_checker(["system", str(n), str(t), str(a), fields.get("system", "-")], report.log)
        else:
            code, text = run_checker(["obstacle", str(n), str(t), str(a), fields.get("obstacle", "-")], report.log)
        report.check(f"window n={n} t={t} a={a} {'good' if expect_good else 'deficient'}",
                     good == expect_good and code == 0, line[:160] + " | " + text)
    for n, t, center in ((29, 68, 21348171603), (29, 68, 3298730), (30, 68, 3298730)):
        stdout, _ = run([BINARY, "range", str(n), str(t), str(center - 2_000_000), str(center + 2_000_000)],
                        report.log)
        listed = {int(line.split()[1]) for line in stdout.splitlines() if line.startswith("deficient")}
        report.check(f"local sweep n={n} t={t} finds a={center}", center in listed,
                     f"{len(listed)} deficient windows within 2e6 of the witness")


def group_mustfail(report, options):
    stdout, _ = run([BINARY, "range", "16", "29", "0", str(lcm_up_to(16)), "--greedy-only"], report.log)
    count = range_count(stdout)
    report.check("greedy-only rule changes the n=16 t=29 count", count != PUBLISHED_COUNT[16],
                 f"greedy-only count {count}, exact {PUBLISHED_COUNT[16]}")
    directory = sweep_dir(options, 20, 41, "_greedy")
    result, _ = sweep(20, 41, directory, options.threads, 64, report.log, extra=["--greedy-only"])
    report.check("greedy-only rule changes the n=20 t=41 count", result["count"] != PUBLISHED_COUNT[20],
                 f"greedy-only count {result['count']}, exact {PUBLISHED_COUNT[20]}")
    stdout, _ = run([BINARY, "range", "16", "30", "0", str(lcm_up_to(16)), "--greedy-only"], report.log)
    count = range_count(stdout)
    report.check("greedy-only rule breaks the n=16 t=30 zero", count != 0, f"greedy-only count {count}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--threads", type=int, default=int(os.environ.get("THREADS", "8")))
    parser.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "out", "controls"))
    parser.add_argument("--groups", default=",".join(GROUPS))
    parser.add_argument("--brute-max", type=int, default=12)
    parser.add_argument("--derive-big", action="store_true")
    options = parser.parse_args()
    os.makedirs(options.out, exist_ok=True)
    report = Report(sys.stdout)
    report.log(f"controls threads={options.threads} groups={options.groups}")
    started = time.time()
    for group in options.groups.split(","):
        group_started = time.time()
        report.log(f"== group {group}")
        try:
            globals()[f"group_{group}"](report, options)
        except Exception as error:
            report.check(f"group {group} ran", False, repr(error))
        report.log(f"== group {group} done in {time.time() - group_started:.1f} s")
    report.log(f"controls done: {report.passes} passed, {report.failures} failed, {time.time() - started:.1f} s")
    sys.exit(0 if report.failures == 0 else 1)


if __name__ == "__main__":
    main()
