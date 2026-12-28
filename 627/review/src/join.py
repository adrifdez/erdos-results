edges = set()
for i in range(5):
    edges.add(frozenset((i, (i + 1) % 5)))
    edges.add(frozenset((5 + i, 5 + (i + 1) % 5)))
    for j in range(5):
        edges.add(frozenset((i, 5 + j)))
bits = [int(frozenset((i, j)) in edges) for j in range(10) for i in range(j)]
bits += [0] * (-len(bits) % 6)
print(chr(73) + "".join(chr(63 + int("".join(map(str, bits[p:p + 6])), 2)) for p in range(0, len(bits), 6)))
