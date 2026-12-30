import sys

from check_cover import prime_flags


def covers_exist(limit, budget):
    flags = prime_flags(limit)
    primes = [p for p in range(2, limit + 1) if flags[p]]
    full = ((1 << (limit + 1)) - 1) & ~3
    cover_of = {}
    for a in range(0, limit - 1):
        mask = 0
        for p in primes:
            if a + p > limit:
                break
            mask |= 1 << (a + p)
        cover_of[a] = mask
    nodes = 0

    def search(uncovered, left):
        nonlocal nodes
        nodes += 1
        if uncovered == 0:
            return True
        if left == 0:
            return False
        n = (uncovered & -uncovered).bit_length() - 1
        for p in primes:
            if p > n:
                break
            if search(uncovered & ~cover_of[n - p], left - 1):
                return True
        return False

    return search(full, budget), nodes


def main():
    published = {1: 3, 2: 8, 3: 14, 4: 26, 5: 39, 6: 94, 7: 118, 8: 149, 9: 179, 10: 302}
    top = int(sys.argv[1]) if len(sys.argv) > 1 else 6
    for k in range(1, top + 1):
        m = published[k]
        at_m, nodes_m = covers_exist(m, k)
        above, nodes_above = covers_exist(m + 1, k)
        print(f"k={k} cover_at_M={at_m} ({nodes_m} nodes) cover_at_M+1={above} ({nodes_above} nodes)")


if __name__ == "__main__":
    main()
