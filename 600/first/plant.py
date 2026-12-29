import argparse
import itertools
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from encode import build

CADICAL = os.environ.get("CADICAL", "cadical")


def read_edges(path):
    tokens = Path(path).read_text().split()
    n = int(tokens[1])
    numbers = list(map(int, tokens[2:]))
    return n, {(min(u, v), max(u, v)) for u, v in zip(numbers[0::2], numbers[1::2])}


def case_of(n, edges):
    adjacency = [[False] * n for _ in range(n)]
    for u, v in edges:
        adjacency[u][v] = adjacency[v][u] = True
    degree = [sum(row) for row in adjacency]
    triangles = [sum(adjacency[a][b] for a, b in itertools.combinations([w for w in range(n) if adjacency[v][w]], 2)) for v in range(n)]
    top = max(degree)
    chosen = max((v for v in range(n) if degree[v] == top), key=lambda v: triangles[v])
    return adjacency, top, triangles[chosen], chosen


def canonical_labelling(n, adjacency, top, chosen):
    neighbours = [w for w in range(n) if adjacency[chosen][w]]
    others = [w for w in range(n) if w != chosen and not adjacency[chosen][w]]
    order = [chosen] + neighbours + others

    def row(label, skip):
        return [adjacency[order[label]][order[column]] for column in range(n) if column not in skip]

    swapped = True
    while swapped:
        swapped = False
        for i in range(1, n - 1):
            if (i <= top) != (i + 1 <= top):
                continue
            if row(i, (i, i + 1)) < row(i + 1, (i, i + 1)):
                order[i], order[i + 1] = order[i + 1], order[i]
                swapped = True
    return order


def books_ok(n, edges, k):
    matrix = [[False] * n for _ in range(n)]
    for u, v in edges:
        matrix[u][v] = matrix[v][u] = True
    return all(1 <= sum(matrix[u][w] and matrix[v][w] for w in range(n)) <= k for u, v in edges)


def structure_ok(n, edges, top, inner):
    matrix = [[False] * n for _ in range(n)]
    for u, v in edges:
        matrix[u][v] = matrix[v][u] = True
    degree = [sum(row) for row in matrix]
    if [w for w in range(n) if matrix[0][w]] != list(range(1, top + 1)) or max(degree) > top:
        return False
    if sum(matrix[a][b] for a, b in itertools.combinations(range(1, top + 1), 2)) != inner:
        return False
    for v in range(1, n):
        around = [w for w in range(n) if matrix[v][w]]
        if degree[v] == top and sum(matrix[a][b] for a, b in itertools.combinations(around, 2)) > inner:
            return False
    for i in range(1, n - 1):
        if (i <= top) == (i + 1 <= top):
            columns = [w for w in range(n) if w not in (i, i + 1)]
            if [matrix[i][w] for w in columns] < [matrix[i + 1][w] for w in columns]:
                return False
    return True


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("graph")
    parser.add_argument("k", type=int)
    parser.add_argument("--min-edges", type=int)
    parser.add_argument("--expect", choices=["sat", "unsat"], default="sat")
    parser.add_argument("--perturb", choices=["add", "remove"])
    args = parser.parse_args()
    n, edges = read_edges(args.graph)
    adjacency, top, inner, chosen = case_of(n, edges)
    order = canonical_labelling(n, adjacency, top, chosen)
    position = {vertex: label for label, vertex in enumerate(order)}
    relabelled = {(min(position[u], position[v]), max(position[u], position[v])) for u, v in edges}
    min_edges = args.min_edges if args.min_edges is not None else len(edges)
    if args.perturb:
        candidates = [pair for pair in itertools.combinations(range(n), 2) if (pair in relabelled) == (args.perturb == "remove")]
        suitable = [pair for pair in candidates if structure_ok(n, relabelled ^ {pair}, top, inner) and not books_ok(n, relabelled ^ {pair}, args.k)]
        if not suitable:
            print(f"no {args.perturb} toggle keeps the case structure and breaks a book")
            sys.exit(3)
        relabelled = relabelled ^ {suitable[0]}
        print(f"toggled pair {suitable[0]} ({args.perturb}): case structure kept, some book outside [1,{args.k}]")
        min_edges = min(min_edges, len(relabelled))
    elif not structure_ok(n, relabelled, top, inner):
        print("canonical labelling does not meet the case structure")
        sys.exit(1)
    formula, edge_var = build(n, args.k, min_edges, top, inner_edges=inner, top_triangles=True)
    for pair, var in edge_var.items():
        formula.add(var if pair in relabelled else -var)
    with tempfile.TemporaryDirectory() as folder:
        cnf = Path(folder) / "planted.cnf"
        formula.write(cnf)
        result = subprocess.run([CADICAL, "-q", "-n", str(cnf)], capture_output=True, text=True)
    outcome = {10: "sat", 20: "unsat"}.get(result.returncode, f"exit {result.returncode}")
    print(f"case D={top} m={inner} E>={min_edges}; planted graph with {len(relabelled)} edges: {outcome}")
    sys.exit(0 if outcome == args.expect else 1)


if __name__ == "__main__":
    main()
