import sys
from itertools import combinations


def configurations(terms, top):
    found = set()

    def grow(members, mask):
        if len(members) == terms:
            found.add(mask)
            return
        integer = members[-1] + 1
        while integer + members[-1] <= top:
            sums = [integer + other for other in members]
            if min(sums) >= 1:
                grow([*members, integer], join(mask, sums))
            integer += 1

    def join(mask, sums):
        for total in sums:
            mask |= 1 << total
        return mask

    for smallest in range(-top, top + 1):
        grow([smallest], 0)
    return found


def largest_avoiding(terms, blocks):
    top = 2 * blocks
    masks = configurations(terms, top)
    minimal = [mask for mask in masks if not any(other != mask and other & mask == other for other in masks)]
    for removed in range(top + 1):
        for gone in combinations(range(1, top + 1), removed):
            hole = sum(1 << value for value in gone)
            if all(mask & hole for mask in minimal):
                return top - removed
    return 0


def main():
    terms, last = int(sys.argv[1]), int(sys.argv[2])
    values = [largest_avoiding(terms, blocks) - blocks + 1 for blocks in range(1, last + 1)]
    print(terms, *values)


main()
