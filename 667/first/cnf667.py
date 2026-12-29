import argparse
import itertools
import json
import math
import sys


ENCODINGS = ("auto", "direct", "seqtrue", "seqfalse")
SYMMETRY_MODES = ("none", "adjacent", "all")


def edge_variable_table(n):
    table = {}
    counter = 0
    for i in range(n):
        for j in range(i + 1, n):
            counter += 1
            table[(i, j)] = counter
            table[(j, i)] = counter
    return table


def choose_encoding(p, q, encoding, direct_limit):
    k = p * (p - 1) // 2
    max_missing = k - q
    if encoding != "auto":
        return encoding
    if max_missing < 0 or math.comb(k, max_missing + 1) <= direct_limit:
        return "direct"
    return "seqfalse" if max_missing + 1 <= 2 * q else "seqtrue"


class Formula:
    def __init__(self, num_vars):
        self.num_vars = num_vars
        self.num_clauses = 0
        self.chunks = []

    def new_var(self):
        self.num_vars += 1
        return self.num_vars

    def add(self, clause):
        self.num_clauses += 1
        self.chunks.append(" ".join(map(str, clause)) + " 0\n")


def at_least_direct(formula, lits, q):
    k = len(lits)
    max_missing = k - q
    if q <= 0:
        return
    if max_missing < 0:
        formula.add([])
        return
    for subset in itertools.combinations(lits, max_missing + 1):
        formula.add(list(subset))


def at_least_seqtrue(formula, lits, q):
    k = len(lits)
    if q <= 0:
        return
    if q > k:
        formula.add([])
        return
    reach = {}
    for i in range(1, k + 1):
        for j in range(max(1, q - (k - i)), min(i, q) + 1):
            reach[(i, j)] = formula.new_var()
    for i in range(1, k + 1):
        x = lits[i - 1]
        for j in range(max(1, q - (k - i)), min(i, q) + 1):
            current = reach[(i, j)]
            same = reach.get((i - 1, j))
            lower = reach.get((i - 1, j - 1)) if j >= 2 else None
            first = [-current, x] + ([same] if same else [])
            formula.add(first)
            if j >= 2:
                second = [-current] + ([same] if same else []) + [lower]
                formula.add(second)
    formula.add([reach[(k, q)]])


def at_least_seqfalse(formula, lits, q):
    k = len(lits)
    max_missing = k - q
    if q <= 0:
        return
    if max_missing < 0:
        formula.add([])
        return
    if max_missing == 0:
        for x in lits:
            formula.add([x])
        return
    if max_missing >= k:
        return
    bound = max_missing
    seen = {}
    for i in range(1, k):
        for j in range(1, bound + 1):
            seen[(i, j)] = formula.new_var()
    formula.add([lits[0], seen[(1, 1)]])
    for j in range(2, bound + 1):
        formula.add([-seen[(1, j)]])
    for i in range(2, k):
        x = lits[i - 1]
        formula.add([x, seen[(i, 1)]])
        formula.add([-seen[(i - 1, 1)], seen[(i, 1)]])
        for j in range(2, bound + 1):
            formula.add([x, -seen[(i - 1, j - 1)], seen[(i, j)]])
            formula.add([-seen[(i - 1, j)], seen[(i, j)]])
        formula.add([x, -seen[(i - 1, bound)]])
    formula.add([lits[k - 1], -seen[(k - 1, bound)]])


AT_LEAST = {
    "direct": at_least_direct,
    "seqtrue": at_least_seqtrue,
    "seqfalse": at_least_seqfalse,
}


def lex_leq(formula, first, second):
    length = len(first)
    equal_so_far = None
    for t in range(length):
        a = first[t]
        b = second[t]
        guard = [-equal_so_far] if equal_so_far else []
        formula.add(guard + [-a, b])
        if t < length - 1:
            following = formula.new_var()
            formula.add(guard + [-a, following])
            formula.add(guard + [b, following])
            equal_so_far = following


def symmetry_pairs(n, mode):
    if mode == "none":
        return []
    if mode == "adjacent":
        return [(i, i + 1) for i in range(n - 1)]
    return [(i, j) for i in range(n) for j in range(i + 1, n)]


def per_set_counts(p, q, encoding):
    k = p * (p - 1) // 2
    probe = Formula(k)
    AT_LEAST[encoding](probe, list(range(1, k + 1)), q)
    literals = sum(len(chunk.split()) - 1 for chunk in probe.chunks)
    return probe.num_clauses, literals


def per_set_clause_count(p, q, encoding):
    return per_set_counts(p, q, encoding)[0]


