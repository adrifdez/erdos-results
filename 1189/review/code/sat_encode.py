import math
import sys
from functools import reduce


def encode(moduli, fix_translation=True):
    period = reduce(lambda a, b: a * b // math.gcd(a, b), moduli, 1)
    var = {}
    counter = 0
    for m in moduli:
        for r in range(m):
            counter += 1
            var[(m, r)] = counter
    clauses = []
    for n in range(period):
        clauses.append([var[(m, n % m)] for m in moduli])
    for m in moduli:
        lits = [var[(m, r)] for r in range(m)]
        aux_prev = None
        for i, lit in enumerate(lits):
            if i == len(lits) - 1:
                if aux_prev is not None:
                    clauses.append([-aux_prev, -lit])
                break
            counter += 1
            aux = counter
            clauses.append([-lit, aux])
            if aux_prev is not None:
                clauses.append([-aux_prev, aux])
                clauses.append([-aux_prev, -lit])
            aux_prev = aux
    if fix_translation:
        anchor = max(moduli)
        clauses.append([var[(anchor, 0)]])
    return counter, clauses, var


def main():
    moduli = [int(t) for t in sys.argv[1:]]
    nvars, clauses, _ = encode(moduli)
    out = [f"p cnf {nvars} {len(clauses)}"]
    out.extend(" ".join(map(str, c)) + " 0" for c in clauses)
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
