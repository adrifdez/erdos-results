import re
import sys
from math import factorial
from pathlib import Path

RESULT = re.compile(r"^RESULT N=(\d+) bound=(\d+) survivors=(\d+) inconsistent=(\d+) hits=(\d+) ", re.M)
HIT = re.compile(r"^HIT N=(\d+) m=(\d+) S=([\d,]+)$", re.M)
BRUTE = re.compile(r"^BRUTE N=(\d+) bound=(\d+) survivors=(\d+) hits=(\d+)$", re.M)
BRUTE_HIT = re.compile(r"^BRUTE_HIT N=(\d+) m=(\d+) S=([\d,]+)$", re.M)


def run_summary(path):
    if not path.exists():
        return None
    text = path.read_text()
    result = RESULT.search(text)
    if not result:
        return None
    hits = sorted((int(m), tuple(map(int, s.split(",")))) for _, m, s in HIT.findall(text))
    n, bound, survivors, inconsistent, count = map(int, result.groups())
    return {"n": n, "bound": bound, "survivors": survivors, "inconsistent": inconsistent, "hits": hits, "count": count}


def published(path):
    rows = []
    for line in Path(path).read_text().split("\n"):
        if line.strip():
            value, indices = line.split()
            rows.append((int(value), tuple(map(int, indices.split(",")))))
    return sorted(rows)


def brute(path):
    text = Path(path).read_text()
    summary = {int(n): (int(b), int(s), int(h)) for n, b, s, h in BRUTE.findall(text)}
    hits = {}
    for n, m, s in BRUTE_HIT.findall(text):
        hits.setdefault(int(n), []).append((int(m), tuple(map(int, s.split(",")))))
    return summary, {n: sorted(v) for n, v in hits.items()}


def main(out, published_path):
    out = Path(out)
    checks = []

    def report(ok, line):
        checks.append(ok)
        print(f"{'PASS' if ok else 'FAIL'} {line}")

    main_runs = {n: run_summary(out / "main" / f"n{n}.txt") for n in range(1, 33)}
    complete = all(main_runs[n] is not None for n in main_runs)
    report(complete, "program 1 finished every N = 1 … 32")
    if not complete:
        return False
    all_hits = sorted(h for r in main_runs.values() for h in r["hits"])
    report(all_hits == published(published_path), f"N = 1 … 32 give exactly the {len(published(published_path))} published values with their index sets")
    sums_ok = all(sum(factorial(i) for i in s) == m and max(s) == r["n"] for r in main_runs.values() for m, s in r["hits"])
    report(sums_ok, "every hit is the sum of its factorials and its largest index is N")
    report(all(r["inconsistent"] == 0 for r in main_runs.values()), "no survivor has a stripped prime of exponent 1 (N = 1 … 32)")
    report(all(r["count"] == len(r["hits"]) for r in main_runs.values()), "hit counts match the listed hits")

    summary, brute_hits = brute(out / "brute" / "brute_1_16.txt")
    for n in range(1, 17):
        run = main_runs[n]
        bound, survivors, count = summary[n]
        same = (run["bound"], run["survivors"], run["hits"]) == (bound, survivors, brute_hits.get(n, []))
        report(same, f"N = {n}: bound {run['bound']}, survivors {run['survivors']} and hits equal the brute force ({bound}, {survivors}, {count})")

    for n in range(1, 31):
        skip = run_summary(out / "skip" / f"n{n}.txt")
        run = main_runs[n]
        same = skip is not None and (skip["survivors"], skip["hits"], skip["inconsistent"]) == (run["survivors"], run["hits"], 0)
        report(same, f"N = {n}: without the L filter, the same {run['survivors']} survivors and hits")

    expected_small = [h for h in published(published_path)]
    for mutant in ["mutant_square", "mutant_target", "mutant_lowfilter"]:
        runs = {n: run_summary(out / mutant / f"n{n}.txt") for n in range(1, 21)}
        if any(r is None for r in runs.values()):
            report(False, f"{mutant} did not finish N = 1 … 20")
            continue
        hits = sorted(h for r in runs.values() for h in r["hits"])
        differs = hits != expected_small or any(runs[n]["survivors"] != main_runs[n]["survivors"] for n in runs)
        missing = len(set(expected_small) - set(hits))
        survivors_wrong = sum(runs[n]["survivors"] != main_runs[n]["survivors"] for n in runs)
        inconsistent = sum(r["inconsistent"] for r in runs.values())
        report(differs, f"{mutant} is caught: {missing} published values missing, survivors wrong for {survivors_wrong} of 20 N, {inconsistent} inconsistent survivors")

    passed = sum(checks)
    print(f"SUMMARY passed={passed} failed={len(checks) - passed}")
    return passed == len(checks)


if __name__ == "__main__":
    sys.exit(0 if main(sys.argv[1], sys.argv[2]) else 1)
