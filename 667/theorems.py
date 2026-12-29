import itertools
import os
import sys
import tarfile
from collections import Counter
from functools import lru_cache
from math import comb, factorial
from pathlib import Path

HERE = Path(__file__).resolve().parent


def parse_graph6(text):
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


def complement(adjacency):
    n = len(adjacency)
    return [[i != j and not adjacency[i][j] for j in range(n)] for i in range(n)]


def components(adjacency):
    n = len(adjacency)
    seen = set()
    parts = []
    for start in range(n):
        if start in seen:
            continue
        stack, part = [start], set()
        while stack:
            v = stack.pop()
            if v in part:
                continue
            part.add(v)
            stack.extend(u for u in range(n) if adjacency[v][u] and u not in part)
        seen |= part
        parts.append(sorted(part))
    return parts


def component_type(adjacency, part):
    degrees = sorted(sum(adjacency[v][u] for u in part) for v in part)
    if len(part) == 1:
        return "K1"
    if len(part) == 2:
        return "K2"
    if len(part) == 3 and degrees == [2, 2, 2]:
        return "K3"
    if len(part) == 4 and degrees == [1, 1, 2, 2]:
        return "P4"
    return f"other{len(part)}:{degrees}"


def complement_profile(graph6):
    co = complement(parse_graph6(graph6))
    return Counter(component_type(co, part) for part in components(co))


def has_triangle(adjacency):
    n = len(adjacency)
    return any(adjacency[a][b] and adjacency[a][c] and adjacency[b][c] for a, b, c in itertools.combinations(range(n), 3))


def edge_set(adjacency):
    n = len(adjacency)
    return frozenset((i, j) for i, j in itertools.combinations(range(n), 2) if adjacency[i][j])


def canonical_and_automorphisms(adjacency):
    n = len(adjacency)
    edges = edge_set(adjacency)
    best, automorphisms = None, 0
    for perm in itertools.permutations(range(n)):
        image = tuple(sorted(tuple(sorted((perm[i], perm[j]))) for i, j in edges))
        if best is None or image < best:
            best = image
        if frozenset(image) == edges:
            automorphisms += 1
    return best, automorphisms


@lru_cache(maxsize=None)
def labelled_triangle_free(n):
    pairs = list(itertools.combinations(range(n), 2))
    total = 0
    for mask in range(1 << len(pairs)):
        adjacency = [[False] * n for _ in range(n)]
        for bit, (i, j) in enumerate(pairs):
            if mask >> bit & 1:
                adjacency[i][j] = adjacency[j][i] = True
        total += not has_triangle(adjacency)
    return total


def check_theorem0(p, q, m, big_n, graphs):
    problems = []
    if big_n != p:
        problems.append(f"N = {big_n}, Theorem 0 gives {p}")
    forms = []
    orbit_sum = 0
    for graph6 in graphs:
        adjacency = parse_graph6(graph6)
        if len(adjacency) != p - 1:
            problems.append(f"{graph6} has {len(adjacency)} vertices")
            continue
        if has_triangle(adjacency):
            problems.append(f"{graph6} has a triangle")
        form, automorphisms = canonical_and_automorphisms(adjacency)
        forms.append(form)
        orbit_sum += factorial(p - 1) // automorphisms
    if len(set(forms)) != len(forms):
        problems.append("two listed graphs are isomorphic")
    labelled = labelled_triangle_free(p - 1)
    if orbit_sum != labelled:
        problems.append(f"the listed classes cover {orbit_sum} labelled graphs, but there are {labelled} triangle-free ones")
    return problems, f"N = p = {p}, {len(graphs)} graphs = all triangle-free graphs on {p - 1} vertices ({labelled} labelled)"


def check_theorem1(p, q, m, big_n, graphs):
    problems = []
    expected_n = 2 * m + 1 if p == 5 else 2 * m + 2
    if big_n != expected_n:
        problems.append(f"N = {big_n}, Theorem 1 gives {expected_n}")
    profiles = []
    for graph6 in graphs:
        if len(parse_graph6(graph6)) != expected_n - 1:
            problems.append(f"{graph6} has the wrong order")
        profiles.append(complement_profile(graph6))
    if p == 5:
        expected = [Counter({"P4": a, "K2": m - 2 * a}) for a in range(m // 2 + 1)]
        expected = [+profile for profile in expected]
        description = f"N = 2m+1 = {expected_n}, complements of aP4 + bK2 with 2a+b = m, {m // 2 + 1} graphs"
    else:
        expected = [+Counter({"K3": 1, "K2": m - 1})]
        description = f"N = 2m+2 = {expected_n}, complement of K3 + {m - 1}K2, 1 graph"
    if sorted(map(sorted_items, profiles)) != sorted(map(sorted_items, expected)):
        problems.append(f"complement structures {[dict(x) for x in profiles]} differ from {[dict(x) for x in expected]}")
    return problems, description


def sorted_items(counter):
    return tuple(sorted(counter.items()))


def main():
    table = {}
    with open(HERE / "data" / "table.txt") as handle:
        for line in handle:
            p, q, m, big_n, count, witness = line.split()
            table[(int(p), int(q), int(m))] = (int(big_n), int(count), witness)
    lists = {}
    with tarfile.open(HERE / "data" / "extremal.tar.xz") as archive:
        for member in archive.getmembers():
            if member.isfile():
                lists[os.path.basename(member.name)[:-3]] = archive.extractfile(member).read().decode().split()
    checked = failures = 0
    for (p, q, m), (big_n, count, witness) in sorted(table.items()):
        theorem0 = m == 2 and p * p // 4 < q
        theorem1 = q == comb(p - 1, 2) + 1 and m >= 3
        if not (theorem0 or theorem1):
            continue
        graphs = lists[f"p{p}_q{q}_m{m}"]
        problems, description = (check_theorem0 if theorem0 else check_theorem1)(p, q, m, big_n, graphs)
        if count != len(graphs):
            problems.append(f"count {count} but {len(graphs)} graphs listed")
        if witness not in graphs:
            problems.append("witness not among the listed graphs")
        checked += 1
        failures += bool(problems)
        label = "Theorem 0" if theorem0 else "Theorem 1"
        print(f"{'PASS' if not problems else 'FAIL'} {p} {q} {m} N={big_n} count={count} [{label}]: {description}"
              + ("" if not problems else " -- " + "; ".join(problems)))
    print(f"RESULT {checked - failures}/{checked} cells agree with Theorems 0 and 1, values, counts and extremal graphs")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
