import itertools
import math
import sys
from functools import reduce
from pathlib import Path

DATA = Path(__file__).resolve().parents[2] / "data"


def lcm_all(values):
    return reduce(lambda a, b: a * b // math.gcd(a, b), values, 1)


def parse_system(line):
    pairs = []
    for token in line.split():
        modulus, residue = token.split(":")
        pairs.append((int(modulus), int(residue)))
    return pairs


def read_systems(name):
    lines = (DATA / name).read_text().splitlines()
    return [parse_system(line) for line in lines if line.strip()]


def covers_full_period(system):
    period = lcm_all(m for m, _ in system)
    covered = bytearray(period)
    for modulus, residue in system:
        covered[residue % modulus::modulus] = b"\x01" * len(range(residue % modulus, period, modulus))
    return all(covered), period


def system_problems(system):
    moduli = [m for m, _ in system]
    problems = []
    if len(set(moduli)) != len(moduli):
        problems.append("repeated modulus")
    if any(m <= 1 for m in moduli):
        problems.append("modulus <= 1")
    if any(not (0 <= r < m) for m, r in system):
        problems.append("residue out of range")
    return problems


def prime_power_part(n, p):
    e = 0
    while n % p == 0:
        n //= p
        e += 1
    return e


def primes_of(n):
    result = []
    d = 2
    while d * d <= n:
        if n % d == 0:
            result.append(d)
            while n % d == 0:
                n //= d
        d += 1
    if n > 1:
        result.append(n)
    return result


def lemma1_violations(moduli):
    period = lcm_all(moduli)
    bad = []
    for p in primes_of(period):
        e = prime_power_part(period, p)
        top = [n for n in moduli if n % (p ** e) == 0]
        if len(top) < p:
            bad.append((p, e, top))
    return bad


def reduce_w(y):
    current = set(range(2, y + 1))
    changed = True
    while changed:
        changed = False
        period = lcm_all(current) if current else 1
        for p in primes_of(period):
            e = prime_power_part(period, p)
            top = {n for n in current if n % (p ** e) == 0}
            if len(top) < p:
                current -= top
                changed = True
                break
    return sorted(current)


def main():
    out = []
    w_set = [d for d in range(2, 81) if 5040 % d == 0]
    out.append(f"W = {w_set} size {len(w_set)}")
    ten = {("W-{2,4,6}"): sorted(set(w_set) - {2, 4, 6})}
    for z in (4, 5, 6, 8, 9, 10, 15, 18, 20):
        ten[f"W-{{2,3,{z}}}"] = sorted(set(w_set) - {2, 3, z})
    for name, s in ten.items():
        out.append(f"{name}: size {len(s)} lcm {lcm_all(s)} density {sum(1/m for m in s):.4f}")

    out.append("")
    out.append("Controls:")
    for idx, system in enumerate(read_systems("controls_k26_k27.txt")):
        ok, period = covers_full_period(system)
        out.append(f"control {idx}: k={len(system)} max={max(m for m,_ in system)} period={period} covers={ok} problems={system_problems(system)}")

    out.append("")
    out.append("Claim B witnesses:")
    reached = set()
    for idx, system in enumerate(read_systems("witnesses_27.txt")):
        ok, period = covers_full_period(system)
        moduli = set(m for m, _ in system)
        supersets = [name for name, s in ten.items() if moduli < set(s)]
        for name in supersets:
            reached.add(name)
        out.append(f"witness {idx}: k={len(system)} period={period} covers={ok} problems={system_problems(system)} proper subset of {supersets}")
    out.append(f"sets reached by witnesses: {sorted(reached)}")

    out.append("")
    out.append("W(y) for y <= 83:")
    w_table = {}
    for y in range(2, 84):
        wy = reduce_w(y)
        w_table[y] = wy
        out.append(f"y={y}: |W|={len(wy)} y_in_W={y in wy} W={wy}")

    out.append("")
    out.append("Coverings file:")
    coverings = read_systems("coverings_k28_y80.txt")
    covering_sets = []
    for idx, system in enumerate(coverings):
        ok, period = covers_full_period(system)
        probs = system_problems(system)
        if not ok or probs:
            out.append(f"covering line {idx+1}: BAD covers={ok} problems={probs}")
            continue
        covering_sets.append(frozenset(m for m, _ in system))
    out.append(f"valid coverings: {len(covering_sets)} of {len(coverings)}; distinct moduli sets {len(set(covering_sets))}; sizes {sorted(set(len(c) for c in covering_sets))}")

    out.append("")
    out.append("Enumeration of 28-subsets:")
    survivors_all = {}
    for y in range(2, 84):
        wy = w_table[y]
        if y not in wy or len(wy) < 28:
            out.append(f"y={y}: skipped (y in W: {y in wy}, |W|={len(wy)})")
            continue
        others = [n for n in wy if n != y]
        total = 0
        lemma_killed = 0
        cover_killed = 0
        survivors = []
        for combo in itertools.combinations(others, 27):
            s = set(combo) | {y}
            total += 1
            if lemma1_violations(sorted(s)):
                lemma_killed += 1
                continue
            if any(c < s for c in covering_sets):
                cover_killed += 1
                continue
            survivors.append(sorted(s))
        survivors_all[y] = survivors
        out.append(f"y={y}: |W|={len(wy)} subsets={total} lemma1_killed={lemma_killed} cover_killed={cover_killed} survivors={len(survivors)}")
        for s in survivors:
            missing = sorted(set(w_table[y]) - set(s))
            out.append(f"   survivor missing {missing}")
    names = {tuple(s): name for name, s in ten.items()}
    surv80 = [tuple(s) for s in survivors_all.get(80, [])]
    out.append(f"y=80 survivors match the ten sets: {sorted(surv80) == sorted(names)} ; names: {[names.get(s, '??') for s in surv80]}")
    print("\n".join(out))


if __name__ == "__main__":
    sys.exit(main())
