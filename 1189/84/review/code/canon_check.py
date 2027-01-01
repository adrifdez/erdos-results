import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sat_cubes
import sat_driver


def covers(pairs, L):
    covered = bytearray(L)
    for m, a in pairs:
        for x in range(a % m, L, m):
            covered[x] = 1
    return all(covered)


def crt(m, comps):
    for a in range(m):
        if all(a % q == r % q for q, r in comps):
            return a
    raise ValueError


def components(m, a, factors):
    return {p: a % (p ** min(sat_cubes.vp(m, p), e)) for p, e in factors.items()}


def rebuild(m, comp, factors):
    return crt(m, [(p ** min(sat_cubes.vp(m, p), e), comp[p]) for p, e in factors.items()])


def canonicalize(pairs, cube_moduli):
    L = math.lcm(*[m for m, _ in pairs])
    factors = sat_cubes.factorize(L)
    comp = {m: components(m, a, factors) for m, a in pairs}
    trees = sorted(p for p, e in factors.items() if e >= 2)
    for i, mi in enumerate(cube_moduli):
        for p in trees:
            d = min(sat_cubes.vp(mi, p), factors[p])
            for t in range(d):
                earlier = [(min(sat_cubes.vp(mj, p), factors[p]), comp[mj][p]) for mj in cube_moduli[:i]]
                cur = comp[mi][p] % (p ** (t + 1))
                base = cur % (p ** t)
                children = [base + j * p ** t for j in range(p)]

                def touched(c):
                    return any(dd >= t + 1 and w % (p ** (t + 1)) == c for dd, w in earlier)

                if touched(cur):
                    continue
                first_untouched = next(c for c in children if not touched(c))
                if first_untouched == cur:
                    continue
                for m in comp:
                    dm = min(sat_cubes.vp(m, p), factors[p])
                    if dm < t + 1:
                        continue
                    x = comp[m][p]
                    low = x % (p ** (t + 1))
                    if low == cur:
                        comp[m][p] = x - cur + first_untouched
                    elif low == first_untouched:
                        comp[m][p] = x - first_untouched + cur
    for p, e in factors.items():
        if e != 1:
            continue
        seq = [m for m, _ in sorted(pairs) if m % p == 0]
        order = []
        for m in seq:
            v = comp[m][p]
            if v not in order:
                order.append(v)
        rest = [v for v in range(p) if v not in order]
        pi = {v: k for k, v in enumerate(order + rest)}
        for m in seq:
            comp[m][p] = pi[comp[m][p]]
    return [(m, rebuild(m, comp[m], factors)) for m, _ in pairs], factors


def rgs_ok(pairs, factors, strict_prev=False):
    for p, e in factors.items():
        if e != 1:
            continue
        seq = [(m, a % p) for m, a in sorted(pairs) if m % p == 0]
        for i, (m, v) in enumerate(seq):
            if v == 0:
                continue
            if strict_prev:
                if i == 0 or seq[i - 1][1] < v - 1:
                    return False
            elif not any(w == v - 1 for _, w in seq[:i]):
                return False
    return True


def in_cube(pairs, cubes):
    res = dict(pairs)
    for cube in cubes:
        if all(all(res[m] % (p ** d) == v % (p ** d) for p, d, v in combo) for m, combo in cube):
            return True
    return False


def main():
    k = int(sys.argv[2]) if len(sys.argv) > 2 else 5
    total = ok = 0
    caught_b1 = caught_b2 = 0
    for line in open(sys.argv[1]):
        toks = line.split()
        if not toks:
            continue
        pairs = [(int(t.split(":")[0]), int(t.split(":")[1]) % int(t.split(":")[0])) for t in toks]
        L = math.lcm(*[m for m, _ in pairs])
        if not covers(pairs, L):
            print("input is not a covering:", line.strip())
            continue
        moduli = [m for m, _ in pairs]
        cube_moduli = sat_driver.default_cube_moduli(moduli, k)
        canon, factors = canonicalize(pairs, cube_moduli)
        cubes = sat_cubes.tree_cubes(sorted(moduli), L, cube_moduli) if cube_moduli else [[]]
        cubes_b1 = sat_cubes.tree_cubes(sorted(moduli), L, cube_moduli, break_mode=1) if cube_moduli else [[]]
        good = covers(canon, L) and rgs_ok(canon, factors) and in_cube(canon, cubes)
        total += 1
        ok += good
        if not in_cube(canon, cubes_b1):
            caught_b1 += 1
        if not rgs_ok(canon, factors, strict_prev=True):
            caught_b2 += 1
        print(f"{'OK' if good else 'FAIL'} k={len(pairs)} L={L} cube_moduli={','.join(map(str, cube_moduli))} cubes={len(cubes)} in_break1_cubes={in_cube(canon, cubes_b1)} satisfies_break2_rgs={rgs_ok(canon, factors, strict_prev=True)} canon={' '.join(f'{m}:{a}' for m, a in canon)}")
    print(f"SUMMARY coverings={total} canonical_form_in_cube_and_rgs={ok} not_in_break1_cubes={caught_b1} violates_break2_rgs={caught_b2}")


if __name__ == "__main__":
    main()
