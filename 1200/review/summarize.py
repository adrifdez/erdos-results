import glob
import json
import os
import sys

claims = {json.loads(line)["N"]: json.loads(line) for line in open(sys.argv[1])}
results_dir = sys.argv[2]
direct = {}
for path in sorted(glob.glob(os.path.join(results_dir, "main_*.json"))):
    record = json.load(open(path))
    direct[record["N"]] = record
composite_chain = {}
for n_max in range(101, 127):
    if n_max in direct:
        continue
    is_prime = all(n_max % d for d in range(2, int(n_max**0.5) + 1))
    if is_prime:
        continue
    previous = n_max - 1
    if claims[previous]["mu_num"] == claims[n_max]["mu_num"] and claims[previous]["mu_den"] == claims[n_max]["mu_den"]:
        composite_chain[n_max] = previous
rows = []
for n_max in range(101, 127):
    claim = claims[n_max]
    if n_max in direct:
        record = direct[n_max]
        status = record["verdict"]
        detail = f"direct: nodes={record['nodes']} wall={record['wall_seconds']}s window_sets={len(record['window_sets'])} binary={record.get('binary', './bnb2')}"
    elif n_max in composite_chain:
        base = n_max
        while base in composite_chain:
            base = composite_chain[base]
        status = "BY_MONOTONICITY" if base in direct and direct[base]["verdict"] == "NO_COVER_BELOW_CLAIM" else "PENDING"
        detail = f"composite chain from N={base}"
    else:
        status = "NOT_DONE"
        detail = ""
    rows.append((n_max, claim["mu_decimal"], claim["omitted"], status, detail))
for row in rows:
    print(f"{row[0]} {row[1]} omit={row[2]} {row[3]} {row[4]}")
