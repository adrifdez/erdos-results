import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bound import case_bound, case_bound_strong, feasible_profiles, feasible_profiles_exact


def load(path):
    with open(path) as handle:
        rows = [line.split() for line in handle if line.strip()]
    n = int(rows[0][0])
    adjacency = [set() for _ in range(n)]
    for a, b in rows[1:]:
        adjacency[int(a)].add(int(b))
        adjacency[int(b)].add(int(a))
    return n, adjacency


def main():
    path, k, m = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    n, adjacency = load(path)
    edges = sum(len(a) for a in adjacency) // 2
    max_degree = max(len(a) for a in adjacency)
    all_ok = True
    for v in range(n):
        if len(adjacency[v]) != max_degree:
            continue
        neighbours = sorted(adjacency[v])
        position = {u: i for i, u in enumerate(neighbours)}
        link = [(position[a], position[b]) for a in neighbours for b in adjacency[a]
                if b in position and position[a] < position[b]]
        outside = [w for w in range(n) if w != v and w not in adjacency[v]]
        profile = tuple(sorted((len(adjacency[w] & adjacency[v]) for w in outside), reverse=True))
        basic = case_bound(n, k, max_degree, link)
        strong = case_bound_strong(n, k, max_degree, link)
        feasible = profile in feasible_profiles(n, k, max_degree, link, m) and profile in feasible_profiles_exact(n, k, max_degree, link, m)
        ok = basic >= edges and strong >= edges and feasible
        all_ok &= ok
        print(f"v={v} deg={max_degree} link_edges={len(link)} profile={profile} "
              f"bound_basic={basic} bound_strong={strong} graph_edges={edges} profile_feasible_for_m{m}={feasible} {'OK' if ok else 'VIOLATION'}")
    print("ALL OK" if all_ok else "LEMMA VIOLATED")


if __name__ == "__main__":
    main()
