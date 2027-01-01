#!/usr/bin/env python3
import argparse
import sys


def read_levels(path):
    levels = {}
    with open(path) as handle:
        for line in handle:
            fields = line.split()
            if len(fields) == 5 and fields[0] == "level":
                levels[int(fields[1])] = (fields[2], fields[3], fields[4])
    return levels


def main():
    parser = argparse.ArgumentParser(description="Compare per-level lines 'level j Y_j count least' of two outputs")
    parser.add_argument("expected")
    parser.add_argument("actual")
    parser.add_argument("--label", default="")
    arguments = parser.parse_args()
    expected = read_levels(arguments.expected)
    actual = read_levels(arguments.actual)
    differences = []
    if not expected:
        differences.append("no level lines in expected")
    for level in sorted(set(expected) | set(actual)):
        if expected.get(level) != actual.get(level):
            differences.append(f"level {level}: expected {expected.get(level)} actual {actual.get(level)}")
    label = arguments.label or f"{arguments.expected} vs {arguments.actual}"
    if differences:
        print(f"FAIL {label}")
        for difference in differences:
            print(f"  {difference}")
        sys.exit(1)
    print(f"PASS {label} ({len(expected)} levels)")


if __name__ == "__main__":
    main()
