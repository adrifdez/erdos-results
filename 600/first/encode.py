import argparse
import itertools
import json
import sys


class Formula:
    def __init__(self):
        self.num_vars = 0
        self.clauses = []

    def new_var(self):
        self.num_vars += 1
        return self.num_vars

    def add(self, *literals):
        self.clauses.append(list(literals))

    def write(self, path):
        with open(path, "w") as handle:
            handle.write(f"p cnf {self.num_vars} {len(self.clauses)}\n")
            for clause in self.clauses:
                handle.write(" ".join(map(str, clause)) + " 0\n")


def totalizer(formula, literals, cap):
    if not literals:
        return []
    if len(literals) == 1:
        return [literals[0]]
    middle = len(literals) // 2
    left = totalizer(formula, literals[:middle], cap)
    right = totalizer(formula, literals[middle:], cap)
    size = min(len(left) + len(right), cap)
    outputs = [formula.new_var() for _ in range(size)]
    for i in range(len(left) + 1):
        for j in range(len(right) + 1):
            total = i + j
            if 1 <= total <= size:
                clause = [outputs[total - 1]]
                if i:
                    clause.append(-left[i - 1])
                if j:
                    clause.append(-right[j - 1])
                formula.add(*clause)
            if total + 1 <= size:
                clause = [-outputs[total]]
                if i < len(left):
                    clause.append(left[i])
                if j < len(right):
                    clause.append(right[j])
                formula.add(*clause)
    return outputs


def add_lex_greater_or_equal(formula, upper, lower):
    prefix_equal = None
    for position, (a, b) in enumerate(zip(upper, lower)):
        if prefix_equal is None:
            formula.add(a, -b)
        else:
            formula.add(-prefix_equal, a, -b)
        if position + 1 == len(upper):
            break
        equal = formula.new_var()
        if prefix_equal is None:
            formula.add(-equal, a, -b)
            formula.add(-equal, -a, b)
            formula.add(equal, a, b)
            formula.add(equal, -a, -b)
        else:
            formula.add(-equal, prefix_equal)
            formula.add(-equal, a, -b)
            formula.add(-equal, -a, b)
            formula.add(equal, -prefix_equal, a, b)
            formula.add(equal, -prefix_equal, -a, -b)
        prefix_equal = equal


def exactly(formula, literals, count):
    if count > len(literals):
        formula.add()
        return
    counter = totalizer(formula, literals, min(count + 1, len(literals)))
    if count > 0:
        formula.add(counter[count - 1])
    if count < len(literals):
        formula.add(-counter[count])


def build(n, k, min_edges, max_degree, lex=True, implied=True, inner_edges=None, top_triangles=False, outer_edges=None):
    formula = Formula()
    edge = {}
    for u, v in itertools.combinations(range(n), 2):
        edge[(u, v)] = formula.new_var()

    def x(u, v):
        return edge[(u, v)] if u < v else edge[(v, u)]

    triangle = {}
    for a, b, c in itertools.combinations(range(n), 3):
        t = formula.new_var()
        triangle[(a, b, c)] = t
        formula.add(-t, x(a, b))
        formula.add(-t, x(a, c))
        formula.add(-t, x(b, c))
        formula.add(t, -x(a, b), -x(a, c), -x(b, c))

    def tri(a, b, c):
        return triangle[tuple(sorted((a, b, c)))]

    for u, v in itertools.combinations(range(n), 2):
        books = [tri(u, v, w) for w in range(n) if w not in (u, v)]
        formula.add(-x(u, v), *books)
        if k < len(books):
            counter = totalizer(formula, books, k + 1)
            formula.add(-counter[k])

    neighbours = range(1, max_degree + 1)
    others = range(max_degree + 1, n)
    for w in range(1, n):
        formula.add(x(0, w) if w <= max_degree else -x(0, w))

    degree = {}
    for v in range(n):
        incident = [x(v, w) for w in range(n) if w != v]
        degree[v] = totalizer(formula, incident, min(max_degree + 1, n - 1))
        if max_degree < n - 1:
            formula.add(-degree[v][max_degree])

    def at_least(v, d):
        if d <= 0 or d > len(degree[v]):
            return None
        return degree[v][d - 1]

    if implied:
        for u, v in itertools.combinations(range(n), 2):
            for du in range(1, n):
                lu, lv = at_least(u, du), at_least(v, n + k + 1 - du)
                if lu is not None and lv is not None:
                    formula.add(-x(u, v), -lu, -lv)
        for a in neighbours:
            lit = at_least(a, n + k - max_degree + 1)
            if lit is not None:
                formula.add(-lit)

    free_edges = [x(u, v) for u, v in itertools.combinations(range(1, n), 2)]
    needed = min_edges - max_degree
    if needed > len(free_edges):
        formula.add()
    elif needed > 0:
        counter = totalizer(formula, free_edges, needed)
        formula.add(counter[needed - 1])

    if inner_edges is not None:
        exactly(formula, [x(a, b) for a, b in itertools.combinations(neighbours, 2)], inner_edges)
        if top_triangles:
            for v in range(1, n):
                at_v = [tri(v, a, b) for a, b in itertools.combinations([w for w in range(n) if w != v], 2)]
                counter = totalizer(formula, at_v, inner_edges + 1)
                lit = at_least(v, max_degree)
                if len(counter) > inner_edges and lit is not None:
                    formula.add(-lit, -counter[inner_edges])

    if outer_edges is not None:
        exactly(formula, [x(a, b) for a, b in itertools.combinations(others, 2)], outer_edges)

    if lex:
        for block in (list(neighbours), list(others)):
            for i, j in zip(block, block[1:]):
                columns = [w for w in range(n) if w not in (i, j)]
                add_lex_greater_or_equal(formula, [x(i, w) for w in columns], [x(j, w) for w in columns])

    return formula, edge


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("n", type=int)
    parser.add_argument("k", type=int)
    parser.add_argument("min_edges", type=int)
    parser.add_argument("output")
    parser.add_argument("--max-degree", type=int, required=True)
    parser.add_argument("--inner-edges", type=int)
    parser.add_argument("--top-triangles", action="store_true")
    parser.add_argument("--outer-edges", type=int)
    parser.add_argument("--no-lex", action="store_true")
    parser.add_argument("--no-implied", action="store_true")
    args = parser.parse_args()
    formula, edge = build(
        args.n,
        args.k,
        args.min_edges,
        args.max_degree,
        lex=not args.no_lex,
        implied=not args.no_implied,
        inner_edges=args.inner_edges,
        top_triangles=args.top_triangles,
        outer_edges=args.outer_edges,
    )
    formula.write(args.output)
    with open(args.output + ".map", "w") as handle:
        json.dump({"n": args.n, "edges": [[u, v, var] for (u, v), var in sorted(edge.items())]}, handle)
    print(f"vars={formula.num_vars} clauses={len(formula.clauses)}", file=sys.stderr)


if __name__ == "__main__":
    main()
