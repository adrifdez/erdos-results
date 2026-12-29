import sys


def all_nonincreasing(length, values_desc, min_total):
    sequence = []

    def grow(start, total):
        if len(sequence) == length:
            if total >= min_total and total % 2 == 0:
                yield tuple(sequence)
            return
        slots = length - len(sequence)
        for index in range(start, len(values_desc)):
            value = values_desc[index]
            if total + value * slots < min_total:
                return
            sequence.append(value)
            yield from grow(index, total + value)
            sequence.pop()

    yield from grow(0, 0)


def passes(seq, n, k):
    nonzero = [d for d in seq if d]
    m = len(nonzero)
    if m < 3:
        return False
    edges = sum(seq) // 2
    if any(d == 1 or d > m - 1 for d in nonzero):
        return False
    if sum(d * d for d in nonzero) > (m + k) * edges:
        return False
    for position, d in enumerate(nonzero):
        usable = [x for j, x in enumerate(nonzero) if j != position and x >= 2 and d + x <= m + k]
        if len(usable) < d:
            return False
    for r in range(1, m + 1):
        if sum(nonzero[:r]) > r * (r - 1) + sum(min(x, r) for x in nonzero[r:]):
            return False
    return True


def main():
    n, k, min_edges = (int(a) for a in sys.argv[1:4])
    values = [d for d in range(n - 1, -1, -1) if d != 1]
    for seq in all_nonincreasing(n, values, 2 * min_edges):
        if passes(seq, n, k):
            print("-".join(map(str, seq)))


if __name__ == "__main__":
    main()
