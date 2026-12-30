#!/usr/bin/env python3
import collections
import json
import math
import os
import sys


def period_of(n):
    value = 1
    for k in range(1, n + 1):
        value = value * k // math.gcd(value, k)
    return value


def core_modulus_of(n):
    value = 1
    for p in (2, 3, 5, 7):
        if p > n:
            continue
        power = p
        while power * p <= n:
            power *= p
        value *= power
    return value


def parse_summary(line):
    return {key: value for key, value in (part.split("=", 1) for part in line.split()[1:])}


def parse_deficient(line):
    parts = line.split()
    fields = dict(part.split("=", 1) for part in parts[2:])
    return int(parts[1]), fields


def summarize(directory, n, t, pieces):
    period = period_of(n)
    core = core_modulus_of(n)
    problems = []
    windows = 0
    deficient = 0
    confirmed = 0
    seconds = 0.0
    lines = {}
    next_core = 0
    for piece in range(pieces):
        path = os.path.join(directory, f"p{piece:03d}.txt")
        if not os.path.exists(path):
            problems.append(f"missing piece {piece}")
            continue
        summary = None
        with open(path) as handle:
            for line in handle:
                if line.startswith("S "):
                    summary = parse_summary(line)
                elif line.startswith("D "):
                    start, fields = parse_deficient(line)
                    lines[start] = line.rstrip("\n")
                elif line.startswith("X "):
                    problems.append(f"piece {piece}: {line.strip()}")
        if summary is None:
            problems.append(f"piece {piece} has no summary line")
            continue
        if int(summary["n"]) != n or int(summary["t"]) != t or int(summary["pieces"]) != pieces:
            problems.append(f"piece {piece} parameters differ")
        if int(summary["core_low"]) != next_core:
            problems.append(f"piece {piece} core range not contiguous")
        next_core = int(summary["core_high"])
        if summary["truncated"] != "0":
            problems.append(f"piece {piece} truncated")
        if summary["confirmed"] != summary["deficient"]:
            problems.append(f"piece {piece} confirmed differs from deficient")
        windows += int(summary["windows"])
        deficient += int(summary["deficient"])
        confirmed += int(summary["confirmed"])
        seconds += float(summary["seconds"])
    if not problems and next_core != core:
        problems.append("core ranges do not end at the core modulus")
    if not problems and windows != period:
        problems.append(f"windows {windows} differ from period {period}")
    if len(lines) != deficient and not problems:
        problems.append("listed windows differ from deficient count")
    starts = sorted(lines)
    eighth = period // 8
    ranges = [0] * 8
    for a in starts:
        ranges[min(a // eighth, 7)] += 1
    obstacle_counts = collections.Counter()
    pattern_counts = collections.Counter()
    for a in starts:
        fields = parse_deficient(lines[a])[1]
        pattern_counts[fields["min"]] += 1
        for obstacle in fields["min"].split("|"):
            obstacle_counts[obstacle] += 1
    start_set = set(starts)
    reflected = {(1 - t - a) % period for a in starts}
    result = {
        "n": n,
        "t": t,
        "period": period,
        "pieces": pieces,
        "windows": windows,
        "deficient": deficient,
        "confirmed": confirmed,
        "cpu_seconds": round(seconds, 3),
        "first": starts[0] if starts else None,
        "last": starts[-1] if starts else None,
        "eighths": ranges,
        "eighth_size": eighth,
        "reflection_symmetric": reflected == start_set,
        "minimal_obstacle_counts": dict(obstacle_counts.most_common()),
        "minimal_obstacle_patterns": dict(pattern_counts.most_common()),
        "problems": problems,
    }
    with open(os.path.join(directory, "deficient.txt"), "w") as handle:
        for a in starts:
            handle.write(lines[a] + "\n")
    with open(os.path.join(directory, "summary.json"), "w") as handle:
        json.dump(result, handle, indent=1)
    return result


def main(argv):
    if len(argv) < 4:
        print("usage: summarize.py DIR N T [PIECES]")
        return 2
    pieces = int(argv[4]) if len(argv) > 4 else 240
    result = summarize(argv[1], int(argv[2]), int(argv[3]), pieces)
    print(json.dumps(result))
    return 1 if result["problems"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
