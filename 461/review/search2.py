import sys

from witness_check import crt, least_exponent_reaching, literal_f, primes_below

sys.setrecursionlimit(10000)


def level_vector(p, cap, residue, t):
    levels = []
    for j in range(t):
        value = residue + j
        level = 0
        while level < cap and value % p == 0:
            value //= p
            level += 1
        levels.append(level)
    return tuple(levels)


def options_for_prime(p, t):
    cap = least_exponent_reaching(p, t)
    modulus = p ** cap
    seen = {}
    for residue in range(modulus):
        vector = level_vector(p, cap, residue, t)
        if vector not in seen:
            seen[vector] = residue
    return modulus, [(vector, residue) for vector, residue in seen.items()]


def refine(partition, vector):
    mapping = {}
    refined = []
    for class_id, level in zip(partition, vector):
        key = (class_id, level)
        if key not in mapping:
            mapping[key] = len(mapping)
        refined.append(mapping[key])
    return tuple(refined), len(mapping)


class Search:
    def __init__(self, t, bound):
        self.t = t
        self.bound = bound
        self.primes = primes_below(t)
        self.options = {}
        self.moduli = {}
        for p in self.primes:
            modulus, options = options_for_prime(p, t)
            self.moduli[p] = modulus
            self.options[p] = options
        self.nodes = 0
        self.witness = None

    def run(self):
        start = tuple([0] * self.t)
        self.explore(start, 1, tuple(self.primes), {})
        return self.witness

    def explore(self, partition, class_count, pending, chosen):
        self.nodes += 1
        if class_count > self.bound:
            return False
        chosen = dict(chosen)
        still_pending = []
        for p in pending:
            free_choice = None
            for vector, residue in self.options[p]:
                _, count = refine(partition, vector)
                if count == class_count:
                    free_choice = residue
                    break
            if free_choice is None:
                still_pending.append(p)
            else:
                chosen[p] = free_choice
        if not still_pending:
            self.witness = chosen
            return True
        p = still_pending[0]
        rest = tuple(still_pending[1:])
        for vector, residue in self.options[p]:
            refined, count = refine(partition, vector)
            if count > self.bound:
                continue
            chosen[p] = residue
            if self.explore(refined, count, rest, chosen):
                return True
        return False


def main():
    t = int(sys.argv[1])
    bound = int(sys.argv[2])
    search = Search(t, bound)
    witness = search.run()
    if witness is None:
        print(f"S2 NONE t={t} b={bound} nodes={search.nodes}")
        return
    primes = search.primes
    residues = [(witness[p] - 1) % search.moduli[p] for p in primes]
    moduli = [search.moduli[p] for p in primes]
    n, _ = crt(residues, moduli) if primes else (0, 1)
    value = literal_f(n, t)
    print(f"S2 FOUND t={t} b={bound} literal_f={value} ok={value <= bound} nodes={search.nodes} n={n}")


if __name__ == "__main__":
    main()
