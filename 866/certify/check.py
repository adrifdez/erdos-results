import hashlib
import json
import re
import subprocess
import sys
import tempfile
from itertools import combinations
from pathlib import Path


def pair_sums(integers):
    return sorted({a + b for a, b in combinations(integers, 2)})


def read_tuples(path, terms, blocks):
    result = []
    for line in path.read_text().splitlines():
        integers = [int(word) for word in line.split()]
        sums = pair_sums(integers)
        if len(integers) != terms or len(set(integers)) != terms or sums[0] < 1 or sums[-1] > 2 * blocks:
            raise ValueError(f"bad tuple in {path}: {line}")
        result.append(integers)
    return result


def cnf(blocks, budget, tuples, proven):
    names = {("out", value): value for value in range(1, 2 * blocks + 1)}
    for value in range(1, 2 * blocks + 1):
        for amount in range(1, budget + 2):
            names["count", value, amount] = len(names) + 1
    clauses = []

    def count(value, amount):
        if amount <= 0:
            return True
        if value < 1 or amount > budget + 1:
            return False
        return names["count", value, amount]

    def imply(premises, conclusions):
        if any(term is False for term in premises) or any(term is True for term in conclusions):
            return
        clauses.append([-p for p in premises if p is not True] + [c for c in conclusions if c is not False])

    for value in range(1, 2 * blocks + 1):
        out = names["out", value]
        for amount in range(1, budget + 2):
            here, stay, step = count(value, amount), count(value - 1, amount), count(value - 1, amount - 1)
            imply([stay], [here])
            imply([out, step], [here])
            imply([here], [stay, out])
            imply([here], [stay, step])
    imply([count(2 * blocks, budget + 1)], [])
    for size, minimum in proven.items():
        for first in range(blocks - size + 1):
            for amount in range(budget + 2):
                imply([count(2 * first, amount)], [count(2 * (first + size), amount + minimum)])
    for integers in tuples:
        clauses.append([names["out", total] for total in pair_sums(integers)])
    body = "".join(" ".join(map(str, [*clause, 0])) + "\n" for clause in clauses)
    return f"p cnf {len(names)} {len(clauses)}\n{body}"


def refute(formula, tools):
    with tempfile.TemporaryDirectory(dir=".") as folder:
        problem, proof = Path(folder, "formula.cnf"), Path(folder, "proof.drat")
        problem.write_text(formula)
        status = subprocess.run(["cadical", "-q", str(problem), str(proof)], capture_output=True).returncode
        if status != 20:
            return f"solver returned {status}", 0
        checker = [f"{tools}/drat-trim/drat-trim", str(problem), str(proof), "-t", "40000"]
        checked = subprocess.run(checker, capture_output=True, text=True)
        verdict = "VERIFIED" if re.search(r"^s VERIFIED", checked.stdout, re.M) else "NOT VERIFIED"
        return verdict, proof.stat().st_size


def read_chain(folder):
    steps = {}
    for path in folder.glob("N*_r*.tuples"):
        blocks, budget = map(int, re.fullmatch(r"N(\d+)_r(\d+)\.tuples", path.name).groups())
        if budget in steps:
            raise ValueError(f"two files for budget {budget} in {folder}")
        steps[budget] = (blocks, path)
    if sorted(steps) != list(range(len(steps))):
        raise ValueError(f"gap in chain {folder}: {sorted(steps)}")
    return [(budget, *steps[budget]) for budget in sorted(steps)]


def main():
    if len(sys.argv) != 6:
        sys.exit("usage: check.py FOLDER TERMS TOOLS N BOUND")
    folder, terms, tools, goal, bound = Path(sys.argv[1]), int(sys.argv[2]), sys.argv[3], int(sys.argv[4]), int(sys.argv[5])
    proven = {}
    for budget, blocks, path in read_chain(folder):
        if blocks > goal:
            break
        smaller = {size: minimum for size, minimum in proven.items() if size < blocks}
        formula = cnf(blocks, budget, read_tuples(path, terms, blocks), smaller)
        verdict, proof_bytes = refute(formula, tools)
        digest = hashlib.sha256(formula.encode()).hexdigest()
        step = {"k": terms, "N": blocks, "must_remove_more_than": budget, "verdict": verdict}
        print(json.dumps({**step, "proof_bytes": proof_bytes, "cnf_sha256": digest}), flush=True)
        if verdict != "VERIFIED":
            break
        proven[blocks] = budget + 1
    removed = max(proven.values(), default=0)
    reached = goal - removed + 1
    accepted = reached <= bound
    print(json.dumps({"k": terms, "N": goal, "proved": f"g_{terms}({goal}) <= {reached}", "claimed": bound, "accepted": accepted}))
    sys.exit(not accepted)


main()
