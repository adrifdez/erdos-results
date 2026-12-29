import sys


def read_graph(path):
    with open(path) as handle:
        tokens = handle.read().split()
    vertex_count = int(tokens[0])
    edge_count = int(tokens[1])
    numbers = [int(t) for t in tokens[2:]]
    if len(numbers) != 2 * edge_count:
        raise ValueError("edge list length does not match the header")
    edges = [(numbers[2 * i], numbers[2 * i + 1]) for i in range(edge_count)]
    return vertex_count, edges


def verdict(vertex_count, edges, max_book):
    neighbours = [set() for _ in range(vertex_count)]
    for a, b in edges:
        if not (0 <= a < vertex_count and 0 <= b < vertex_count):
            return False, f"vertex out of range in edge {a} {b}"
        if a == b:
            return False, f"loop at {a}"
        if b in neighbours[a]:
            return False, f"repeated edge {a} {b}"
        neighbours[a].add(b)
        neighbours[b].add(a)
    books = [len(neighbours[a] & neighbours[b]) for a, b in edges]
    low = min(books, default=None)
    high = max(books, default=None)
    if edges and low < 1:
        return False, f"an edge lies in no triangle (min book {low})"
    if edges and high > max_book:
        return False, f"an edge lies in {high} > {max_book} triangles"
    return True, f"n={vertex_count} edges={len(edges)} book sizes in [{low}, {high}]"


def main():
    path = sys.argv[1]
    max_book = int(sys.argv[2])
    expected_edges = int(sys.argv[3]) if len(sys.argv) > 3 else None
    vertex_count, edges = read_graph(path)
    ok, message = verdict(vertex_count, edges, max_book)
    if ok and expected_edges is not None and len(edges) < expected_edges:
        ok, message = False, f"only {len(edges)} edges, expected at least {expected_edges}"
    print(("ACCEPT " if ok else "REJECT ") + message)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
