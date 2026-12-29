import itertools
import sys

TRUE = "T"
FALSE = "F"


def edge_index(u, v, n):
    a, b = (u, v) if u < v else (v, u)
    return a * n - a * (a + 1) // 2 + (b - a - 1) + 1


class Formula:
    def __init__(self, n):
        self.n = n
        self.next_var = n * (n - 1) // 2 + 1
        self.clauses = []

    def new_var(self):
        var = self.next_var
        self.next_var += 1
        return var

    def edge(self, u, v):
        return edge_index(u, v, self.n)

    def add(self, literals):
        clause = []
        for lit in literals:
            if lit == TRUE:
                return
            if lit == FALSE:
                continue
            clause.append(lit)
        self.clauses.append(clause)

    def conj(self, a, b):
        if a == FALSE or b == FALSE:
            return FALSE
        if a == TRUE:
            return b
        if b == TRUE:
            return a
        y = self.new_var()
        self.add([-y, a])
        self.add([-y, b])
        self.add([-a, -b, y])
        return y

    def disj_with_conj(self, a, b, x):
        if a == TRUE:
            return TRUE
        if a == FALSE:
            return self.conj(b, x)
        if b == FALSE or x == FALSE:
            return a
        if b == TRUE:
            if x == TRUE:
                return TRUE
            y = self.new_var()
            self.add([-a, y])
            self.add([-x, y])
            self.add([-y, a, x])
            return y
        if x == TRUE:
            y = self.new_var()
            self.add([-a, y])
            self.add([-b, y])
            self.add([-y, a, b])
            return y
        y = self.new_var()
        self.add([-a, y])
        self.add([-b, -x, y])
        self.add([-y, a, b])
        self.add([-y, a, x])
        return y

    def unary_counter(self, literals, top):
        reached = [TRUE] + [FALSE] * top
        for lit in literals:
            updated = [TRUE]
            for j in range(1, top + 1):
                updated.append(self.disj_with_conj(reached[j], reached[j - 1], lit))
            reached = updated
        return reached

    def at_most(self, literals, bound):
        if bound >= len(literals):
            return
        reached = self.unary_counter(literals, bound + 1)
        self.add([negate(reached[bound + 1])])

    def exactly(self, literals, count):
        if count > len(literals):
            self.add([])
            return
        top = min(count + 1, len(literals))
        reached = self.unary_counter(literals, top)
        if count >= 1:
            self.add([reached[count]])
        if count + 1 <= len(literals):
            self.add([negate(reached[count + 1])])

    def lex_at_least(self, first, second):
        prefix_equal = TRUE
        for position, (a, b) in enumerate(zip(first, second)):
            self.add([negate(prefix_equal), a, -b])
            if position == len(first) - 1:
                break
            e = self.new_var()
            self.add([-e, prefix_equal])
            self.add([-e, -a, b])
            self.add([-e, a, -b])
            self.add([negate(prefix_equal), -a, -b, e])
            self.add([negate(prefix_equal), a, b, e])
            prefix_equal = e

    def dimacs(self):
        lines = [f"p cnf {self.next_var - 1} {len(self.clauses)}"]
        lines.extend(" ".join(map(str, c)) + " 0" for c in self.clauses)
        return "\n".join(lines) + "\n"


def negate(lit):
    if lit == TRUE:
        return FALSE
    if lit == FALSE:
        return TRUE
    return -lit


def build(n, k, degrees, mutant=None):
    if len(degrees) != n or degrees != sorted(degrees, reverse=True):
        raise ValueError("degree sequence must have length n and be non-increasing")
    f = Formula(n)
    book_cap = k + 1 if mutant == "book-plus-one" else k
    active = sum(1 for d in degrees if d > 0)
    for u, v in itertools.combinations(range(n), 2):
        if degrees[u] + degrees[v] > active + k:
            f.add([-f.edge(u, v)])
    for u in range(n):
        row = [f.edge(u, w) for w in range(n) if w != u]
        f.exactly(row, degrees[u])
    triangle = {}
    for a, b, c in itertools.combinations(range(n), 3):
        t = f.new_var()
        ab, ac, bc = f.edge(a, b), f.edge(a, c), f.edge(b, c)
        f.add([-t, ab])
        f.add([-t, ac])
        f.add([-t, bc])
        f.add([-ab, -ac, -bc, t])
        triangle[(a, b, c)] = t
    for u, v in itertools.combinations(range(n), 2):
        pages = [triangle[tuple(sorted((u, v, w)))] for w in range(n) if w not in (u, v)]
        if mutant != "no-lower-bound":
            f.add([-f.edge(u, v)] + pages)
        f.at_most(pages, book_cap)
    for i, j in itertools.combinations(range(n), 2):
        if degrees[i] != degrees[j] or degrees[i] == 0:
            continue
        columns = [c for c in range(n) if c not in (i, j)]
        f.lex_at_least([f.edge(i, c) for c in columns], [f.edge(j, c) for c in columns])
    return f


def parse_case(name):
    return [int(x) for x in name.split("-")]


def main():
    n = int(sys.argv[1])
    k = int(sys.argv[2])
    degrees = parse_case(sys.argv[3])
    sys.stdout.write(build(n, k, degrees).dimacs())


if __name__ == "__main__":
    main()
