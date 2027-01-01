#!/usr/bin/env python3
import argparse
import pathlib
import sys

PUBLISHED_MINIMA = {
    2: 3, 3: 7, 4: 23, 5: 47, 6: 283, 7: 719, 8: 1439, 9: 2879, 10: 34549, 11: 138197,
    12: 1266767, 13: 14619833, 14: 36449279, 15: 377982107, 16: 1432349099, 17: 22111003847,
    18: 54560052479, 19: 619108107719, 20: 7242080052479, 21: 64750853277599, 22: 866284735109723,
}

BACKLANDS_COUNTS_H21_B65E12 = {
    7: 99124376, 8: 82467592, 9: 52086158, 10: 26522922, 11: 11441401, 12: 4333733, 13: 1462107,
    14: 432546, 15: 109203, 16: 23463, 17: 4386, 18: 778, 19: 126, 20: 12, 21: 1,
}


def read_levels(path):
    levels = {}
    if not pathlib.Path(path).exists():
        return levels
    with open(path) as handle:
        for line in handle:
            fields = line.split()
            if len(fields) == 5 and fields[0] == "level":
                least = None if fields[4] == "-" else int(fields[4])
                levels[int(fields[1])] = (int(fields[2]), int(fields[3]), least)
    return levels


def report(results, name, passed, detail):
    results.append(passed)
    print(f"{'PASS' if passed else 'FAIL'} {name}: {detail}")


def check_minima(results, path, highest):
    levels = read_levels(path)
    mismatches = []
    for level in range(2, highest + 1):
        if level not in levels:
            mismatches.append(f"level {level} missing")
            continue
        bound, _, least = levels[level]
        expected = PUBLISHED_MINIMA[level]
        if expected <= bound and least != expected:
            mismatches.append(f"level {level}: least {least}, published M_{level} = {expected}")
        if expected > bound:
            mismatches.append(f"level {level}: published M_{level} = {expected} exceeds Y_{level} = {bound}")
    report(results, f"published M_2..M_{highest} from {path}", not mismatches,
           "; ".join(mismatches) if mismatches else f"least prime of level j equals M_j for j = 2..{highest}")


def check_backlands(results, path):
    levels = read_levels(path)
    mismatches = [
        f"level {level}: {levels[level][1] if level in levels else 'missing'} vs {count}"
        for level, count in BACKLANDS_COUNTS_H21_B65E12.items()
        if level not in levels or levels[level][1] != count
    ]
    report(results, f"backlands420 counts H=21 B=65000000000000 from {path}", not mismatches,
           "; ".join(mismatches) if mismatches else "levels 7..21 all equal")


def check_single(results, path, level, expected_count, expected_least):
    bound, count, least = read_levels(path).get(level, (None, None, None))
    passed = count == expected_count and least == expected_least
    report(results, f"level {level} of {path}", passed,
           f"Y = {bound}, count {count}, least {least}; expected count {expected_count}, least {expected_least}")


def main():
    parser = argparse.ArgumentParser(description="Check outputs against published data for Erdos problem 695")
    parser.add_argument("--h21", help="summary of H=21, B=65000000000000")
    parser.add_argument("--h22", help="summary of H=22, B=866284735109723")
    parser.add_argument("--h22-below", help="summary of H=22, B=866284735109722")
    parser.add_argument("--minima", nargs=2, action="append", default=[], metavar=("SUMMARY", "HIGHEST"))
    parser.add_argument("--expect", nargs=4, action="append", default=[], metavar=("SUMMARY", "LEVEL", "COUNT", "LEAST"))
    arguments = parser.parse_args()
    results = []
    if arguments.h21:
        check_backlands(results, arguments.h21)
        check_minima(results, arguments.h21, 21)
    if arguments.h22:
        check_minima(results, arguments.h22, 22)
        check_single(results, arguments.h22, 22, 1, 866284735109723)
    if arguments.h22_below:
        check_single(results, arguments.h22_below, 22, 0, None)
    for path, highest in arguments.minima:
        check_minima(results, path, int(highest))
    for path, level, count, least in arguments.expect:
        check_single(results, path, int(level), int(count), None if least == "-" else int(least))
    sys.exit(0 if results and all(results) else 1)


if __name__ == "__main__":
    main()
