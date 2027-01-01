import re
import subprocess
import sys
from fractions import Fraction
from math import gcd


def lcm_upto(n_value):
    result = 1
    for m in range(2, n_value + 1):
        result = result * m // gcd(result, m)
    return result


def main():
    n_value = int(sys.argv[1])
    claim = Fraction(sys.argv[2])
    factor = int(sys.argv[3])
    threads = sys.argv[4]
    mutant = sys.argv[5] if len(sys.argv) > 5 else "none"
    scale = lcm_upto(n_value)
    scaled = claim * scale
    assert scaled.denominator == 1
    limit = factor * scaled.numerator
    brute = subprocess.run(["./brute311", str(n_value), threads, str(limit)], capture_output=True, text=True,
                           check=True).stdout
    achieved = {int(x) for x in re.findall(r"^ACHIEVED (-?\d+)$", brute, re.M)}
    program = subprocess.run(["./delta311c", str(n_value), f"{claim.numerator}/{claim.denominator}", str(factor), "0",
                              "40", threads, "ratio", mutant], capture_output=True, text=True).stdout
    if "RESULTC" not in program:
        print(f"CCOMPARE N={n_value} window={factor}x program C did not finish: "
              f"{[line for line in program.splitlines() if line.startswith('FATAL')]}")
        return
    survivors = {int(x) for x in re.findall(r"^SURVIVOR (-?\d+)$", program, re.M)}
    missed = sorted(achieved - survivors, key=abs)
    smallest = min(achieved, key=lambda v: (abs(v), v)) if achieved else None
    smallest_matches = smallest is not None and abs(smallest) == scaled.numerator
    print(f"CCOMPARE N={n_value} window={factor}x mutant={mutant} achieved_by_brute={len(achieved)} "
          f"survivors_of_C={len(survivors)} achieved_missing_from_C={len(missed)} "
          f"brute_min_equals_published={smallest_matches}")
    if missed:
        print("  first missing:", missed[:5])


main()
