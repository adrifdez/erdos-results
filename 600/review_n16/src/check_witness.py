import sys
from itertools import combinations


def read_graph(path):
    with open(path) as handle:
        tokens = handle.read().split()
    n, m = int(tokens[0]), int(tokens[1])
    pairs = [(int(tokens[2 + 2 * i]), int(tokens[3 + 2 * i])) for i in range((len(tokens) - 2) // 2)]
    return n, m, pairs, len(tokens)


def main(path, k_max):
    n, m, pairs, token_count = read_graph(path)
    problems = []
    if token_count != 2 + 2 * m:
        problems.append(f"token count {token_count} != 2 + 2*m = {2 + 2 * m}")
    if len(pairs) != m:
        problems.append(f"edge lines {len(pairs)} != header m {m}")
    edge_set = set()
    for u, v in pairs:
        if not (0 <= u < n and 0 <= v < n):
            problems.append(f"vertex out of range in edge {u} {v}")
        if u == v:
            problems.append(f"loop {u} {v}")
        key = (min(u, v), max(u, v))
        if key in edge_set:
            problems.append(f"repeated edge {u} {v}")
        edge_set.add(key)
    adjacency = [set() for _ in range(n)]
    for u, v in edge_set:
        adjacency[u].add(v)
        adjacency[v].add(u)
    counts = {}
    for u, v in sorted(edge_set):
        counts[(u, v)] = len(adjacency[u] & adjacency[v])
    histogram = {}
    for value in counts.values():
        histogram[value] = histogram.get(value, 0) + 1
    bad = [(e, c) for e, c in counts.items() if c < 1 or c > k_max]
    triangles = sum(1 for a, b, c in combinations(range(n), 3) if b in adjacency[a] and c in adjacency[a] and c in adjacency[b])
    degrees = sorted((len(a) for a in adjacency), reverse=True)
    print(f"n={n} header_m={m} distinct_edges={len(edge_set)} triangles={triangles}")
    print(f"degree sequence={degrees}")
    print(f"triangles-per-edge histogram={dict(sorted(histogram.items()))}")
    print(f"edges outside [1,{k_max}]: {bad}")
    print("problems:", problems if problems else "none")
    print("OK" if not problems and not bad and len(edge_set) == m else "FAIL")


if __name__ == "__main__":
    main(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 3)
