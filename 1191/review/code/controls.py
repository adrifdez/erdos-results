import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from itertools import combinations

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brute

HERE = os.path.dirname(os.path.abspath(__file__))

PUBLISHED = {n: Fraction(1) for n in range(1, 13)}
PUBLISHED.update({
    21: Fraction(147, 128), 22: Fraction(147, 128), 23: Fraction(94, 81),
    24: Fraction(341, 288), 25: Fraction(695, 576), 26: Fraction(206, 169),
    27: Fraction(149, 121), 28: Fraction(61, 49), 29: Fraction(495, 392),
    30: Fraction(185, 144), 31: Fraction(1013, 784), 32: Fraction(885, 676),
    33: Fraction(1112, 841), 34: Fraction(1201, 900),
})

COUNT_BOUNDS = [Fraction(1), Fraction(145, 144), Fraction(65, 64), Fraction(51, 49),
                Fraction(53, 50), Fraction(52, 49), Fraction(119, 108), Fraction(10, 9),
                Fraction(9, 8), Fraction(8, 7), Fraction(7, 6), Fraction(6, 5)]


def run_c(binary, n, bound, strict, first, split=0, parts=1, part=0, leaf=1, print_limit=5):
    args = [os.path.join(HERE, binary), str(n), str(bound.numerator), str(bound.denominator),
            str(int(strict)), str(int(first)), str(split), str(parts), str(part), str(leaf), str(print_limit)]
    out = subprocess.run(["nice", "-n", "19"] + args, capture_output=True, text=True, check=True).stdout
    result = {"rulers": [], "depths": None}
    for line in out.splitlines():
        if line.startswith("RULER"):
            result["rulers"].append([int(x) for x in line.split()[1:]])
        elif line.startswith("DEPTHS"):
            result["depths"] = [int(x) for x in line.split()[1:]]
        elif line.startswith("RESULT"):
            for field in line.split()[1:]:
                key, value = field.split("=", 1)
                result[key] = value
    result["solutions"] = int(result["solutions"])
    result["nodes"] = int(result["nodes"])
    result["complete"] = int(result["complete"])
    return result


def ruler_ok(marks, n, bound, strict):
    if len(marks) != n + 1 or marks[0] != 0:
        return False
    if any(a >= b for a, b in zip(marks, marks[1:])):
        return False
    diffs = [marks[j] - marks[i] for i, j in combinations(range(n + 1), 2)]
    if len(diffs) != len(set(diffs)):
        return False
    worst = max(Fraction(marks[k], k * k) for k in range(1, n + 1))
    return worst < bound if strict else worst <= bound


class Report:
    def __init__(self, tag):
        self.tag = tag
        self.failures = 0
        self.passes = 0

    def check(self, name, condition, detail=""):
        status = "PASS" if condition else "FAIL"
        if condition:
            self.passes += 1
        else:
            self.failures += 1
        print(f"{self.tag} {status} {name} {detail}", flush=True)


def suite_brute(report, binary, max_n, pool):
    jobs = []
    for n in range(1, max_n + 1):
        for bound in COUNT_BOUNDS:
            for strict in (0, 1):
                jobs.append((n, bound, strict))

    def one(job):
        n, bound, strict = job
        expected, _ = brute.count_rulers(n, bound, strict == 1)
        got = [run_c(binary, n, bound, strict, 0, leaf=leaf, print_limit=10**9) for leaf in (1, 0)]
        rulers_valid = all(ruler_ok(r, n, bound, strict == 1) for g in got for r in g["rulers"])
        distinct = all(len({tuple(r) for r in g["rulers"]}) == len(g["rulers"]) for g in got)
        return job, expected, got, rulers_valid and distinct

    for job, expected, got, valid in pool.map(one, jobs):
        n, bound, strict = job
        same = all(g["solutions"] == expected and len(g["rulers"]) == expected and g["complete"] == 1 for g in got)
        same_nodes = got[0]["nodes"] == got[1]["nodes"]
        report.check(f"brute_count n={n} V={bound} strict={strict}", same and valid and same_nodes,
                     f"brute={expected} c={[g['solutions'] for g in got]} nodes={[g['nodes'] for g in got]}")


