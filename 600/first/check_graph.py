import sys


def read_graph(path):
    with open(path) as handle:
        tokens = handle.read().split()
    if len(tokens) < 2 or tokens[0] != "n":
        raise ValueError("first line must be: n <vertices>")
    vertices = int(tokens[1])
    numbers = [int(token) for token in tokens[2:]]
    if len(numbers) % 2:
        raise ValueError("odd number of endpoints")
    pairs = list(zip(numbers[0::2], numbers[1::2]))
    return vertices, pairs


def verdict(vertices, pairs, max_book, min_edges):
    problems = []
    adjacent = [set() for _ in range(vertices)]
    seen = set()
    for u, v in pairs:
        if not (0 <= u < vertices and 0 <= v < vertices):
            problems.append(f"vertex out of range in {u}-{v}")
            continue
        if u == v:
            problems.append(f"loop at {u}")
            continue
        key = (min(u, v), max(u, v))
        if key in seen:
            problems.append(f"repeated edge {u}-{v}")
            continue
        seen.add(key)
        adjacent[u].add(v)
        adjacent[v].add(u)
    books = {}
    for u, v in sorted(seen):
        common = [w for w in range(vertices) if w in adjacent[u] and w in adjacent[v]]
        books[(u, v)] = len(common)
        if not 1 <= len(common) <= max_book:
            problems.append(f"edge {u}-{v} lies in {len(common)} triangles")
    if len(seen) < min_edges:
        problems.append(f"only {len(seen)} edges, fewer than {min_edges}")
    return seen, books, problems


def main():
    if len(sys.argv) not in (3, 4):
        print("usage: check_graph.py <graph file> <k> [<minimum edges>]", file=sys.stderr)
        sys.exit(2)
    try:
        vertices, pairs = read_graph(sys.argv[1])
    except (OSError, ValueError) as error:
        print(f"problem: {error}")
        print("INVALID")
        sys.exit(1)
    max_book = int(sys.argv[2])
    min_edges = int(sys.argv[3]) if len(sys.argv) == 4 else 0
    seen, books, problems = verdict(vertices, pairs, max_book, min_edges)
    low = min(books.values(), default=None)
    high = max(books.values(), default=None)
    print(f"vertices={vertices} edges={len(seen)} min_book={low} max_book={high} k={max_book}")
    for line in problems[:20]:
        print(f"problem: {line}")
    if problems:
        print("INVALID")
        sys.exit(1)
    print("VALID")


if __name__ == "__main__":
    main()
