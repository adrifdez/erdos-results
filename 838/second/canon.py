import sys
from itertools import combinations
from math import comb


def size_from_length(length):
    m = 3
    while comb(m, 3) < length:
        m += 1
    if comb(m, 3) != length:
        raise ValueError(f"length {length} is not C(m,3)")
    return m


def decode(bits):
    m = size_from_length(len(bits))
    chi = [[[0] * m for _ in range(m)] for _ in range(m)]
    for (i, j, k), bit in zip(combinations(range(m), 3), bits):
        if bit not in "01":
            raise ValueError("orientation strings use only 0 and 1")
        s = 1 if bit == "1" else -1
        chi[i][j][k] = chi[j][k][i] = chi[k][i][j] = s
        chi[j][i][k] = chi[i][k][j] = chi[k][j][i] = -s
    return m, chi


def interior_points(m, chi):
    inside = set()
    for a, b, c, d in combinations(range(m), 4):
        lam = (chi[b][c][d], -chi[a][c][d], chi[a][b][d], -chi[a][b][c])
        plus = sum(1 for v in lam if v > 0)
        if plus in (0, 4):
            raise ValueError("cyclic 4-set: not an abstract order type")
        if plus == 2:
            continue
        odd = -1 if plus == 3 else 1
        inside.add((a, b, c, d)[lam.index(odd)])
    return inside


def relabelled_string(m, chi, p, sign):
    others = [q for q in range(m) if q != p]
    rank = {q: sum(1 for t in others if t != q and sign * chi[p][t][q] > 0) for q in others}
    if sorted(rank.values()) != list(range(m - 1)):
        raise ValueError("order around an extreme point is not total")
    order = [p] + sorted(others, key=rank.__getitem__)
    return "".join(
        "1" if sign * chi[order[i]][order[j]][order[k]] > 0 else "0" for i, j, k in combinations(range(m), 3)
    )


def canonical(bits):
    m, chi = decode(bits)
    inside = interior_points(m, chi)
    extreme = [p for p in range(m) if p not in inside]
    if not extreme:
        raise ValueError("no extreme point")
    return min(relabelled_string(m, chi, p, sign) for p in extreme for sign in (1, -1))


def main():
    sources = sys.argv[1:] or ["-"]
    results = set()
    count = 0
    for source in sources:
        handle = sys.stdin if source == "-" else open(source)
        for line in handle:
            line = line.strip()
            if not line:
                continue
            results.add(canonical(line))
            count += 1
    for item in sorted(results):
        print(item)
    print(f"{count} input lines, {len(results)} classes", file=sys.stderr)


if __name__ == "__main__":
    main()
