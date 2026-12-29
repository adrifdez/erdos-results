import itertools
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sat600 import CADICAL, Formula, at_least, at_most, lex_leq


def satisfiable(formula, units):
    handle, path = tempfile.mkstemp(suffix=".cnf")
    os.close(handle)
    clauses = formula.clauses + [[u] for u in units]
    with open(path, "w") as out:
        out.write(f"p cnf {formula.variable_count} {len(clauses)}\n")
        for clause in clauses:
            out.write(" ".join(map(str, clause)) + " 0\n")
    result = subprocess.run([CADICAL, "-q", "-n", path], capture_output=True)
    os.remove(path)
    assert result.returncode in (10, 20), result
    return result.returncode == 10


def check_cardinality():
    failures = 0
    checks = 0
    for size in range(1, 7):
        for bound in range(0, size + 1):
            for kind in ("at_most", "at_least"):
                formula = Formula()
                literals = [formula.new_var() for _ in range(size)]
                (at_most if kind == "at_most" else at_least)(formula, literals, bound)
                for assignment in itertools.product([0, 1], repeat=size):
                    expected = sum(assignment) <= bound if kind == "at_most" else sum(assignment) >= bound
                    units = [v if a else -v for v, a in zip(literals, assignment)]
                    got = satisfiable(formula, units)
                    checks += 1
                    if got != expected:
                        failures += 1
                        print("FAIL", kind, size, bound, assignment, got, expected)
    for size in range(1, 5):
        for true_count in range(0, 3):
            for bound in range(0, size + true_count + 1):
                formula = Formula()
                literals = [formula.new_var() for _ in range(size)] + [True] * true_count + [False]
                at_most(formula, literals, bound)
                for assignment in itertools.product([0, 1], repeat=size):
                    expected = sum(assignment) + true_count <= bound
                    units = [v if a else -v for v, a in zip(literals[:size], assignment)]
                    got = (not formula.trivially_unsat) and satisfiable(formula, units)
                    checks += 1
                    if got != expected:
                        failures += 1
                        print("FAIL const at_most", size, true_count, bound, assignment, got, expected)
    return checks, failures


def check_lex():
    failures = 0
    checks = 0
    for length in range(1, 5):
        formula = Formula()
        left = [formula.new_var() for _ in range(length)]
        right = [formula.new_var() for _ in range(length)]
        lex_leq(formula, left, right)
        for a in itertools.product([0, 1], repeat=length):
            for b in itertools.product([0, 1], repeat=length):
                expected = a <= b
                units = [v if s else -v for v, s in zip(left, a)] + [v if s else -v for v, s in zip(right, b)]
                got = satisfiable(formula, units)
                checks += 1
                if got != expected:
                    failures += 1
                    print("FAIL lex", a, b, got, expected)
    return checks, failures


if __name__ == "__main__":
    c1, f1 = check_cardinality()
    c2, f2 = check_lex()
    print(f"cardinality checks={c1} failures={f1}; lex checks={c2} failures={f2}")
