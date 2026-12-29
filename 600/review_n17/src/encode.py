from itertools import combinations


class Formula:
    def __init__(self):
        self.num_vars = 0
        self.clauses = []

    def new_var(self):
        self.num_vars += 1
        return self.num_vars

    def add(self, clause):
        self.clauses.append(list(clause))

    def at_most(self, literals, bound, guard=None):
        literals = list(literals)
        count = len(literals)
        if bound >= count:
            return
        extra = [] if guard is None else [-guard]
        if bound == 0:
            for lit in literals:
                self.add([-lit] + extra)
            return
        registers = [[self.new_var() for _ in range(bound)] for _ in range(count - 1)]
        self.add([-literals[0], registers[0][0]])
        for level in range(1, bound):
            self.add([-registers[0][level]])
        for position in range(1, count - 1):
            lit = literals[position]
            current, previous = registers[position], registers[position - 1]
            self.add([-lit, current[0]])
            self.add([-previous[0], current[0]])
            for level in range(1, bound):
                self.add([-lit, -previous[level - 1], current[level]])
                self.add([-previous[level], current[level]])
            self.add([-lit, -previous[bound - 1]] + extra)
        self.add([-literals[-1], -registers[-1][bound - 1]] + extra)

    def at_least(self, literals, bound):
        literals = list(literals)
        if bound > len(literals):
            self.add([])
            return
        self.at_most([-lit for lit in literals], len(literals) - bound)

    def lex_geq(self, first, second):
        equal_so_far = None
        for index, (a, b) in enumerate(zip(first, second)):
            premise = [] if equal_so_far is None else [-equal_so_far]
            self.add(premise + [a, -b])
            if index == len(first) - 1:
                break
            following = self.new_var()
            self.add(premise + [-a, -b, following])
            self.add(premise + [a, b, following])
            equal_so_far = following


class GraphEncoding:
    def __init__(self, n, k, min_edges, max_degree=None, counter_at_most=False):
        self.n = n
        self.k = k
        self.counter_at_most = counter_at_most
        self.formula = Formula()
        self.edge_var = {}
        for i, j in combinations(range(n), 2):
            self.edge_var[(i, j)] = self.formula.new_var()
        self.common_var = {}
        for i, j in combinations(range(n), 2):
            for w in range(n):
                if w not in (i, j):
                    self.common_var[(i, j, w)] = self.formula.new_var()
        self._triangle_constraints()
        self.formula.at_least(list(self.edge_var.values()), min_edges)
        if max_degree is not None:
            for vertex in range(n):
                self.formula.at_most(self.incident(vertex), max_degree)

    def edge(self, i, j):
        return self.edge_var[(min(i, j), max(i, j))]

    def incident(self, vertex):
        return [self.edge(vertex, other) for other in range(self.n) if other != vertex]

    def _triangle_constraints(self):
        f = self.formula
        for i, j in combinations(range(self.n), 2):
            others = [w for w in range(self.n) if w not in (i, j)]
            commons = []
            for w in others:
                c = self.common_var[(i, j, w)]
                f.add([-c, self.edge(i, w)])
                f.add([-c, self.edge(j, w)])
                f.add([c, -self.edge(i, w), -self.edge(j, w)])
                commons.append(c)
            xij = self.edge(i, j)
            f.add([-xij] + commons)
            if self.counter_at_most:
                f.at_most(commons, self.k, guard=xij)
                continue
            for subset in combinations(commons, self.k + 1):
                f.add([-xij] + [-c for c in subset])

    def fix_center(self, degree):
        for j in range(1, self.n):
            lit = self.edge(0, j)
            self.formula.add([lit if j <= degree else -lit])

    def order_outside(self, degree):
        outside = list(range(degree + 1, self.n))
        for w, w_next in zip(outside, outside[1:]):
            first = [self.edge(u, w) for u in range(1, degree + 1)]
            second = [self.edge(u, w_next) for u in range(1, degree + 1)]
            self.formula.lex_geq(first, second)

    def neighbourhood_units(self, degree, link_edges):
        link = {(min(a, b), max(a, b)) for a, b in link_edges}
        units = []
        for a, b in combinations(range(degree), 2):
            lit = self.edge(a + 1, b + 1)
            units.append([lit] if (a, b) in link else [-lit])
        return units


def automorphisms(order, edges, limit):
    adjacency = [set() for _ in range(order)]
    for a, b in edges:
        adjacency[a].add(b)
        adjacency[b].add(a)
    found = []
    image = [None] * order
    used = [False] * order

    def extend(vertex):
        if len(found) >= limit:
            return
        if vertex == order:
            found.append(tuple(image))
            return
        for target in range(order):
            if used[target] or len(adjacency[target]) != len(adjacency[vertex]):
                continue
            if all((earlier in adjacency[vertex]) == (image[earlier] in adjacency[target])
                   for earlier in range(vertex)):
                image[vertex] = target
                used[target] = True
                extend(vertex + 1)
                used[target] = False

    extend(0)
    return found


