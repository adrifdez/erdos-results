import re
import subprocess
import sys
from fractions import Fraction


def lcm_upto(n_value):
    from math import gcd
    result = 1
    for m in range(2, n_value + 1):
        result = result * m // gcd(result, m)
    return result


def main():
    n_value = int(sys.argv[1])
    claim = Fraction(sys.argv[2])
    factor = int(sys.argv[3])
    threads = sys.argv[4] if len(sys.argv) > 4 else "5"
    scale = lcm_upto(n_value)
    claim_scaled = claim * scale
    assert claim_scaled.denominator == 1
    limit = factor * claim_scaled.numerator
    brute = subprocess.run(["./brute311", str(n_value), threads, str(limit)], capture_output=True, text=True, check=True).stdout
    achieved = sorted({int(x) for x in re.findall(r"^ACHIEVED (-?\d+)$", brute, re.M)}, key=lambda v: (abs(v), v))
    main_output = subprocess.run(
        ["./delta311", str(n_value), f"{claim.numerator}/{claim.denominator}", str(factor), "44", threads, "8e9", "all"],
        capture_output=True, text=True, check=True).stdout
    feasible = sorted({int(x) for x in re.findall(r"^candidate D=(-?\d+) \S+ feasible=1", main_output, re.M)}, key=lambda v: (abs(v), v))
    infeasible = sorted({int(x) for x in re.findall(r"^candidate D=(-?\d+) \S+ feasible=0", main_output, re.M)}, key=lambda v: (abs(v), v))
    survivors = {int(x) for x in re.findall(r"^  survivor \d+ D=(-?\d+)$", main_output, re.M)}
    missing_from_stage1 = sorted(set(achieved) - survivors)
    same = feasible == achieved
    print(f"COMPARE N={n_value} window={factor}x achieved_by_brute={len(achieved)} feasible_by_main={len(feasible)} "
          f"infeasible_survivors={len(infeasible)} stage1_missed={len(missing_from_stage1)} identical={same}")
    if not same:
        print("brute only:", sorted(set(achieved) - set(feasible))[:10])
        print("main only:", sorted(set(feasible) - set(achieved))[:10])


main()
