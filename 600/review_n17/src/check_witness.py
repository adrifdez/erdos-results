import sys
from itertools import combinations


def parse_graph(path):
    with open(path) as handle:
        tokens = [line.split() for line in handle if line.strip()]
    header = tokens[0]
    if len(header) != 2:
        raise ValueError(f"bad header {header}")
    n, m = int(header[0]), int(header[1])
    edges = []
    for row in tokens[1:]:
        if len(row) != 2:
            raise ValueError(f"bad edge line {row}")
        edges.append((int(row[0]), int(row[1])))
    return n, m, edges


def check(path, k_max):
    n, m_declared, edges = parse_graph(path)
    problems = []
    if len(edges) != m_declared:
        problems.append(f"declared {m_declared} edges, found {len(edges)} lines")
    seen = set()
    adjacency = [set() for _ in range(n)]
    for u, v in edges:
        if not (0 <= u < n and 0 <= v < n):
            problems.append(f"vertex out of range in {u} {v}")
            continue
        if u == v:
            problems.append(f"loop at {u}")
            continue
        key = (min(u, v), max(u, v))
        if key in seen:
            problems.append(f"repeated edge {key}")
        seen.add(key)
        adjacency[u].add(v)
        adjacency[v].add(u)
    triangle_counts = {}
    for u, v in sorted(seen):
        triangle_counts[(u, v)] = len(adjacency[u] & adjacency[v])
    bad = {e: t for e, t in triangle_counts.items() if not 1 <= t <= k_max}
    if bad:
        problems.append(f"edges outside 1..{k_max} triangles: {bad}")
    triangles = sum(1 for a, b, c in combinations(range(n), 3)
                    if b in adjacency[a] and c in adjacency[a] and c in adjacency[b])
    histogram = {}
    for t in triangle_counts.values():
        histogram[t] = histogram.get(t, 0) + 1
    degrees = sorted((len(a) for a in adjacency), reverse=True)
    print(f"file={path}")
    print(f"n={n} declared_m={m_declared} distinct_edges={len(seen)} lines={len(edges)}")
    print(f"degree_sequence={degrees}")
    print(f"triangles_total={triangles} sum_t(e)={sum(triangle_counts.values())} (must be 3*triangles={3 * triangles})")
    print(f"edges_by_triangle_count={dict(sorted(histogram.items()))}")
    print("RESULT:", "OK" if not problems else "FAIL " + "; ".join(problems))
    return not problems


if __name__ == "__main__":
    ok = check(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 3)
    sys.exit(0 if ok else 1)
