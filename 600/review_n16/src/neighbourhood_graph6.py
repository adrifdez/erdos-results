import sys


def to_graph6(n, edges):
    bits = []
    for j in range(1, n):
        for i in range(j):
            bits.append(1 if (i, j) in edges else 0)
    while len(bits) % 6:
        bits.append(0)
    body = "".join(chr(63 + int("".join(map(str, bits[i:i + 6])), 2)) for i in range(0, len(bits), 6))
    return chr(63 + n) + body


tokens = open(sys.argv[1]).read().split()
n, m = int(tokens[0]), int(tokens[1])
adjacency = [set() for _ in range(n)]
for i in range(m):
    a, b = int(tokens[2 + 2 * i]), int(tokens[3 + 2 * i])
    adjacency[a].add(b)
    adjacency[b].add(a)
vertex = int(sys.argv[2]) if len(sys.argv) > 2 else 0
neighbours = sorted(adjacency[vertex])
index = {v: i for i, v in enumerate(neighbours)}
edges = {(index[a], index[b]) for a in neighbours for b in adjacency[a] if b in index and index[a] < index[b]}
print(len(neighbours), to_graph6(len(neighbours), edges))
