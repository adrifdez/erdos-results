import bisect
import math
import sys
import time
from fractions import Fraction


def prime_list(limit):
    flags = [True] * (limit + 1)
    flags[0] = flags[1] = False
    for i in range(2, int(limit ** 0.5) + 1):
        if flags[i]:
            for j in range(i * i, limit + 1, i):
                flags[j] = False
    return [i for i in range(2, limit + 1) if flags[i]]


def highest_power(p, n_value):
    power = p
    while power * p <= n_value:
        power *= p
    return power


def layer_residue_set(p, n_value, full_lcm):
    power = highest_power(p, n_value)
    cofactor_mod_p = (full_lcm // power) % p
    reachable = {0}
    for multiplier in range(1, n_value // power + 1):
        contribution = (full_lcm // (power * multiplier)) % p
        assert contribution == cofactor_mod_p * pow(multiplier, -1, p) % p
        reachable = reachable | {(value + contribution) % p for value in reachable}
    return frozenset(reachable)


def combine(primes_in_half, residue_sets, basis, modulus):
    sums = [0]
    for p in primes_in_half:
        sums = [(value + residue * basis[p]) % modulus for value in sums for residue in sorted(residue_sets[p])]
    return sums


def main():
    n_value = int(sys.argv[1])
    claim = Fraction(sys.argv[2])
    window_factor = Fraction(sys.argv[3])
    budget_bits = float(sys.argv[4]) if len(sys.argv) > 4 else 40
    started = time.time()
    primes = prime_list(n_value)
    full_lcm = 1
    for p in primes:
        full_lcm *= highest_power(p, n_value)
    claim_scaled = claim * full_lcm
    assert claim_scaled.denominator == 1
    claim_scaled = claim_scaled.numerator
    window = int(window_factor * claim_scaled)
    residue_sets = {}
    for p in primes:
        reachable = layer_residue_set(p, n_value, full_lcm)
        if len(reachable) < p:
            residue_sets[p] = reachable
    ranking = sys.argv[5] if len(sys.argv) > 5 else "ratio"
    if ranking == "perbit":
        ranked = sorted(residue_sets, key=lambda p: (-math.log2(p / len(residue_sets[p])) / math.log2(len(residue_sets[p])), p))
    else:
        ranked = sorted(residue_sets, key=lambda p: (-(p / len(residue_sets[p])), p))
    chosen, used_bits, modulus = [], 0.0, 1
    for p in ranked:
        bits = math.log2(len(residue_sets[p]))
        if used_bits + bits <= budget_bits or modulus <= 4 * window:
            chosen.append(p)
            used_bits += bits
            modulus *= p
    remaining = [p for p in ranked if p not in chosen]
    bits_cap = float(sys.argv[6]) if len(sys.argv) > 6 else 46
    while remaining and used_bits + math.log2(2 * window) - math.log2(modulus) > 22 and used_bits + math.log2(len(residue_sets[remaining[0]])) <= bits_cap:
        p = remaining.pop(0)
        chosen.append(p)
        used_bits += math.log2(len(residue_sets[p]))
        modulus *= p
    assert modulus > 2 * window
    others = [p for p in residue_sets if p not in chosen]
    basis = {p: (modulus // p) * pow((modulus // p) % p, -1, p) for p in chosen}
    if ranking == "perbit":
        first_half, second_half, first_bits, second_bits = [], [], 0.0, 0.0
        for p in sorted(chosen, key=lambda q: -len(residue_sets[q])):
            if first_bits <= second_bits:
                first_half.append(p)
                first_bits += math.log2(len(residue_sets[p]))
            else:
                second_half.append(p)
                second_bits += math.log2(len(residue_sets[p]))
    else:
        first_half = chosen[0::2]
        second_half = chosen[1::2]
    first_sums = combine(first_half, residue_sets, basis, modulus)
    second_sums = sorted(combine(second_half, residue_sets, basis, modulus))
    print(f"N={n_value} restricted={len(residue_sets)} chosen={len(chosen)} bits={used_bits:.1f} lists={len(first_sums)}x{len(second_sums)}", flush=True)
    survivors = set()
    in_window = 0

    def scan(low, high, first_value):
        nonlocal in_window
        start = bisect.bisect_left(second_sums, low)
        stop = bisect.bisect_right(second_sums, high)
        for index in range(start, stop):
            difference = (first_value + second_sums[index]) % modulus
            if difference > modulus // 2:
                difference -= modulus
            assert abs(difference) <= window
            if difference == 0:
                continue
            in_window += 1
            if all(difference % p in residue_sets[p] for p in others):
                survivors.add(difference)

    for first_value in first_sums:
        center = (-first_value) % modulus
        low, high = center - window, center + window
        if low < 0:
            scan(0, high, first_value)
            scan(low + modulus, modulus - 1, first_value)
        elif high >= modulus:
            scan(low, modulus - 1, first_value)
            scan(0, high - modulus, first_value)
        else:
            scan(low, high, first_value)
    ordered = sorted(survivors, key=lambda value: (abs(value), value))
    print(f"in_window={in_window} survivors={len(ordered)} time={time.time() - started:.1f}s")
    below = [value for value in ordered if abs(value) < claim_scaled]
    at_claim = [value for value in ordered if abs(value) == claim_scaled]
    for value in ordered:
        print(f"SURVIVOR {value}")
    print(f"STAGE1EXACT N={n_value} below_claim={len(below)} at_claim={len(at_claim)} window_factor={window_factor}")


main()
