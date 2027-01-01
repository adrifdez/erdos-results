import re
import sys
from fractions import Fraction
from math import gcd


def lcm_upto(n_value):
    result = 1
    for m in range(2, n_value + 1):
        result = result * m // gcd(result, m)
    return result


def read_table(path):
    claims = {}
    for line in open(path):
        match = re.match(r"\|\s*(\d+)\s*\|\s*(\d+)/(\d+)\s*\|\s*S\s*([<>])\s*1\s*\|", line)
        if match:
            numerator, denominator = int(match.group(2)), int(match.group(3))
            if gcd(numerator, denominator) != 1:
                print(f"N={match.group(1)}: claimed fraction not in lowest terms")
            claims[int(match.group(1))] = (Fraction(numerator, denominator), match.group(4))
    return claims


def read_value_list(path):
    values = {}
    for line in open(path):
        fields = line.split()
        if len(fields) == 2:
            values[int(fields[0])] = Fraction(fields[1])
    return values


def read_witnesses(path):
    witnesses = {}
    for line in open(path):
        fields = line.split()
        if fields:
            if int(fields[0]) in witnesses:
                raise SystemExit(f"duplicate witness line for N={fields[0]}")
            witnesses[int(fields[0])] = [int(x) for x in fields[1:]]
    return witnesses


def main():
    claims = read_table(sys.argv[1])
    witnesses = read_witnesses(sys.argv[2])
    earlier = read_value_list(sys.argv[3]) if len(sys.argv) > 3 else {}
    failures = 0
    print(f"claims rows: {sorted(claims)}")
    print(f"witness rows: {sorted(witnesses)}")
    if sorted(claims) != sorted(witnesses):
        print("MISMATCH between claim rows and witness rows")
        failures += 1
    for n_value in sorted(claims):
        value, side = claims[n_value]
        elements = witnesses.get(n_value, [])
        problems = []
        if len(set(elements)) != len(elements):
            problems.append("repeated element")
        if any(x < 1 or x > n_value for x in elements):
            problems.append("element outside [1, N]")
        total = sum((Fraction(1, x) for x in elements), Fraction(0))
        gap = abs(1 - total)
        if gap != value:
            problems.append(f"|1-S| = {gap} differs from claim")
        if total == 1:
            problems.append("S equals 1, value zero")
        actual_side = "<" if total < 1 else ">"
        if actual_side != side:
            problems.append(f"side S{actual_side}1 differs from claimed S{side}1")
        scale = lcm_upto(n_value)
        excess = sum(scale // x for x in elements) - scale
        scaled_claim = value * scale
        if scaled_claim.denominator != 1:
            problems.append("claim*L not an integer")
        elif abs(excess) != scaled_claim.numerator:
            problems.append("integer check |sum L/n - L| differs from claim*L")
        if value.denominator != (scale // gcd(abs(excess), scale)):
            problems.append("claimed denominator is not L/gcd(D, L)")
        largest = max(elements) if elements else 0
        status = "OK" if not problems else "FAIL: " + "; ".join(problems)
        failures += bool(problems)
        print(f"N={n_value} size={len(elements)} max={largest} side=S{actual_side}1 D={excess} {status}")
    combined = dict(earlier)
    for n_value, (value, _) in claims.items():
        if n_value in combined and combined[n_value] != value:
            print(f"CONFLICT N={n_value}: earlier list differs from new claim")
            failures += 1
        combined[n_value] = value
    ordered = sorted(combined)
    for previous, current in zip(ordered, ordered[1:]):
        if current != previous + 1:
            continue
        if combined[current] > combined[previous]:
            print(f"INCREASE at N={current}")
            failures += 1
        elif combined[current] < combined[previous] and current in claims:
            print(f"drop at N={current}: factor {float(combined[previous] / combined[current]):.4f}")
        elif current in claims:
            print(f"equal at N={current} (same value as N={previous})")
    for n_value in sorted(claims):
        largest = max(witnesses[n_value])
        if largest in combined:
            relation = "equal" if combined[largest] == claims[n_value][0] else "DIFFERENT"
            if relation != "equal":
                failures += 1
            print(f"N={n_value}: witness lies in [1,{largest}], claimed delta({largest}) vs delta({n_value}): {relation}")
        if combined.get(n_value - 1) is not None and combined[n_value - 1] > claims[n_value][0] and largest != n_value:
            print(f"N={n_value}: value drops but witness does not use N: INCONSISTENT")
            failures += 1
    print("ALL CHECKS OK" if failures == 0 else f"FAILURES {failures}")


main()
