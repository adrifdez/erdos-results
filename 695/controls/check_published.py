import re
import sys


def read_pairs(path):
    pairs = {}
    for line in open(path):
        if line.strip():
            a, b = line.split()
            pairs[int(a)] = int(b)
    return pairs


def read_levels(path):
    levels = {}
    result = None
    for line in open(path):
        match = re.match(r"level j=(\d+) Y=(\d+) count=(\d+) min=(\d+)", line)
        if match:
            j, y, count, least = (int(x) for x in match.groups())
            levels[j] = (y, count, least)
        match = re.match(r"result H=(\d+) B=(\d+) M=(\S+)", line)
        if match:
            result = match.group(3)
    return levels, result


def main():
    values = read_pairs(sys.argv[1])
    counts = read_pairs(sys.argv[2]) if sys.argv[2] != "-" else {}
    failures = 0
    for path in sys.argv[3:]:
        levels, result = read_levels(path)
        checked = 0
        for j, (y, count, least) in sorted(levels.items()):
            if j in values and values[j] <= y:
                checked += 1
                if least != values[j]:
                    failures += 1
                    print(f"{path}: level {j} min {least} != published {values[j]}")
        for j, expected in counts.items():
            if levels.get(j, (0, None, 0))[1] != expected:
                failures += 1
                print(f"{path}: level {j} count {levels.get(j)} != published {expected}")
        print(f"{path}: result={result} published minima checked={checked} counts checked={len(counts)}")
    print("PASS" if failures == 0 else f"FAIL {failures}")
    return 1 if failures else 0


sys.exit(main())
