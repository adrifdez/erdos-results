import sys
import time
from collections import defaultdict
from fractions import Fraction
from math import lcm


def primes_upto(n):
    sieve = [True] * (n + 1)
    sieve[0:2] = [False, False][: n + 1]
    for i in range(2, int(n ** 0.5) + 1):
        if sieve[i]:
            sieve[i * i:: i] = [False] * len(sieve[i * i:: i])
    return [i for i in range(n + 1) if sieve[i]]


def largest_prime_factor(x, primes):
    best = 1
    for p in primes:
        if p > x:
            break
        if x % p == 0:
            best = p
    return best


class Checker:
    def __init__(self, n):
        self.n = n
        self.primes = primes_upto(n)
        self.big_l = lcm(*range(1, n + 1))
        self.gpf = {x: largest_prime_factor(x, self.primes) for x in range(1, n + 1)}
        self.top_power = {}
        for p in self.primes:
            q = p
            while q * p <= n:
                q *= p
            self.top_power[p] = q
        self.states_seen = 0

    def relation_with_min(self, a, members):
        big_l = self.big_l
        above = [x for x in members if x > a]
        layers = []
        for p in sorted(self.primes, reverse=True):
            layers.append((p, [x for x in above if self.gpf[x] == p]))
        tail = [sum(big_l // x for x in grp) for _, grp in layers]
        rest_after = [0] * (len(layers) + 1)
        for g in range(len(layers) - 1, -1, -1):
            rest_after[g] = rest_after[g + 1] + tail[g]
        start = big_l // a
        if start > rest_after[0]:
            return None
        frontier = {start: None}
        history = []
        for g, (p, grp) in enumerate(layers):
            modulus = self.top_power[p]
            by_residue = defaultdict(list)
            for mask in range(1 << len(grp)):
                s = sum(big_l // grp[i] for i in range(len(grp)) if mask >> i & 1)
                by_residue[s % modulus].append((s, mask))
            nxt = {}
            limit = rest_after[g + 1]
            for r in frontier:
                for s, mask in by_residue.get(r % modulus, ()):
                    r2 = r - s
                    if 0 <= r2 <= limit and r2 not in nxt:
                        nxt[r2] = (r, mask)
            self.states_seen += len(nxt)
            history.append((grp, nxt))
            frontier = nxt
            if not frontier:
                return None
        if 0 not in frontier:
            return None
        rel = []
        r = 0
        for grp, table in reversed(history):
            prev, mask = table[r]
            rel += [grp[i] for i in range(len(grp)) if mask >> i & 1]
            r = prev
        assert r == start
        rel.sort()
        assert Fraction(1, a) == sum(Fraction(1, b) for b in rel) and len(rel) >= 2
        return rel

    def first_relation(self, members):
        for a in sorted(members):
            rel = self.relation_with_min(a, members)
            if rel is not None:
                return a, rel
        return None


def main():
    n = int(sys.argv[1])
    checker = Checker(n)
    for idx, line in enumerate(open(sys.argv[2])):
        members = sorted({int(t) for t in line.split()})
        if not members:
            continue
        assert all(1 <= x <= n for x in members)
        t0 = time.time()
        checker.states_seen = 0
        found = checker.first_relation(members)
        verdict = 'FREE' if found is None else 'NOTFREE'
        extra = '' if found is None else f" rel {found[0]} = {' '.join(map(str, found[1]))}"
        print(f"SET {idx} size {len(members)} {verdict} states {checker.states_seen} secs {time.time() - t0:.2f}{extra}", flush=True)


if __name__ == '__main__':
    main()
