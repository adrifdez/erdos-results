import re
import sys
from collections import defaultdict
from pathlib import Path


def read_known(path):
    text = Path(path).read_text()
    rows = re.findall(r"^%[STU] \S+ (.*)", text, re.M)
    return [int(x) for x in ",".join(rows).replace(",,", ",").strip(",").split(",")]


def read_logs(paths):
    exact, at_least = defaultdict(dict), defaultdict(dict)
    for path in paths:
        for line in Path(path).read_text().splitlines():
            if match := re.match(r"SAT s=(\d+) N=(\d+) k=(\d+)", line):
                s, vertices, size = map(int, match.groups())
                exact[s][vertices] = size
                at_least[s][vertices] = max(size, at_least[s].get(vertices, 0))
            elif match := re.match(r"UNSAT s=(\d+) N=(\d+) k=(\d+)", line):
                s, vertices, size = map(int, match.groups())
                at_least[s][vertices] = max(size + 1, at_least[s].get(vertices, 0))
    return exact, at_least


def lower_bound(at_least, s, vertices):
    if s >= vertices:
        return vertices
    if s == 0:
        return vertices
    if s == 1:
        return 1 + 2 * vertices - 3
    proved = [size for length, size in at_least.get(s, {}).items() if length <= vertices]
    return s + max(proved, default=1)


def bounds(exact, at_least, vertices):
    upper = min([vertices] + [s + sizes[vertices] for s, sizes in exact.items() if vertices in sizes])
    lower = min(lower_bound(at_least, s, vertices) for s in range(1, vertices + 1))
    return lower, upper


known = read_known(sys.argv[1])
exact, at_least = read_logs(sys.argv[2:])
mismatches = 0
for n in range(2, max(max(sizes) for sizes in exact.values()) + 2):
    lower, upper = bounds(exact, at_least, n - 1)
    expected = known[n - 1] if n <= len(known) else None
    consistent = expected is None or lower <= expected <= upper
    mismatches += not consistent
    loose = [s for s in range(1, n) if lower_bound(at_least, s, n - 1) < upper]
    print(f"a({n}) in [{lower},{upper}] oeis={expected} {'exact' if lower == upper else f'open at s={loose}'}{'' if consistent else ' DIFFERENT'}")
print("mismatches", mismatches)