def estimate_size(p, q, m, n, encoding, symmetry):
    sets = math.comb(n, p) if n >= p else 0
    cliques = math.comb(n, m + 1) if n >= m + 1 else 0
    pairs = len(symmetry_pairs(n, symmetry))
    lex = pairs * max(0, 3 * (n - 2) - 2)
    set_clauses, set_literals = per_set_counts(p, q, encoding)
    clauses = sets * set_clauses + cliques + lex
    literals = sets * set_literals + cliques * (m + 1) * m // 2 + 3 * lex
    return clauses, literals


def estimate_clauses(p, q, m, n, encoding, symmetry):
    return estimate_size(p, q, m, n, encoding, symmetry)[0]


def build(p, q, m, n, symmetry="all", encoding="auto", direct_limit=300):
    chosen = choose_encoding(p, q, encoding, direct_limit)
    table = edge_variable_table(n)
    formula = Formula(n * (n - 1) // 2)
    if n >= p:
        at_least = AT_LEAST[chosen]
        for subset in itertools.combinations(range(n), p):
            lits = [table[(a, b)] for a, b in itertools.combinations(subset, 2)]
            at_least(formula, lits, q)
    if n >= m + 1:
        for subset in itertools.combinations(range(n), m + 1):
            formula.add([-table[(a, b)] for a, b in itertools.combinations(subset, 2)])
    for i, j in symmetry_pairs(n, symmetry):
        others = [k for k in range(n) if k != i and k != j]
        if others:
            lex_leq(formula, [table[(i, k)] for k in others], [table[(j, k)] for k in others])
    return formula, chosen


def write_formula(formula, path, extra_units=(), extra_clauses=()):
    with open(path, "w") as handle:
        handle.write(f"p cnf {formula.num_vars} {formula.num_clauses + len(extra_units) + len(extra_clauses)}\n")
        handle.writelines(formula.chunks)
        for literal in extra_units:
            handle.write(f"{literal} 0\n")
        for clause in extra_clauses:
            handle.write(" ".join(map(str, clause)) + " 0\n")


def write_cnf(path, p, q, m, n, symmetry="all", encoding="auto", direct_limit=300, extra_units=()):
    formula, chosen = build(p, q, m, n, symmetry, encoding, direct_limit)
    write_formula(formula, path, extra_units)
    return {
        "vars": formula.num_vars,
        "clauses": formula.num_clauses + len(extra_units),
        "edge_vars": n * (n - 1) // 2,
        "encoding": chosen,
        "symmetry": symmetry,
    }


def parse_model(text):
    true_vars = set()
    for line in text.splitlines():
        if line.startswith("v "):
            for token in line[2:].split():
                value = int(token)
                if value > 0:
                    true_vars.add(value)
    return true_vars


def model_to_adjacency(true_vars, n):
    table = edge_variable_table(n)
    adjacency = [[False] * n for _ in range(n)]
    for i in range(n):
        for j in range(i + 1, n):
            if table[(i, j)] in true_vars:
                adjacency[i][j] = adjacency[j][i] = True
    return adjacency


def to_graph6(adjacency):
    n = len(adjacency)
    if n > 62:
        raise ValueError("graph6 writer supports n <= 62")
    bits = [1 if adjacency[i][j] else 0 for j in range(1, n) for i in range(j)]
    bits += [0] * (-len(bits) % 6)
    body = "".join(chr(63 + int("".join(map(str, bits[t:t + 6])), 2)) for t in range(0, len(bits), 6))
    return chr(63 + n) + body


def from_graph6(text):
    text = text.strip()
    n = ord(text[0]) - 63
    bits = []
    for char in text[1:]:
        value = ord(char) - 63
        bits.extend((value >> shift) & 1 for shift in range(5, -1, -1))
    adjacency = [[False] * n for _ in range(n)]
    position = 0
    for j in range(1, n):
        for i in range(j):
            if bits[position]:
                adjacency[i][j] = adjacency[j][i] = True
            position += 1
    return adjacency


def edge_units(adjacency, pairs):
    table = edge_variable_table(len(adjacency))
    return [table[(i, j)] if adjacency[i][j] else -table[(i, j)] for i, j in pairs]


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="command", required=True)
    make = sub.add_parser("cnf")
    make.add_argument("p", type=int)
    make.add_argument("q", type=int)
    make.add_argument("m", type=int)
    make.add_argument("n", type=int)
    make.add_argument("output")
    make.add_argument("--symmetry", choices=SYMMETRY_MODES, default="all")
    make.add_argument("--encoding", choices=ENCODINGS, default="auto")
    make.add_argument("--direct-limit", type=int, default=300)
    decode = sub.add_parser("decode")
    decode.add_argument("n", type=int)
    decode.add_argument("solver_output")
    args = parser.parse_args()
    if args.command == "cnf":
        stats = write_cnf(args.output, args.p, args.q, args.m, args.n, args.symmetry, args.encoding, args.direct_limit)
        print(json.dumps(stats))
        return 0
    with open(args.solver_output) as handle:
        print(to_graph6(model_to_adjacency(parse_model(handle.read()), args.n)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
