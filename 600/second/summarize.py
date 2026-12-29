import json
import os
import sys
from collections import Counter

from driver import read_cases
from solve_case import result_path


def summarize(n, k, min_edges, run_dir):
    cases = read_cases(os.path.join(run_dir, "cases.txt"))
    out_dir = os.path.join(run_dir, "results")
    records = {}
    for case in cases:
        path = result_path(out_dir, case)
        if os.path.exists(path):
            with open(path) as handle:
                records[case] = json.loads(handle.read())
    tally = Counter((r["status"], r["verified"]) for r in records.values())
    lines = [f"n={n} k={k} E={min_edges} cases={len(cases)} decided={len(records)}"]
    lines.extend(f"  {status} verified={verified}: {count}" for (status, verified), count in sorted(tally.items()))
    solve = sum(r["solve_seconds"] for r in records.values())
    check = sum(r.get("check_seconds", 0) for r in records.values())
    encode = sum(r["encode_seconds"] for r in records.values())
    lines.append(f"  cpu seconds: encode {encode:.1f} solve {solve:.1f} drat-trim {check:.1f}")
    unverified = [c for c, r in records.items() if not r["verified"]]
    sat_edges = [r["edges"] for r in records.values() if r["status"] == "SAT" and r["verified"]]
    if sat_edges:
        lines.append(f"  verified witnesses: {len(sat_edges)}, most edges {max(sat_edges)}")
    if len(records) < len(cases):
        lines.append(f"RESULT incomplete: {len(cases) - len(records)} cases undecided")
    elif unverified:
        lines.append(f"RESULT failed: {len(unverified)} cases not verified, first {unverified[0]}")
    elif not sat_edges:
        lines.append(f"RESULT M_{k}({n}) <= {min_edges - 1}: no graph with at least {min_edges} edges")
    else:
        best = max(sat_edges)
        witnesses = sorted(c for c, r in records.items() if r["status"] == "SAT" and r["edges"] == best)
        lines.append(f"RESULT M_{k}({n}) = {best}: witness {witnesses[0]}, every case with more edges UNSAT")
    return "\n".join(lines)


def main():
    n, k, min_edges = (int(a) for a in sys.argv[1:4])
    print(summarize(n, k, min_edges, sys.argv[4]))


if __name__ == "__main__":
    main()
