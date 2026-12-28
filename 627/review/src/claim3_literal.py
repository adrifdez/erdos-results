import sys
from itertools import combinations


def adjacency(text):
    order = ord(text[0]) - 63
    bits = [(ord(c) - 63) >> (5 - i) & 1 for c in text[1:] for i in range(6)]
    masks = [0] * order
    position = 0
    for high in range(order):
        for low in range(high):
            if bits[position]:
                masks[low] |= 1 << high
                masks[high] |= 1 << low
            position += 1
    return masks


def independent_sets(masks, size):
    for chosen in combinations(range(len(masks)), size):
        if all(not masks[a] >> b & 1 for a, b in combinations(chosen, 2)):
            yield chosen


size = int(sys.argv[1])
total = some = all_heaviest_fail = 0
for line in sys.stdin:
    masks = adjacency(line.strip())
    sets = list(independent_sets(masks, size))
    degree = [bin(m).count("1") for m in masks]
    key = lambda chosen: (sum(degree[v] for v in chosen), sum(degree[v] ** 2 for v in chosen))
    best = max(map(key, sets))
    layered = [chosen for chosen in sets if any(not set(chosen) & set(other) for other in sets)]
    total += 1
    some += bool(layered)
    all_heaviest_fail += bool(layered) and not any(key(chosen) == best for chosen in layered)
print(f"maximal {total} with a layered decomposition {some} of which missed by the rule on M {all_heaviest_fail}")
