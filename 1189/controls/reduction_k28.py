import json
import sys
from itertools import combinations
from math import comb, gcd

K = 28
Y_MAX = 83


def lcm_of(values):
    result = 1
    for value in values:
        result = result * value // gcd(result, value)
    return result


def prime_factors(n):
    factors = {}
    p = 2
    while p * p <= n:
        while n % p == 0:
            factors[p] = factors.get(p, 0) + 1
            n //= p
        p += 1
    if n > 1:
        factors[n] = factors.get(n, 0) + 1
    return factors


def lemma1_violation(moduli):
    for p, e in prime_factors(lcm_of(moduli)).items():
        top = p**e
        top_multiples = [n for n in moduli if n % top == 0]
        if len(top_multiples) < p:
            return p, e, top_multiples
    return None


def reduce_to_w(y):
    current = set(range(2, y + 1))
    while True:
        violation = lemma1_violation(sorted(current))
        if violation is None:
            return sorted(current)
        current -= set(violation[2])


def covers(system):
    period = lcm_of(m for m, _ in system)
    hit = bytearray(period)
    for m, a in system:
        start = a % m
        hit[start::m] = b"\x01" * len(range(start, period, m))
    return hit.count(0) == 0, period


def parse_coverings(path):
    systems = []
    with open(path) as handle:
        for line in handle:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            pairs = [token.split(":") for token in line.split()]
            systems.append([(int(m), int(a)) for m, a in pairs])
    return systems


def mask_of(moduli):
    mask = 0
    for n in moduli:
        mask |= 1 << n
    return mask


def load_reducing_subsets(ledger_path):
    systems = []
    with open(ledger_path) as handle:
        for line in handle:
            record = json.loads(line)
            if record["verdict"] != "COVERS" or len(record["moduli"]) != K - 1:
                continue
            residues = record["residues"]
            systems.append([(m, residues[str(m)]) for m in record["moduli"]])
    return systems


def surviving_candidates(y, w, covering_masks):
    others = [n for n in w if n != y]
    survivors = []
    lemma1_count = 0
    containment_count = 0
    for rest in combinations(others, K - 1):
        candidate = sorted(rest + (y,))
        if lemma1_violation(candidate) is not None:
            lemma1_count += 1
            continue
        candidate_mask = mask_of(candidate)
        if any(c & ~candidate_mask == 0 and c != candidate_mask for c in covering_masks):
            containment_count += 1
            continue
        survivors.append(candidate)
    return survivors, lemma1_count, containment_count


def checked_masks(systems, label):
    masks = []
    for index, system in enumerate(systems):
        ok, period = covers(system)
        moduli = [m for m, _ in system]
        if not ok or len(set(moduli)) != len(moduli) or min(moduli) < 2:
            print(f"FAIL {label} system {index} period {period} does not cover")
            sys.exit(1)
        masks.append(mask_of(moduli))
    print(f"{label}: {len(systems)} systems verified as coverings, max period {max(lcm_of(m for m, _ in s) for s in systems)}")
    return masks


def run_reduction(label, covering_masks):
    print(f"== reduction with {label}")
    total = lemma1_total = containment_total = 0
    survivors_by_y = {}
    for y in range(2, Y_MAX + 1):
        w = reduce_to_w(y)
        if y not in w or len(w) < K:
            continue
        expected = comb(len(w) - 1, K - 1)
        survivors, lemma1_count, containment_count = surviving_candidates(y, w, covering_masks)
        assert expected == lemma1_count + containment_count + len(survivors)
        total += expected
        lemma1_total += lemma1_count
        containment_total += containment_count
        survivors_by_y[y] = survivors
        print(f"y={y} |W|={len(w)} candidates={expected} lemma1={lemma1_count} containment={containment_count} survivors={len(survivors)}")
    print(f"total candidates={total} lemma1={lemma1_total} containment={containment_total}")
    return survivors_by_y


def main():
    coverings_path, ledger_path, candidates_path = sys.argv[1:4]
    for y in range(2, Y_MAX + 1):
        w = reduce_to_w(y)
        print(f"W({y}) size={len(w)} contains_y={y in w}")
    w80 = reduce_to_w(80)
    divisors_5040 = [d for d in range(2, 81) if 5040 % d == 0]
    print(f"W(80) == divisors of 5040 in [2,80]: {w80 == divisors_5040}")
    print(f"W(80) = {w80}")
    for y in (81, 82, 83):
        print(f"{y} in W({y}): {y in reduce_to_w(y)}")

    beltran_masks = checked_masks(parse_coverings(coverings_path), "beltran coverings")
    ours_masks = checked_masks(load_reducing_subsets(ledger_path), "program-1 covering 27-subsets")

    survivors_beltran = run_reduction("beltran coverings only", beltran_masks)
    below_80 = sum(len(v) for y, v in survivors_beltran.items() if y < 80)
    print(f"survivors with y < 80: {below_80}")

    expected_candidates = {}
    with open(candidates_path) as handle:
        for line in handle:
            parts = line.split()
            if len(parts) >= 2 and not line.startswith("#"):
                expected_candidates[parts[0]] = sorted(int(x) for x in parts[1:])
    found = sorted(tuple(s) for s in survivors_beltran.get(80, []))
    wanted = sorted(tuple(s) for s in expected_candidates.values())
    print(f"y=80 survivors equal the 10 named candidates: {found == wanted} ({len(found)} vs {len(wanted)})")
    for s in found:
        print("  W(80) minus", sorted(set(w80) - set(s)))

    survivors_all = run_reduction("beltran coverings plus program-1 27-subsets", beltran_masks + ours_masks)
    for s in survivors_all.get(80, []):
        print("  left after both:", sorted(set(w80) - set(s)))


main()
