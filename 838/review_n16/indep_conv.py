import sys
from itertools import combinations

def parse(line):
    L = len(line)
    n = 3
    while n * (n - 1) * (n - 2) // 6 < L:
        n += 1
    chi = {}
    it = iter(line)
    for a in range(n):
        for b in range(a + 1, n):
            for c in range(b + 1, n):
                v = 1 if next(it) == '1' else -1
                for (x, y, z), sg in (((a, b, c), 1), ((b, c, a), 1), ((c, a, b), 1), ((b, a, c), -1), ((a, c, b), -1), ((c, b, a), -1)):
                    chi[(x, y, z)] = v * sg
    return n, chi

def counts(n, chi):
    def inside(d, a, b, c):
        s = chi[(a, b, c)]
        return chi[(a, b, d)] == s and chi[(b, c, d)] == s and chi[(c, a, d)] == s
    def extend_ok(S, e):
        for a, b, c in combinations(S, 3):
            if inside(e, a, b, c):
                return False
        for a, b in combinations(S, 2):
            for d in S:
                if d != a and d != b and inside(d, a, b, e):
                    return False
        return True
    by_size = [0] * (n + 1)
    stack = [()]
    while stack:
        S = stack.pop()
        by_size[len(S)] += 1
        start = S[-1] + 1 if S else 0
        for e in range(start, n):
            if extend_ok(S, e):
                stack.append(S + (e,))
    return by_size

for line in open(sys.argv[1]):
    line = line.strip()
    if not line:
        continue
    n, chi = parse(line)
    c = counts(n, chi)
    print(n, sum(c), c)
