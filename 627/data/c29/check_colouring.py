import sys

from circulant29 import ORDER, adjacency, build_edges


def main():
    colours = [int(x) for x in open(sys.argv[1]).read().split()]
    assert len(colours) == ORDER
    edges = build_edges()
    bad = [(u, v) for u, v in edges if colours[u] == colours[v]]
    used = len(set(colours))
    print(f"colouring of {ORDER} vertices with {used} colours, monochromatic edges {len(bad)}")
    sys.exit(0 if not bad and used <= 7 else 1)


if __name__ == "__main__":
    main()
