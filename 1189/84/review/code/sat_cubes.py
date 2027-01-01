import argparse
import math
import os
import sys


def factorize(n):
    f = {}
    p = 2
    while p * p <= n:
        while n % p == 0:
            f[p] = f.get(p, 0) + 1
            n //= p
        p += 1
    if n > 1:
        f[n] = f.get(n, 0) + 1
    return f


def vp(n, p):
    e = 0
    while n % p == 0:
        n //= p
        e += 1
    return e


class Encoder:
    def __init__(self, moduli):
        self.moduli = sorted(moduli)
        self.L = math.lcm(*self.moduli)
        self.factors = factorize(self.L)
        self.var = {}
        self.nvars = 0
        for m in self.moduli:
            for a in range(m):
                self.nvars += 1
                self.var[(m, a)] = self.nvars
        self.clauses = []

    def base(self, rgs_primes, break_mode=0):
        for m in self.moduli:
            self.clauses.append([self.var[(m, a)] for a in range(m)])
            for a in range(m):
                for b in range(a + 1, m):
                    self.clauses.append([-self.var[(m, a)], -self.var[(m, b)]])
        for n in range(self.L):
            if break_mode == 3 and n % 7 == 6:
                continue
            if break_mode == 5 and n % 5 == 4:
                continue
            self.clauses.append([self.var[(m, n % m)] for m in self.moduli])
        for p in rgs_primes:
            if self.factors.get(p) != 1:
                raise SystemExit(f"prime {p} does not divide L exactly once")
            seq = [m for m in self.moduli if m % p == 0]
            for i, m in enumerate(seq):
                for a in range(m):
                    v = a % p
                    if v == 0:
                        continue
                    window = seq[i - 1:i] if (break_mode == 2 and i > 0) else seq[:i]
                    target = v - 2 if break_mode == 4 else v - 1
                    earlier = [self.var[(mj, b)] for mj in window for b in range(mj) if b % p >= v - 1] if break_mode == 2 else [self.var[(mj, b)] for mj in window for b in range(mj) if b % p == target]
                    self.clauses.append([-self.var[(m, a)]] + earlier)

    def write(self, path, extra_units):
        with open(path, "w") as fh:
            fh.write(f"p cnf {self.nvars} {len(self.clauses) + len(extra_units)}\n")
            for c in self.clauses:
                fh.write(" ".join(map(str, c)) + " 0\n")
            for lit in extra_units:
                fh.write(f"{lit} 0\n")


def tree_cubes(moduli, L, cube_moduli, break_mode=0):
    factors = factorize(L)
    trees = sorted(p for p, e in factors.items() if e >= 2)
    cubes = []

    def in_subtree(node, depth, value, p):
        d, w = node
        return d >= depth and w % (p ** depth) == value

    def candidates(p, e, target_depth, assigned_nodes):
        frontier = [0]
        for t in range(target_depth):
            nxt = []
            for v in frontier:
                untouched_taken = False
                for j in range(p):
                    child = v + j * p ** t
                    touched = any(in_subtree(nd, t + 1, child, p) for nd in assigned_nodes)
                    if touched or not untouched_taken:
                        nxt.append(child)
                        if not touched:
                            untouched_taken = True
                    if break_mode == 1 and j == 0:
                        break
            frontier = nxt
        return frontier

    def rec(i, assigned, choice):
        if i == len(cube_moduli):
            cubes.append(list(choice))
            return
        m = cube_moduli[i]
        per_tree = []
        for p in trees:
            e = factors[p]
            d = min(vp(m, p), e)
            per_tree.append([(p, d, v) for v in candidates(p, e, d, assigned[p])])

        def combos(k, acc):
            if k == len(per_tree):
                yield list(acc)
                return
            for item in per_tree[k]:
                acc.append(item)
                yield from combos(k + 1, acc)
                acc.pop()

        for combo in combos(0, []):
            for p, d, v in combo:
                assigned[p].append((d, v))
            choice.append((m, combo))
            rec(i + 1, assigned, choice)
            choice.pop()
            for p, d, v in combo:
                assigned[p].pop()

    rec(0, {p: [] for p in trees}, [])
    return cubes


def cube_units(enc, cube):
    units = []
    for m, combo in cube:
        for a in range(m):
            ok = all(a % (p ** d) == v % (p ** d) for p, d, v in combo)
            if not ok:
                units.append(-enc.var[(m, a)])
    return units


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("moduli")
    ap.add_argument("outdir")
    ap.add_argument("--rgs", default="5,7")
    ap.add_argument("--cube", default="")
    ap.add_argument("--extra-units", default="")
    args = ap.parse_args()
    moduli = [int(x) for x in args.moduli.replace(",", " ").split()]
    rgs = [int(x) for x in args.rgs.split(",") if x]
    cube_moduli = [int(x) for x in args.cube.split(",") if x]
    for m in cube_moduli:
        if m not in moduli:
            raise SystemExit(f"cube modulus {m} not in set")
    enc = Encoder(moduli)
    enc.base(rgs)
    extra = []
    for tok in args.extra_units.split():
        m, a = tok.split(":")
        extra.append(enc.var[(int(m), int(a))])
    os.makedirs(args.outdir, exist_ok=True)
    cubes = tree_cubes(enc.moduli, enc.L, cube_moduli) if cube_moduli else [[]]
    with open(os.path.join(args.outdir, "cubes.txt"), "w") as fh:
        for idx, cube in enumerate(cubes):
            desc = " ".join(f"{m}:" + "/".join(f"{v}mod{p}^{d}" for p, d, v in combo) for m, combo in cube)
            fh.write(f"{idx} {desc}\n")
            enc.write(os.path.join(args.outdir, f"cube{idx}.cnf"), cube_units(enc, cube) + extra)
    print(f"L={enc.L} vars={enc.nvars} clauses={len(enc.clauses)} cubes={len(cubes)}", file=sys.stderr)


if __name__ == "__main__":
    main()
