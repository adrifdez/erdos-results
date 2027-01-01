import sys
from array import array


def heights_up_to(limit):
    smallest = array("I", [0]) * (limit + 1)
    for i in range(2, limit + 1):
        if smallest[i] == 0:
            for j in range(i, limit + 1, i):
                if smallest[j] == 0:
                    smallest[j] = i
    height = {}
    for p in range(2, limit + 1):
        if smallest[p] != p:
            continue
        if p == 2:
            height[p] = 1
            continue
        best = 0
        n = p - 1
        while n > 1:
            r = smallest[n]
            best = max(best, height[r])
            while n % r == 0:
                n //= r
        height[p] = best + 1
    return height


def level_table(height, top, bound):
    rows = []
    for j in range(1, top + 1):
        limit = bound >> (top - j)
        members = [p for p, h in height.items() if p <= limit and h >= j]
        rows.append((j, limit, len(members), min(members) if members else 0))
    return rows


def main():
    limit = int(sys.argv[1])
    height = heights_up_to(limit)
    for spec in sys.argv[2:]:
        top, bound = (int(x) for x in spec.split(":"))
        assert bound <= limit
        for j, y, count, least in level_table(height, top, bound):
            print(f"case H={top} B={bound} level j={j} Y={y} count={count} min={least}")


main()