def suite_values(report, binary, values, label, pool):
    def one(item):
        n, value = item
        return n, value, run_c(binary, n, value, 1, 1), run_c(binary, n, value, 0, 1)

    for n, value, strict_run, loose_run in pool.map(one, sorted(values.items())):
        report.check(f"{label}_none_below n={n} V={value}",
                     strict_run["solutions"] == 0 and strict_run["complete"] == 1,
                     f"nodes={strict_run['nodes']} solutions={strict_run['solutions']}")
        found = loose_run["solutions"] >= 1 and len(loose_run["rulers"]) >= 1
        valid = found and ruler_ok(loose_run["rulers"][0], n, value, False)
        attains = valid and max(Fraction(loose_run["rulers"][0][k], k * k) for k in range(1, n + 1)) == value
        report.check(f"{label}_found_at n={n} V={value}", found and valid and attains,
                     f"nodes={loose_run['nodes']} ruler={' '.join(map(str, loose_run['rulers'][0])) if found else '-'}")


def suite_split(report, binary, n, value, strict, split, parts, pool):
    whole = run_c(binary, n, value, strict, 0, print_limit=10**9)
    pieces = list(pool.map(lambda p: run_c(binary, n, value, strict, 0, split, parts, p, print_limit=10**9), range(parts)))
    totals = {int(p["prefixes_total"]) for p in pieces}
    mine = sum(int(p["prefixes_mine"]) for p in pieces)
    ok_prefix = len(totals) == 1 and mine == totals.pop()
    depth_ok = True
    for d in range(n):
        level = d + 1
        values = [p["depths"][d] for p in pieces]
        if level <= split:
            depth_ok &= all(v == whole["depths"][d] for v in values)
        else:
            depth_ok &= sum(values) == whole["depths"][d]
    rulers_whole = sorted(map(tuple, whole["rulers"]))
    rulers_split = sorted(tuple(r) for p in pieces for r in p["rulers"])
    report.check(f"split n={n} V={value} strict={strict} split={split} parts={parts}",
                 ok_prefix and depth_ok and rulers_whole == rulers_split and all(p["complete"] == 1 for p in pieces),
                 f"whole_nodes={whole['nodes']} whole_solutions={whole['solutions']} split_solutions={len(rulers_split)} prefixes_ok={ok_prefix} depths_ok={depth_ok}")


def main():
    binary = sys.argv[1]
    which = sys.argv[2]
    workers = int(sys.argv[3]) if len(sys.argv) > 3 else 7
    report = Report(binary)
    with ThreadPoolExecutor(max_workers=workers) as pool:
        if which == "brute":
            suite_brute(report, binary, int(sys.argv[4]), pool)
        elif which == "published":
            lo, hi = int(sys.argv[4]), int(sys.argv[5])
            suite_values(report, binary, {n: v for n, v in PUBLISHED.items() if lo <= n <= hi}, "published", pool)
        elif which == "rhofile":
            values = {}
            with open(sys.argv[4]) as handle:
                for line in handle:
                    parts = line.split()
                    if parts and parts[0] == "RHO":
                        values[int(parts[1])] = Fraction(parts[2])
            suite_values(report, binary, values, "brute_rho", pool)
        elif which == "split":
            n = int(sys.argv[4])
            value = Fraction(sys.argv[5])
            suite_split(report, binary, n, value, int(sys.argv[6]), int(sys.argv[7]), int(sys.argv[8]), pool)
    print(f"{binary} SUMMARY {which} pass={report.passes} fail={report.failures}", flush=True)


if __name__ == "__main__":
    main()
