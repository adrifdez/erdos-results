import sys
from fractions import Fraction
from itertools import combinations
from math import lcm


def largest_prime_factor(x):
    best, d = 1, 2
    while d * d <= x:
        while x % d == 0:
            best, x = d, x // d
        d += 1
    return max(best, x) if x > 1 else best


def prime_power_in_lcm(p, n):
    q = 1
    while q * p <= n:
        q *= p
    return q


class FreeChecker:
    def __init__(self, n, members):
        self.n = n
        self.members = sorted(set(members), reverse=True)
        self.big = lcm(*range(1, n + 1))
        self.large_primes = sorted({largest_prime_factor(b) for b in range(2, n + 1) if largest_prime_factor(b) >= 11}, reverse=True)
        self.modulus = {p: prime_power_in_lcm(p, n) for p in self.large_primes}
        self.top = 1
        for p in self.large_primes:
            self.top *= self.modulus[p]
        self.unit = self.big // self.top

    def scaled(self, b):
        return self.big // b

    def subsets_by_residue(self, group, p):
        q = self.modulus[p]
        table = {}
        for size in range(len(group) + 1):
            for chosen in combinations(group, size):
                value = sum(self.scaled(b) for b in chosen)
                table.setdefault(value % q, []).append((value, chosen))
        return table

    def relation_for(self, a, smooth, reach):
        candidates = [b for b in self.members if b > a]
        groups = {p: [b for b in candidates if largest_prime_factor(b) == p] for p in self.large_primes}
        smooth_total = sum(self.unit // b for b in smooth)
        remaining = {}
        running = smooth_total * self.top
        for p in reversed(self.large_primes):
            running += sum(self.scaled(b) for b in groups[p])
            remaining[p] = running
        states = {self.scaled(a): ()}
        for index, p in enumerate(self.large_primes):
            later = remaining[self.large_primes[index + 1]] if index + 1 < len(self.large_primes) else smooth_total * self.top
            table = self.subsets_by_residue(groups[p], p)
            q = self.modulus[p]
            next_states = {}
            for r, path in states.items():
                for value, chosen in table.get(r % q, ()):
                    rest = r - value
                    if 0 <= rest <= later and rest not in next_states:
                        next_states[rest] = path + chosen
            states = next_states
            if not states:
                return None
        table = reach.to_bytes((smooth_total >> 3) + 1, "little")
        for r, path in states.items():
            s = r // self.top
            if r % self.top == 0 and s <= smooth_total and (table[s >> 3] >> (s & 7)) & 1:
                return a, path, self.rebuild(smooth, s)
        return None

    def rebuild(self, smooth, target):
        prefix = [1]
        for b in smooth:
            prefix.append(prefix[-1] | (prefix[-1] << (self.unit // b)))
        chosen = []
        for i in range(len(smooth), 0, -1):
            if (prefix[i - 1] >> target) & 1:
                continue
            chosen.append(smooth[i - 1])
            target -= self.unit // smooth[i - 1]
        assert target == 0
        return tuple(chosen)


def main():
    n = int(sys.argv[1])
    with open(sys.argv[2]) as handle:
        members = [int(x) for x in handle.read().replace(",", " ").split()]
    if any(x < 1 or x > n for x in members):
        print("element outside 1..N")
        sys.exit(2)
    checker = FreeChecker(n, members)
    smooth, reach = [], 1
    for a in sorted(set(members), reverse=True):
        found = checker.relation_for(a, smooth, reach)
        if largest_prime_factor(a) < 11 and a > 1:
            smooth.append(a)
            reach |= reach << (checker.unit // a)
        if found:
            a, upper, lower = found
            relation = sorted({a, *upper, *lower})
            assert sum(Fraction(1, b) for b in relation if b != a) == Fraction(1, a)
            print(f"FREE N={n} size {len(set(members))} verdict NOT_FREE relation {relation}")
            sys.exit(1)
    print(f"FREE N={n} size {len(set(members))} verdict FREE")


if __name__ == "__main__":
    main()
