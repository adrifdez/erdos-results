import re
import sys
from math import gcd


def lcm_upto(n_value):
    result = 1
    for m in range(2, n_value + 1):
        result = result * m // gcd(result, m)
    return result


def feasible_values(path):
    text = open(path).read()
    window = int(re.search(r"^window \|D\| <= (\d+)$", text, re.M).group(1))
    values = {int(x) for x in re.findall(r"^candidate D=(-?\d+) \S+ feasible=1", text, re.M)}
    infeasible = {int(x) for x in re.findall(r"^candidate D=(-?\d+) \S+ feasible=0", text, re.M)}
    return values, infeasible, window


def main():
    small_n, large_n = int(sys.argv[1]), int(sys.argv[2])
    small_values, _, _ = feasible_values(sys.argv[3])
    large_values, large_infeasible, large_window = feasible_values(sys.argv[4])
    ratio = lcm_upto(large_n) // lcm_upto(small_n)
    scaled = {value * ratio for value in small_values if abs(value * ratio) <= large_window}
    missing = sorted(scaled - large_values, key=abs)
    print(f"MONOTONE {small_n}->{large_n}: feasible at {small_n} = {len(small_values)}, inside window at {large_n} after scaling by {ratio} = {len(scaled)}, "
          f"feasible at {large_n} = {len(large_values)}, infeasible survivors at {large_n} = {len(large_infeasible)}, missing = {len(missing)}")


main()
