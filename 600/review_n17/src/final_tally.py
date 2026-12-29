import json
import os
import sys
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def load(tag):
    latest = {}
    path = os.path.join(ROOT, "logs", tag + ".jsonl")
    for line in open(path):
        record = json.loads(line)
        key = (record["d"], record["index"])
        if key not in latest or latest[key]["status"] not in ("UNSAT", "EXCLUDED"):
            latest[key] = record
    return latest


def tally(tags, degrees_expected):
    merged = {}
    for tag in tags:
        merged.update(load(tag))
    rows = defaultdict(lambda: defaultdict(float))
    problems = []
    for (d, index), record in merged.items():
        row = rows[d]
        row["cases"] += 1
        status = record["status"]
        if status == "EXCLUDED":
            row["excluded"] += 1
        elif status == "UNSAT" and record.get("drat") == "s VERIFIED":
            row["unsat_verified_cases"] += 1
            cnfs = record.get("profiles", 1) if record.get("mode") == "profiles" else 1
            row["verified_cnfs"] += cnfs
            row["profile_mode_cases"] += 1 if record.get("mode") == "profiles" else 0
            row["solve_s"] += record["solve_s"]
            row["check_s"] += record.get("check_s", 0.0)
        else:
            problems.append((d, index, status))
    print(f"tags={tags}")
    total = defaultdict(float)
    for d in sorted(rows):
        row = rows[d]
        expected = degrees_expected.get(d)
        print(f"  d={d}: cases={int(row['cases'])}/{expected} excluded={int(row['excluded'])} "
              f"unsat_verified_cases={int(row['unsat_verified_cases'])} (profile-mode {int(row['profile_mode_cases'])}) "
              f"verified_cnfs={int(row['verified_cnfs'])} solve_cpu={row['solve_s']:.0f}s check_cpu={row['check_s']:.0f}s")
        for key, value in row.items():
            total[key] += value
    print(f"  total: cases={int(total['cases'])}/{sum(degrees_expected.values())} excluded={int(total['excluded'])} "
          f"unsat_verified_cases={int(total['unsat_verified_cases'])} verified_cnfs={int(total['verified_cnfs'])} "
          f"solve_cpu={total['solve_s']:.0f}s check_cpu={total['check_s']:.0f}s")
    missing = [d for d, count in degrees_expected.items() if rows[d]["cases"] != count]
    print(f"  problems={problems[:10]} count={len(problems)} degrees_incomplete={missing}")
    print("  CLOSED" if not problems and not missing else "  NOT CLOSED")


if __name__ == "__main__":
    spec = json.loads(sys.argv[1])
    tally(spec["tags"], {int(k): v for k, v in spec["expected"].items()})
