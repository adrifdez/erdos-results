import itertools
import sys

TXENA_WITNESS = [
    (-3478744, 2533255), (-1212915, 1281779), (-601273, 1095073),
    (-241475, 992384), (377101, 365066), (425445, -37246),
    (441310, -1576091), (630663, -2285987), (759543, -2902937),
    (890313, -3756417), (1624407, 135735), (1636562, 130661),
    (1764410, 510765), (2175080, 1164093), (3722393, 2980070),
]


def orientation(p, q, r):
    d = (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
    if d == 0:
        raise ValueError("collinear triple")
    return d > 0


def sign_table(points):
    n = len(points)
    return {(a, b, c): orientation(points[a], points[b], points[c]) for a, b, c in itertools.permutations(range(n), 3)}


def canonical_bits(n, positive):
    best = None
    for hub in range(n):
        others = [v for v in range(n) if v != hub]
        after = {a: sum(1 for v in others if v != a and positive[(hub, a, v)]) for a in others}
        if sorted(after.values()) != list(range(n - 1)):
            continue
        for mirrored in (False, True):
            label = [hub] + [None] * (n - 1)
            for a in others:
                label[1 + after[a] if mirrored else n - 1 - after[a]] = a
            bits = "".join(
                "1" if positive[(label[a], label[b], label[c])] != mirrored else "0"
                for a, b, c in itertools.combinations(range(n), 3)
            )
            if best is None or bits < best:
                best = bits
    return best


def convex_counts(points):
    n = len(points)
    positive = sign_table(points)

    def convex4(a, b, c, d):
        s = [1 if positive[t] else -1 for t in ((b, c, d), (a, c, d), (a, b, d), (a, b, c))]
        return s[0] - s[1] + s[2] - s[3] == 0

    counts = [0] * (n + 1)
    for k in range(n + 1):
        for subset in itertools.combinations(range(n), k):
            if k < 4 or all(convex4(*q) for q in itertools.combinations(subset, 4)):
                counts[k] += 1
        if k >= 4 and counts[k] == 0:
            break
    return counts


if __name__ == "__main__":
    points = TXENA_WITNESS
    counts = convex_counts(points)
    print("counts", counts[: max(i for i, c in enumerate(counts) if c) + 1], "total", sum(counts))
    print(canonical_bits(len(points), sign_table(points)))
