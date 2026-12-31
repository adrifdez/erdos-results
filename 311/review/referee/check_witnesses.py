import re
import sys
from fractions import Fraction


def parse_claims(path):
    claims = {}
    for line in open(path):
        match = re.match(r"\|\s*(\d+)\s*\|\s*(\d+)/(\d+)\s*\|\s*S\s*([<>])\s*1\s*\|", line)
        if match:
            n_value = int(match.group(1))
            claims[n_value] = (Fraction(int(match.group(2)), int(match.group(3))), match.group(4))
    return claims


def parse_witnesses(path):
    witnesses = {}
    for line in open(path):
        fields = line.split()
        if fields:
            witnesses[int(fields[0])] = [int(x) for x in fields[1:]]
    return witnesses


def check_one(n_value, elements, claimed_value, claimed_side):
    problems = []
    if len(set(elements)) != len(elements):
        problems.append("repeated elements")
    if any(x < 1 or x > n_value for x in elements):
        problems.append("element outside [1, N]")
    total = sum(Fraction(1, x) for x in elements)
    gap = abs(1 - total)
    if gap != claimed_value:
        problems.append(f"gap {gap} differs from claim {claimed_value}")
    side = "<" if total < 1 else ">"
    if total != 1 and side != claimed_side:
        problems.append(f"side S {side} 1 differs from claim S {claimed_side} 1")
    return problems, gap, side, len(elements)


def main():
    claims = parse_claims(sys.argv[1])
    witnesses = parse_witnesses(sys.argv[2])
    all_ok = True
    for n_value in sorted(set(claims) | set(witnesses)):
        if n_value not in claims or n_value not in witnesses:
            print(f"N={n_value}: missing claim or witness")
            all_ok = False
            continue
        claimed_value, claimed_side = claims[n_value]
        problems, gap, side, size = check_one(n_value, witnesses[n_value], claimed_value, claimed_side)
        status = "OK" if not problems else "FAIL: " + "; ".join(problems)
        print(f"N={n_value} size={size} side=S{side}1 gap={gap} {status}")
        all_ok = all_ok and not problems
    print("ALL WITNESSES OK" if all_ok else "SOME WITNESS FAILED")


main()
