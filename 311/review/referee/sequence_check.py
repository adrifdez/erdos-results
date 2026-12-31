import re
import sys
from fractions import Fraction


def read_claims(paths):
    claims = {}
    for path in paths:
        for line in open(path):
            match = re.match(r"\|\s*(\d+)\s*\|\s*(\d+/\d+)\s*\|\s*S\s*([<>])\s*1\s*\|", line)
            if match:
                claims[int(match.group(1))] = (Fraction(match.group(2)), match.group(3))
    return claims


def main():
    claims = read_claims(sys.argv[1:])
    ordered = sorted(claims)
    problems = 0
    for previous, current in zip(ordered, ordered[1:]):
        if current != previous + 1:
            print(f"gap between {previous} and {current}")
            problems += 1
            continue
        before, after = claims[previous][0], claims[current][0]
        if after > before:
            print(f"INCREASE at N={current}: {after} > {before}")
            problems += 1
        elif after < before:
            print(f"drop at N={current}: factor {float(before / after):.3f}, side S{claims[current][1]}1")
    print(f"SEQUENCE N={ordered[0]}..{ordered[-1]} non-increasing: {problems == 0}")


main()
