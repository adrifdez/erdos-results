import json
import re
import sys
from functools import lru_cache
from pathlib import Path

folder = Path(sys.argv[1])
claimed = {entry["n"]: entry for entry in json.loads(Path(sys.argv[2]).read_text())}


def largest_subset(n, blockers):
    elements = list(range(n + 1, 2 * n))
    index = {c: i for i, c in enumerate(elements)}
    neighbours = [0] * len(elements)
    for i, c in enumerate(elements):
        for b in blockers:
            other = b - c
            if other != c and other in index:
                neighbours[i] |= 1 << index[other]

    @lru_cache(maxsize=None)
    def best(mask):
        if not mask:
            return 0
        rest, pivot, top = mask, None, -1
        while rest:
            low = rest & -rest
            vertex = low.bit_length() - 1
            degree = (neighbours[vertex] & mask).bit_count()
            if degree <= 1:
                return 1 + best(mask & ~(neighbours[vertex] | low))
            if degree > top:
                pivot, top = vertex, degree
            rest ^= low
        bit = 1 << pivot
        return max(best(mask & ~bit), 1 + best(mask & ~(bit | neighbours[pivot])))

    return best((1 << len(elements)) - 1)


def read_run(paths):
    exact, reached = {}, None
    for path in paths:
        if not path.exists():
            continue
        for line in path.read_text().splitlines():
            found = re.match(r"SAT s=(\d+) N=(\d+) k=(\d+) .*T=([\d,]*)$", line)
            if found:
                s, size, k = map(int, found.groups()[:3])
                sums = [int(x) for x in found[4].split(",") if x]
                n = size + 1
                blockers = [t + 2 * n for t in sums]
                assert len(sums) <= k and all(2 * n < b < 4 * n for b in blockers)
                assert largest_subset(n, blockers) <= s, line
                exact[size] = k
            found = re.match(r"EXCEEDS s=(\d+) N=(\d+) K>=(\d+)", line)
            if found:
                reached = (int(found[2]), int(found[3]))
    return exact, reached


tables = {}
for program, names in {"windows": ["w"], "descending": ["d", "e"]}.items():
    tables[program] = {s: read_run([folder / f"{name}{s}.log" for name in names]) for s in range(2, 20)}
    print(program, {s: (max(exact, default=None), reached) for s, (exact, reached) in tables[program].items()})

for s in range(2, 20):
    first, second = tables["windows"][s][0], tables["descending"][s][0]
    differing = [(size, first[size], second[size]) for size in first.keys() & second.keys() if first[size] != second[size]]
    print("s", s, "common sizes", len(first.keys() & second.keys()), "differences", differing)


def lower(size, s):
    if s == 1:
        return 2 * size - 3
    if s >= size:
        return 0
    if s >= 20:
        return 1
    exact, reached = tables["windows"][s]
    if size in exact:
        return exact[size]
    if reached and size >= reached[0]:
        return reached[1]
    raise ValueError((size, s))


for size in range(2, 48):
    values = {s: s + lower(size, s) for s in range(1, size + 1)}
    value = min(values.values())
    entry = claimed.get(size + 1)
    print(f"f({size + 1}) >= {value} attained at s={[s for s in values if values[s] == value]}", "claimed", entry and entry["value"])

for n, entry in claimed.items():
    blockers = entry["B"]
    distinct = len(set(blockers)) == len(blockers) and all(2 * n < b < 4 * n for b in blockers)
    subset = largest_subset(n, blockers)
    print(f"witness n={n} distinct_in_range={distinct} |B|={len(blockers)} max|C|={subset} total={len(blockers) + subset} claimed={entry['value']} equal={len(blockers) + subset == entry['value']}")
    sums = [b - 2 * n for b in blockers]
    for s in range(subset, 20):
        exact, reached = tables["windows"][s]
        for length in range(s + 1, n - 1):
            least = exact.get(length, reached[1] if reached and length >= reached[0] else 0)
            for start in range(1, n - length + 1):
                inside = sum(2 * start + 1 <= t <= 2 * (start + length - 1) - 1 for t in sums)
                if start + length - 1 <= n - 1 and inside < least:
                    print("WINDOW BOUND CONTRADICTED", n, s, length, start, inside, least)
