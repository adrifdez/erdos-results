import json
import os
import sys
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def summarize(tag):
    logdir = os.path.join(ROOT, "logs")
    plan_path = os.path.join(logdir, tag + ".plan")
    plan = json.loads(open(plan_path).readline()) if os.path.exists(plan_path) else {}
    latest = {}
    path = os.path.join(logdir, tag + ".jsonl")
    if os.path.exists(path):
        for line in open(path):
            try:
                record = json.loads(line)
            except json.JSONDecodeError:
                continue
            key = (record["d"], record["index"])
            if key not in latest or latest[key]["status"] not in ("UNSAT", "EXCLUDED"):
                latest[key] = record
    per_degree = defaultdict(Counter)
    solve = defaultdict(float)
    check = defaultdict(float)
    worst = {}
    sat_checks = []
    for (d, _), record in latest.items():
        per_degree[d][record["status"]] += 1
        if record["status"] == "UNSAT" and record.get("drat") == "s VERIFIED":
            per_degree[d]["verified"] += 1
        solve[d] += record["solve_s"]
        check[d] += record.get("check_s", 0.0)
        if d not in worst or record["solve_s"] > worst[d][0]:
            worst[d] = (record["solve_s"], record["index"])
        if record["status"] == "SAT":
            sat_checks.append((d, record["index"], record.get("graph_check")))
    cases = plan.get("cases_per_degree", {})
    lines = [f"tag={tag} n={plan.get('n')} k={plan.get('k')} m>={plan.get('m')} degrees={plan.get('degrees')}"]
    total_cases = sum(cases.values())
    total_done = 0
    for d in plan.get("degrees", []):
        counts = per_degree.get(d, Counter())
        done = sum(v for s, v in counts.items() if s != "verified")
        total_done += done
        lines.append(f"  d={d}: cases={cases.get(str(d))} done={done} {dict(counts)} "
                     f"solve_cpu={solve[d]:.0f}s check_cpu={check[d]:.0f}s worst={worst.get(d)}")
    all_status = Counter()
    for counts in per_degree.values():
        all_status.update(counts)
    lines.append(f"  total: cases={total_cases} done={total_done} {dict(all_status)} "
                 f"solve_cpu={sum(solve.values()):.0f}s check_cpu={sum(check.values()):.0f}s")
    for item in sat_checks[:5]:
        lines.append(f"  SAT case d={item[0]} index={item[1]} graph_check={item[2]}")
    complete = bool(plan) and total_done == total_cases
    resolved = all_status.get("verified", 0) + all_status.get("EXCLUDED", 0)
    unsat_all = complete and resolved == total_cases and all_status.get("UNSAT", 0) == all_status.get("verified", 0)
    lines.append(f"  complete={complete} all_unsat_verified={unsat_all} any_sat={bool(sat_checks)}")
    return "\n".join(lines)


if __name__ == "__main__":
    for tag in sys.argv[1:]:
        print(summarize(tag))