def automorphism_breaking(encoding, degree, permutations, first_free_var):
    formula = Formula()
    formula.num_vars = first_free_var - 1
    outside = range(degree + 1, encoding.n)
    original = [encoding.edge(u, w) for w in outside for u in range(1, degree + 1)]
    for permutation in permutations:
        if all(permutation[i] == i for i in range(degree)):
            continue
        permuted = [encoding.edge(permutation[u - 1] + 1, w) for w in outside for u in range(1, degree + 1)]
        formula.lex_geq(original, permuted)
    return formula.num_vars, formula.clauses


def minimum_triangle_rule(encoding, degree, bound, first_free_var):
    formula = Formula()
    formula.num_vars = first_free_var - 1
    n = encoding.n
    triangle = {}
    for a, b, c in combinations(range(n), 3):
        t = formula.new_var()
        triangle[(a, b, c)] = t
        formula.add([-t, encoding.edge(a, b)])
        formula.add([-t, encoding.edge(a, c)])
        formula.add([-t, encoding.edge(b, c)])
    for x in range(1, n):
        incident = encoding.incident(x)
        previous = None
        for lit in incident:
            current = [formula.new_var() for _ in range(degree)]
            formula.add([-lit, current[0]])
            if previous is not None:
                for level in range(degree):
                    formula.add([-previous[level], current[level]])
                for level in range(1, degree):
                    formula.add([-lit, -previous[level - 1], current[level]])
            previous = current
        full_degree = previous[degree - 1]
        literals = [t for triple, t in triangle.items() if x in triple]
        registers_before = None
        for index, lit in enumerate(literals):
            registers = [formula.new_var() for _ in range(bound)]
            if registers_before is None:
                formula.add([-registers[0], lit])
                for level in range(1, bound):
                    formula.add([-registers[level]])
            else:
                formula.add([-registers[0], registers_before[0], lit])
                for level in range(1, bound):
                    formula.add([-registers[level], registers_before[level], lit])
                    formula.add([-registers[level], registers_before[level], registers_before[level - 1]])
            registers_before = registers
        formula.add([-full_degree, registers_before[bound - 1]])
    return formula.num_vars, formula.clauses


def maximum_triangle_rule(encoding, degree, bound, first_free_var):
    formula = Formula()
    formula.num_vars = first_free_var - 1
    n = encoding.n
    triangle = {}
    for a, b, c in combinations(range(n), 3):
        t = formula.new_var()
        triangle[(a, b, c)] = t
        formula.add([t, -encoding.edge(a, b), -encoding.edge(a, c), -encoding.edge(b, c)])
    for x in range(1, n):
        incident = encoding.incident(x)
        previous = None
        for lit in incident:
            current = [formula.new_var() for _ in range(degree)]
            formula.add([-lit, current[0]])
            if previous is not None:
                for level in range(degree):
                    formula.add([-previous[level], current[level]])
                for level in range(1, degree):
                    formula.add([-lit, -previous[level - 1], current[level]])
            previous = current
        full_degree = previous[degree - 1]
        literals = [t for triple, t in triangle.items() if x in triple]
        formula.at_most(literals, bound, guard=full_degree)
    return formula.num_vars, formula.clauses


def profile_constraints(encoding, degree, profile, first_free_var):
    formula = Formula()
    formula.num_vars = first_free_var - 1
    outside = list(range(degree + 1, encoding.n))
    rows = [[encoding.edge(u, w) for u in range(1, degree + 1)] for w in outside]
    for row, size in zip(rows, profile):
        formula.at_most(row, size)
        formula.at_least(row, size)
    for position in range(len(outside) - 1):
        if profile[position] == profile[position + 1]:
            formula.lex_geq(rows[position], rows[position + 1])
    return formula.num_vars, formula.clauses


def dimacs_body(clauses):
    return "".join(" ".join(map(str, clause)) + " 0\n" for clause in clauses)


def decode_graph(n, edge_var, true_vars):
    return sorted(pair for pair, var in edge_var.items() if var in true_vars)


def parse_graph6(text):
    data = [ord(ch) - 63 for ch in text.strip()]
    if data[0] == 63:
        raise ValueError("large graph6 not supported")
    n = data[0]
    bits = []
    for value in data[1:]:
        bits.extend((value >> shift) & 1 for shift in range(5, -1, -1))
    edges = []
    position = 0
    for j in range(1, n):
        for i in range(j):
            if bits[position]:
                edges.append((i, j))
            position += 1
    return n, edges
