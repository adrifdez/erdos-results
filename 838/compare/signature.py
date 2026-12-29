import sys
from itertools import combinations
from collections import Counter


def orientation_table(bits, m):
    chi = [[[0] * m for _ in range(m)] for _ in range(m)]
    for (i, j, k), bit in zip(combinations(range(m), 3), bits):
        s = 1 if bit == "1" else -1
        chi[i][j][k] = chi[j][k][i] = chi[k][i][j] = s
        chi[j][i][k] = chi[i][k][j] = chi[k][j][i] = -s
    return chi


def signature(bits, m):
    chi = orientation_table(bits, m)
    depth = [0] * m
    contained = set()
    for a, b, c in combinations(range(m), 3):
        s = chi[a][b][c]
        ab, bc, ca = chi[a][b], chi[b][c], chi[c][a]
        for d in range(m):
            if ab[d] == s and bc[d] == s and ca[d] == s and d != a and d != b and d != c:
                depth[d] += 1
                contained.add(frozenset((a, b, c, d)))
    convex_quads = sum(1 for q in combinations(range(m), 4) if frozenset(q) not in contained)
    return (convex_quads, tuple(sorted(depth)))


def main():
    m = int(sys.argv[1])
    counts = Counter()
    for line in sys.stdin:
        parts = line.split()
        if parts:
            counts[signature(parts[-1], m)] += 1
    for key, value in sorted(counts.items()):
        print(key[0], " ".join(map(str, key[1])), value)


if __name__ == "__main__":
    main()
