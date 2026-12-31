import sys

from witness_check import least_exponent_reaching, primes_below


def level_vector(p, cap, residue, t):
    levels = []
    for j in range(t):
        value = residue + j
        level = 0
        while level < cap and value % p == 0:
            value //= p
            level += 1
        levels.append(level)
    return tuple(levels)


def all_patterns(p, t):
    cap = least_exponent_reaching(p, t)
    seen = {}
    for residue in range(p ** cap):
        vector = level_vector(p, cap, residue, t)
        seen.setdefault(vector, residue)
    return list(seen.items())


class Encoder:
    def __init__(self):
        self.variable_count = 0
        self.clauses = []

    def new_variable(self):
        self.variable_count += 1
        return self.variable_count

    def add(self, clause):
        self.clauses.append(clause)


def encode(t, bound):
    encoder = Encoder()
    pattern_variables = {}
    pattern_lists = {}
    for p in primes_below(t):
        patterns = all_patterns(p, t)
        pattern_lists[p] = patterns
        variables = [encoder.new_variable() for _ in patterns]
        pattern_variables[p] = variables
        encoder.add(list(variables))
    same = {}
    for j in range(t):
        for i in range(j):
            same[(i, j)] = encoder.new_variable()
    for (i, j), variable in same.items():
        for p, patterns in pattern_lists.items():
            for (vector, _), pattern_variable in zip(patterns, pattern_variables[p]):
                if vector[i] != vector[j]:
                    encoder.add([-variable, -pattern_variable])
    representative = [encoder.new_variable() for _ in range(t)]
    for j in range(t):
        encoder.add([representative[j]] + [same[(i, j)] for i in range(j)])
    if bound <= 0:
        for j in range(t):
            encoder.add([-representative[j]])
        return encoder, pattern_lists, pattern_variables
    counter = [[encoder.new_variable() for _ in range(bound)] for _ in range(t)]
    encoder.add([-representative[0], counter[0][0]])
    for c in range(1, bound):
        encoder.add([-counter[0][c]])
    for j in range(1, t):
        encoder.add([-representative[j], counter[j][0]])
        encoder.add([-counter[j - 1][0], counter[j][0]])
        for c in range(1, bound):
            encoder.add([-representative[j], -counter[j - 1][c - 1], counter[j][c]])
            encoder.add([-counter[j - 1][c], counter[j][c]])
        encoder.add([-representative[j], -counter[j - 1][bound - 1]])
    return encoder, pattern_lists, pattern_variables


def write_dimacs(encoder, path):
    with open(path, "w") as handle:
        handle.write(f"p cnf {encoder.variable_count} {len(encoder.clauses)}\n")
        for clause in encoder.clauses:
            handle.write(" ".join(map(str, clause)) + " 0\n")


def decode(model_path, pattern_lists, pattern_variables):
    true_literals = set()
    for line in open(model_path):
        if line.startswith("v"):
            true_literals.update(int(token) for token in line.split()[1:] if int(token) > 0)
    chosen = {}
    for p, variables in pattern_variables.items():
        for (vector, residue), variable in zip(pattern_lists[p], variables):
            if variable in true_literals:
                chosen[p] = residue
                break
    return chosen


def main():
    mode = sys.argv[1]
    t = int(sys.argv[2])
    bound = int(sys.argv[3])
    path = sys.argv[4]
    encoder, pattern_lists, pattern_variables = encode(t, bound)
    if mode == "encode":
        write_dimacs(encoder, path)
        print(f"ENCODED t={t} b={bound} vars={encoder.variable_count} clauses={len(encoder.clauses)}")
        return
    from witness_check import crt, literal_f

    chosen = decode(path, pattern_lists, pattern_variables)
    primes = primes_below(t)
    moduli = [p ** least_exponent_reaching(p, t) for p in primes]
    residues = [(chosen[p] - 1) % modulus for p, modulus in zip(primes, moduli)]
    n, _ = crt(residues, moduli)
    value = literal_f(n, t)
    print(f"SAT_WITNESS t={t} b={bound} literal_f={value} ok={value <= bound} n={n}")


if __name__ == "__main__":
    main()
