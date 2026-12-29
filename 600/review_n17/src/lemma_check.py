import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bound import case_bound, case_bound_strong, feasible_profiles, feasible_profiles_exact
from encode import parse_graph6


def check_graph(n, edges, k):
    adjacency = [set() for _ in range(n)]
    for a, b in edges:
        adjacency[a].add(b)
        adjacency[b].add(a)
    m = len(edges)
    delta = max(len(a) for a in adjacency)
    lower = -(-2 * m // n)
    degree_ok = lower <= delta and delta + (k * delta) // 2 + delta * (n - 1 - delta) >= m
    failures = 0 if degree_ok else 1
    for v in range(n):
        if len(adjacency[v]) != delta:
            continue
        neighbours = sorted(adjacency[v])
        position = {u: i for i, u in enumerate(neighbours)}
        link = [(position[a], position[b]) for a in neighbours for b in adjacency[a]
                if b in position and position[a] < position[b]]
        outside = [w for w in range(n) if w != v and w not in adjacency[v]]
        profile = tuple(sorted((len(adjacency[w] & adjacency[v]) for w in outside), reverse=True))
        if case_bound(n, k, delta, link) < m or case_bound_strong(n, k, delta, link) < m:
            failures += 1
        elif profile not in feasible_profiles(n, k, delta, link, m):
            failures += 1
        elif profile not in feasible_profiles_exact(n, k, delta, link, m):
            failures += 1
    return failures


def main():
    k = int(sys.argv[1])
    graphs = checked = failures = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        n, edges = parse_graph6(line)
        graphs += 1
        bad = check_graph(n, edges, k)
        if bad:
            failures += 1
            print("VIOLATION", line, flush=True)
        checked += 1
    print(f"k={k} graphs_checked={checked} violations={failures}")


if __name__ == "__main__":
    main()
