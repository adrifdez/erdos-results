import itertools
import subprocess
import sys

ORDER = 29
JUMPS = (2, 4, 5, 8, 9, 10)


def build_edges():
    distances = {d % ORDER for j in JUMPS for d in (j, -j)}
    return sorted({(min(u, v), max(u, v)) for u in range(ORDER) for v in range(ORDER) if u != v and (v - u) % ORDER in distances})


def adjacency(edges):
    neighbours = [set() for _ in range(ORDER)]
    for u, v in edges:
        neighbours[u].add(v)
        neighbours[v].add(u)
    return neighbours


def graph6(neighbours):
    bits = [1 if i in neighbours[j] else 0 for j in range(ORDER) for i in range(j)]
    bits += [0] * (-len(bits) % 6)
    chars = [chr(63 + int("".join(map(str, bits[k:k + 6])), 2)) for k in range(0, len(bits), 6)]
    return chr(63 + ORDER) + "".join(chars)


def has_k4(neighbours):
    return any(all(b in neighbours[a] for a, b in itertools.combinations(quad, 2)) for quad in itertools.combinations(range(ORDER), 4))


def find_triangle(neighbours):
    return next(t for t in itertools.combinations(range(ORDER), 3) if all(b in neighbours[a] for a, b in itertools.combinations(t, 2)))


def colouring_cnf(edges, colours, fixed):
    variable = lambda v, c: v * colours + c + 1
    clauses = [[variable(v, c) for c in range(colours)] for v in range(ORDER)]
    clauses += [[-variable(u, c), -variable(v, c)] for u, v in edges for c in range(colours)]
    clauses += [[variable(v, c)] for c, v in enumerate(fixed)]
    return ORDER * colours, clauses


def write_cnf(path, count, clauses):
    with open(path, "w") as handle:
        handle.write(f"p cnf {count} {len(clauses)}\n")
        handle.writelines(" ".join(map(str, clause)) + " 0\n" for clause in clauses)


def main():
    edges = build_edges()
    neighbours = adjacency(edges)
    assert all(len(n) == 2 * len(JUMPS) for n in neighbours)
    assert not has_k4(neighbours)
    triangle = find_triangle(neighbours)
    with open("c29.g6", "w") as handle:
        handle.write(graph6(neighbours) + "\n")
    count, clauses = colouring_cnf(edges, 6, triangle)
    write_cnf("c29_six.cnf", count, clauses)
    count7, clauses7 = colouring_cnf(edges, 7, triangle)
    write_cnf("c29_seven.cnf", count7, clauses7)
    print(f"order {ORDER} jumps {JUMPS} edges {len(edges)} regular {2 * len(JUMPS)} k4free yes triangle {triangle}")


if __name__ == "__main__":
    main()
