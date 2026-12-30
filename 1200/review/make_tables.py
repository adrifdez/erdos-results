import glob
import json
import os
import sys
from fractions import Fraction

claims = {json.loads(line)["N"]: json.loads(line) for line in open(sys.argv[1])}
results_dir = sys.argv[2]


def load(prefix):
    table = {}
    for path in glob.glob(os.path.join(results_dir, f"{prefix}_*.json")):
        record = json.load(open(path))
        table[record["N"]] = record
    return table


main, plain, nosym = load("main"), load("bnb2"), load("nosym")
same_as_previous = {n for n in range(102, 127)
                    if not all(n % d for d in range(2, int(n**0.5) + 1))
                    and (claims[n]["mu_num"], claims[n]["mu_den"]) == (claims[n - 1]["mu_num"], claims[n - 1]["mu_den"])}
print("| N | claimed μ(N) | omitted | direct bnb5 verdict | nodes | wall s | near-tie sets checked | also by monotonicity | bnb2 (no pair bound) | bnb5 no symmetry |")
print("|---|---|---|---|---|---|---|---|---|---|")
total_wall = 0.0
for n in range(101, 127):
    record = main.get(n)
    verdict = record["verdict"] if record else "not run"
    if record:
        assert Fraction(record["claim"]) == Fraction(int(claims[n]["mu_num"]), int(claims[n]["mu_den"]))
        total_wall += record["wall_seconds"]
    window = ", ".join("infeasible" if not w["feasible"] else "FEASIBLE" for w in record["window_sets"]) if record and record["window_sets"] else "none"
    chain = ""
    if n in same_as_previous:
        base = n
        while base in same_as_previous:
            base -= 1
        chain = f"yes, from N={base}"
    cross = plain.get(n)
    cross_text = f"{cross['verdict']} ({cross['nodes']} nodes)" if cross else ""
    sym = nosym.get(n)
    sym_text = f"{sym['verdict']} ({sym['nodes']} nodes)" if sym else ""
    print(f"| {n} | {claims[n]['mu_decimal']} | {claims[n]['omitted']} | {verdict} | {record['nodes'] if record else ''} | {record['wall_seconds'] if record else ''} | {window} | {chain} | {cross_text} | {sym_text} |")
print()
print(f"Total wall time of the 26 direct runs: {total_wall:.0f} s")
