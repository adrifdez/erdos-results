import sys
from fractions import Fraction

import brute1191
import parts


def candidate_values(mark_count, upper):
    values = set()
    for k in range(1, mark_count + 1):
        square = k * k
        for numerator in range(square, int(upper * square) + 1):
            values.add(Fraction(numerator, square))
    return sorted(values)


def as_text(value):
    return f"{value.numerator}/{value.denominator}"


def search(mark_count, value, mode, part_total, prefix_depth):
    return parts.run_parts(mark_count, as_text(value), mode, part_total, prefix_depth)


def determine_rho(mark_count, part_total, prefix_depth):
    upper = brute1191.profile(brute1191.greedy_ruler(mark_count))
    values = candidate_values(mark_count, upper)
    calls = 0
    low_index = 0
    high_index = len(values)
    first = search(mark_count, values[0], "strict", part_total, prefix_depth)
    calls += 1
    if first["verdict"] != "NONE":
        raise RuntimeError("strict search below 1 found a ruler")
    while high_index - low_index > 1:
        middle = (low_index + high_index) // 2
        result = search(mark_count, values[middle], "strict", part_total, prefix_depth)
        calls += 1
        if result["verdict"] == "NONE":
            low_index = middle
            continue
        ruler = [int(value) for value in result["rulers"][0].split()]
        if not brute1191.is_golomb(ruler):
            raise RuntimeError("program returned a non-Golomb ruler")
        reached = brute1191.profile(ruler)
        if reached >= values[middle]:
            raise RuntimeError("program returned a ruler outside the strict envelope")
        high_index = values.index(reached) + 1
    rho = values[low_index]
    witness = search(mark_count, rho, "nonstrict", part_total, prefix_depth)
    calls += 1
    if witness["verdict"] != "FOUND":
        raise RuntimeError("no ruler at the claimed value")
    ruler = [int(value) for value in witness["rulers"][0].split()]
    if not brute1191.is_golomb(ruler) or brute1191.profile(ruler) != rho:
        raise RuntimeError("witness does not reach the claimed value")
    return rho, ruler, calls


def main():
    first_count = int(sys.argv[1])
    last_count = int(sys.argv[2])
    part_total = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    prefix_depth = int(sys.argv[4]) if len(sys.argv) > 4 else 8
    for mark_count in range(first_count, last_count + 1):
        rho, ruler, calls = determine_rho(mark_count, part_total, prefix_depth)
        print(f"RHO n={mark_count} rho={as_text(rho)} calls={calls} ruler={' '.join(map(str, ruler))}", flush=True)


if __name__ == "__main__":
    main()
