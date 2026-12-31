import re
import subprocess
import sys
from fractions import Fraction

import brute1191

BINARY = "./profile2"


def run_program(mark_count, bound_text, mode, extra):
    output = subprocess.run([BINARY, str(mark_count), bound_text, mode, "-c", *extra],
                            capture_output=True, text=True, check=True).stdout
    solutions = int(re.search(r"SOLUTIONS count=(\d+)", output).group(1))
    nodes = int(re.search(r"nodes=(\d+)", output).group(1))
    verdict = re.search(r"verdict=(\w+)", output).group(1)
    ruler_match = re.search(r"RULER ([\d ]+)", output)
    ruler = tuple(int(value) for value in ruler_match.group(1).split()) if ruler_match else None
    return solutions, nodes, verdict, ruler


def run_in_parts(mark_count, bound_text, mode, part_total, depth, extra):
    totals = [0, 0]
    rulers = []
    for part in range(part_total):
        solutions, nodes, _, ruler = run_program(mark_count, bound_text, mode,
                                                 ["-p", f"{part}/{part_total}", "-d", str(depth), *extra])
        totals[0] += solutions
        totals[1] += nodes
        if ruler:
            rulers.append(ruler)
    return totals[0], totals[1], rulers


def compare_case(mark_count, bound_text, mode):
    bound = brute1191.parse_fraction(bound_text)
    rulers = brute1191.enumerate_rulers(mark_count, bound, mode == "strict")
    expected_count = len(rulers)
    expected_first = rulers[0] if rulers else None
    solutions, nodes, verdict, ruler = run_program(mark_count, bound_text, mode, [])
    gap_solutions, gap_nodes, _, gap_ruler = run_program(mark_count, bound_text, mode, ["-g"])
    split_solutions, split_nodes, split_rulers = run_in_parts(mark_count, bound_text, mode, 3, 4, [])
    checks = [
        solutions == expected_count,
        verdict == ("FOUND" if expected_count else "NONE"),
        ruler == expected_first,
        gap_solutions == expected_count,
        gap_ruler == expected_first,
        gap_nodes <= nodes,
        split_solutions == expected_count,
        split_nodes == nodes,
        all(found in rulers for found in split_rulers),
    ]
    status = "AGREE" if all(checks) else "DISAGREE"
    print(f"{status} n={mark_count} V={bound_text} mode={mode} brute={expected_count} c={solutions} "
          f"c_gap={gap_solutions} c_split={split_solutions} nodes={nodes} gap_nodes={gap_nodes} split_nodes={split_nodes}",
          flush=True)
    return all(checks)


def boundary_fractions(mark_count):
    values = []
    for k in range(1, mark_count + 1):
        for extra in range(0, k * k // 5 + 1):
            values.append(Fraction(k * k + extra, k * k))
    return values


def main():
    min_marks = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    max_marks = int(sys.argv[2]) if len(sys.argv) > 2 else 12
    general = ["1/1", "17/16", "9/8", "6/5", "5/4", "4/3", "3/2", "7/4", "2/1"]
    all_agree = True
    cases = 0
    for mark_count in range(min_marks, max_marks + 1):
        chosen = set(general)
        for value in boundary_fractions(mark_count):
            if value <= Fraction(6, 5) and (value.denominator in {mark_count * mark_count, 4, 9, 16, 25, 36}):
                chosen.add(f"{value.numerator}/{value.denominator}")
        for bound_text in sorted(chosen, key=brute1191.parse_fraction):
            bound = brute1191.parse_fraction(bound_text)
            limit = {8: Fraction(7, 4), 9: Fraction(5, 4), 10: Fraction(6, 5), 11: Fraction(6, 5), 12: Fraction(6, 5)}
            if mark_count in limit and bound > limit[mark_count]:
                continue
            for mode in ("strict", "nonstrict"):
                all_agree &= compare_case(mark_count, bound_text, mode)
                cases += 1
    print(f"SUMMARY cases={cases} all_agree={all_agree}")


if __name__ == "__main__":
    main()
