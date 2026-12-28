import itertools
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check983


def satisfiable(cnf, fixed):
    clauses = [list(c) for c in cnf.clauses]
    assignment = dict(fixed)

    def propagate_and_search(assign):
        changed = True
        while changed:
            changed = False
            for clause in clauses:
                unassigned = []
                satisfied = False
                for lit in clause:
                    value = assign.get(abs(lit))
                    if value is None:
                        unassigned.append(lit)
                    elif value == (lit > 0):
                        satisfied = True
                        break
                if satisfied:
                    continue
                if not unassigned:
                    return False
                if len(unassigned) == 1:
                    assign[abs(unassigned[0])] = unassigned[0] > 0
                    changed = True
        free = [v for v in range(1, cnf.num_vars + 1) if v not in assign]
        if not free:
            return True
        for value in (True, False):
            trial = dict(assign)
            trial[free[0]] = value
            if propagate_and_search(trial):
                return True
        return False

    return propagate_and_search(assignment)


def main():
    checked = failures = 0
    for m in range(1, 8):
        for k in range(-1, m + 2):
            for bits in itertools.product([False, True], repeat=m):
                cnf = check983.Cnf(m)
                cnf.at_most(list(range(1, m + 1)), k)
                expected = sum(bits) <= k
                got = satisfiable(cnf, {i + 1: b for i, b in enumerate(bits)})
                checked += 1
                if got != expected:
                    failures += 1
                    print("AT_MOST", m, k, bits, got, expected)
                cnf = check983.Cnf(m)
                cnf.at_least(list(range(1, m + 1)), k)
                expected = sum(bits) >= k
                got = satisfiable(cnf, {i + 1: b for i, b in enumerate(bits)})
                checked += 1
                if got != expected:
                    failures += 1
                    print("AT_LEAST", m, k, bits, got, expected)
    for length in range(0, 6):
        for left in itertools.product([False, True], repeat=length):
            for right in itertools.product([False, True], repeat=length):
                cnf = check983.Cnf(2 * length)
                cnf.lex_greater_equal(list(range(1, length + 1)), list(range(length + 1, 2 * length + 1)))
                fixed = {i + 1: b for i, b in enumerate(left)}
                fixed.update({length + i + 1: b for i, b in enumerate(right)})
                expected = list(left) >= list(right)
                got = satisfiable(cnf, fixed)
                checked += 1
                if got != expected:
                    failures += 1
                    print("LEX", left, right, got, expected)
    print(f"encoding cases checked={checked} failures={failures}")


if __name__ == "__main__":
    main()
