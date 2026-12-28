import hashlib
import json
import re
import subprocess
import sys
import tempfile
from itertools import combinations
from pathlib import Path


def cnf(vertices, budget, member_sets, minimum_by_length):
    sums = range(3, 2 * vertices)
    names = {("in", x): i for i, x in enumerate(sums, 1)}
    for x in sums:
        for amount in range(1, budget + 2):
            names["count", x, amount] = len(names) + 1
    clauses = []

    def count(x, amount):
        if amount <= 0:
            return True
        if x < 3 or amount > budget + 1:
            return False
        return names["count", x, amount]

    def add(positive, negative=()):
        literals = []
        for term in positive:
            if term is True:
                return
            if term is not False:
                literals.append(term)
        for term in negative:
            if term is False:
                return
            if term is not True:
                literals.append(-term)
        clauses.append(literals)

    for x in sums:
        chosen = names["in", x]
        for amount in range(1, budget + 2):
            here, stay, step = count(x, amount), count(x - 1, amount), count(x - 1, amount - 1)
            add([here], [stay])
            add([here], [chosen, step])
            add([stay, chosen], [here])
            add([stay, step], [here])
    add([], [count(2 * vertices - 1, budget + 1)])
    add([], [count(vertices, budget // 2 + 1)])
    for length, minimum in minimum_by_length.items():
        for first in range(1, vertices - length + 2):
            before, upto = 2 * first, 2 * (first + length - 1) - 1
            for amount in range(0, budget + 2):
                add([count(upto, amount + minimum)], [count(before, amount)])
    for members in member_sets:
        add([names["in", x] for x in sorted({a + b for a, b in combinations(members, 2)})])
    lines = [f"p cnf {len(names)} {len(clauses)}"] + [" ".join(map(str, [*c, 0])) for c in clauses]
    return "\n".join(lines) + "\n"


def read_sets(path, independence, vertices):
    result = []
    for line in path.read_text().splitlines():
        members = [int(x) for x in line.split()]
        if len(set(members)) != independence + 1 or min(members) < 1 or max(members) > vertices:
            raise ValueError(f"bad set in {path}: {line}")
        result.append(members)
    return result


def refute(formula, tools):
    with tempfile.TemporaryDirectory(dir=".") as folder:
        problem, proof = Path(folder, "f.cnf"), Path(folder, "f.drat")
        problem.write_text(formula)
        status = subprocess.run(["cadical", "-q", str(problem), str(proof)], capture_output=True).returncode
        if status != 20:
            return f"solver returned {status}", 0
        checked = subprocess.run([f"{tools}/drat-trim/drat-trim", str(problem), str(proof), "-t", "20000"], capture_output=True, text=True)
        return ("VERIFIED" if re.search(r"^s VERIFIED", checked.stdout, re.M) else "NOT VERIFIED"), proof.stat().st_size


def read_chain(folder):
    steps = {}
    for path in folder.glob("N*_k*.sets"):
        vertices, budget = map(int, re.fullmatch(r"N(\d+)_k(\d+)\.sets", path.name).groups())
        if budget in steps:
            raise ValueError(f"two files for k={budget} in {folder}")
        steps[budget] = (vertices, path)
    if sorted(steps) != list(range(len(steps))):
        raise ValueError(f"gap in chain {folder}: k={sorted(steps)}")
    return [(budget, *steps[budget]) for budget in sorted(steps)]


def main():
    if len(sys.argv) != 6:
        sys.exit("usage: check.py <folder> <s> <tools> <N> <minimum>")
    root, tools = Path(sys.argv[1]), sys.argv[3]
    independence, goal_vertices, goal_minimum = int(sys.argv[2]), int(sys.argv[4]), int(sys.argv[5])
    proven, failures = {}, 0
    for budget, vertices, path in read_chain(root / f"s{independence}"):
        usable = {length: minimum for length, minimum in proven.items() if length < vertices}
        formula = cnf(vertices, budget, read_sets(path, independence, vertices), usable)
        verdict, size = refute(formula, tools)
        digest = hashlib.sha256(formula.encode()).hexdigest()
        print(json.dumps({"s": independence, "N": vertices, "k": budget, "verdict": verdict, "proof_bytes": size, "cnf_sha256": digest}), flush=True)
        if verdict != "VERIFIED":
            failures += 1
            break
        proven[vertices] = budget + 1
    reached = max((minimum for length, minimum in proven.items() if length <= goal_vertices), default=0)
    accepted = failures == 0 and reached >= goal_minimum
    print(json.dumps({"s": independence, "goal": f"K({goal_vertices},{independence})>={goal_minimum}", "reached": reached, "failures": failures, "accepted": accepted}))
    sys.exit(not accepted)


main()
