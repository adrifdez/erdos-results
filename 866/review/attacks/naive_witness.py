import itertools
import re
import sys


def contains(kept, terms, top):
    partners = {b: {c for c in range(-top, 2 * top + 1) if c != b and b + c in kept} for b in range(-top, 2 * top + 1)}

    def grow(common, need):
        if need == 0:
            return True
        return any(grow({c for c in common & partners[b] if c > b}, need - 1) for b in sorted(common))

    return grow(set(partners), terms)


bad = count = 0
seen = set()
for name in sys.argv[1:]:
    for line in open(name):
        terms, blocks, omitted, value = map(int, re.match(r"k=(\d+) N=(\d+) r=(\d+) g=(\d+)", line).groups())
        removed = {int(word) for word in line.split("removed")[1].split()}
        kept = set(range(1, 2 * blocks + 1)) - removed
        right = len(removed) <= omitted and value == blocks - omitted + 1 and not contains(kept, terms, 2 * blocks)
        count += 1
        bad += not right
        seen.add((terms, blocks))
print(f"witnesses {count} entries {len(seen)} bad {bad}")
