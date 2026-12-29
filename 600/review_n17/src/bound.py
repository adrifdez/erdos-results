import sys
from itertools import combinations, combinations_with_replacement


def link_data(order, edges):
    adjacency = [set() for _ in range(order)]
    for a, b in edges:
        adjacency[a].add(b)
        adjacency[b].add(a)
    triangles = sum(1 for a, b, c in combinations(range(order), 3)
                    if b in adjacency[a] and c in adjacency[a] and c in adjacency[b])
    min_induced = [None] * (order + 1)
    for mask in range(1 << order):
        size = bin(mask).count("1")
        induced = sum(1 for a, b in edges if (mask >> a) & 1 and (mask >> b) & 1)
        if min_induced[size] is None or induced < min_induced[size]:
            min_induced[size] = induced
    degrees = [len(adjacency[u]) for u in range(order)]
    return triangles, min_induced, degrees


def case_bound(n, k, d, edges):
    r = n - 1 - d
    triangles, min_induced, degrees = link_data(d, edges)
    budget = (k - 1) * len(edges) - 3 * triangles
    cross_cap = sum(min(r, d - 1 - deg) for deg in degrees)
    states = {(0, 0): 0}
    for _ in range(r):
        following = {}
        for (used, cross), inside in states.items():
            for a in range(d + 1):
                cost = used + min_induced[a]
                if cost > budget or cross + a > cross_cap:
                    continue
                key = (cost, cross + a)
                gain = inside + min(r - 1, d - a)
                if following.get(key, -1) < gain:
                    following[key] = gain
        states = following
    best_rest = max(cross + inside // 2 for (used, cross), inside in states.items())
    return d + len(edges) + best_rest


def case_bound_brute(n, k, d, edges):
    r = n - 1 - d
    triangles, min_induced, degrees = link_data(d, edges)
    budget = (k - 1) * len(edges) - 3 * triangles
    cross_cap = sum(min(r, d - 1 - deg) for deg in degrees)
    best = None
    for values in combinations_with_replacement(range(d + 1), r):
        if sum(min_induced[a] for a in values) > budget or sum(values) > cross_cap:
            continue
        rest = sum(values) + sum(min(r - 1, d - a) for a in values) // 2
        if best is None or rest > best:
            best = rest
    return d + len(edges) + best


def feasible_profiles(n, k, d, edges, m):
    r = n - 1 - d
    triangles, min_induced, degrees = link_data(d, edges)
    budget = (k - 1) * len(edges) - 3 * triangles
    cross_cap = sum(min(r, d - 1 - deg) for deg in degrees)
    profiles = []
    for values in combinations_with_replacement(range(d + 1), r):
        cross = sum(values)
        if cross > cross_cap or sum(min_induced[a] for a in values) > budget:
            continue
        caps = []
        for index, a in enumerate(values):
            partners = sum(1 for other, b in enumerate(values) if other != index and a + b <= d + k)
            caps.append(min(r - 1, d - a, partners))
        if d + len(edges) + cross + sum(caps) // 2 >= m:
            profiles.append(tuple(sorted(values, reverse=True)))
    return profiles


_max_edges_cache = {}


def max_outside_edges(values, d, k, r):
    key = (values, d, k, r)
    if key in _max_edges_cache:
        return _max_edges_cache[key]
    size = len(values)
    caps = [min(r - 1, d - a) for a in values]
    allowed = [[j for j in range(size) if j != i and values[i] + values[j] <= d + k] for i in range(size)]
    memo = {}

    def best_from(i, remaining):
        if i == size:
            return 0
        state = (i, remaining)
        if state in memo:
            return memo[state]
        later = [j for j in allowed[i] if j > i and remaining[j] > 0]
        result = 0
        for chosen in range(min(remaining[i], len(later)) + 1):
            for subset in combinations(later, chosen):
                following = list(remaining)
                for j in subset:
                    following[j] -= 1
                value = chosen + best_from(i + 1, tuple(following))
                if value > result:
                    result = value
        memo[state] = result
        return result

    answer = best_from(0, tuple(caps))
    _max_edges_cache[key] = answer
    return answer


def feasible_profiles_exact(n, k, d, edges, m):
    r = n - 1 - d
    triangles, min_induced, degrees = link_data(d, edges)
    budget = (k - 1) * len(edges) - 3 * triangles
    cross_cap = sum(min(r, d - 1 - deg) for deg in degrees)
    profiles = []
    for values in combinations_with_replacement(range(d, -1, -1), r):
        cross = sum(values)
        if cross > cross_cap or sum(min_induced[a] for a in values) > budget:
            continue
        if d + len(edges) + cross + max_outside_edges(values, d, k, r) >= m:
            profiles.append(values)
    return profiles


def case_bound_strong(n, k, d, edges):
    r = n - 1 - d
    triangles, min_induced, degrees = link_data(d, edges)
    budget = (k - 1) * len(edges) - 3 * triangles
    cross_cap = sum(min(r, d - 1 - deg) for deg in degrees)
    best = None
    for values in combinations_with_replacement(range(d + 1), r):
        cross = sum(values)
        if cross > cross_cap or sum(min_induced[a] for a in values) > budget:
            continue
        caps = []
        for index, a in enumerate(values):
            partners = sum(1 for other, b in enumerate(values) if other != index and a + b <= d + k)
            caps.append(min(r - 1, d - a, partners))
        rest = cross + sum(caps) // 2
        if best is None or rest > best:
            best = rest
    return d + len(edges) + (best if best is not None else -10 ** 6)


if __name__ == "__main__":
    import random
    import subprocess
    sys.path.insert(0, __import__("os").path.dirname(__import__("os").path.abspath(__file__)))
    from encode import parse_graph6
    n, k = int(sys.argv[1]), int(sys.argv[2])
    samples = int(sys.argv[3]) if len(sys.argv) > 3 else 30
    rng = random.Random(1)
    for d in range(3, n - 1):
        result = subprocess.run(["nauty-geng", "-q", "-d1", f"-D{k}", str(d)], capture_output=True, text=True)
        graphs = result.stdout.split()
        if not graphs or n - 1 - d < 1:
            continue
        chosen = rng.sample(graphs, min(samples, len(graphs)))
        mismatches = 0
        for g6 in chosen:
            order, edges = parse_graph6(g6)
            if case_bound(n, k, d, edges) != case_bound_brute(n, k, d, edges):
                mismatches += 1
        print(f"n={n} k={k} d={d} checked={len(chosen)} mismatches={mismatches}", flush=True)
