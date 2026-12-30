#!/usr/bin/env python3
import json
import math
import subprocess
import sys


def period_of(n):
    value = 1
    for k in range(1, n + 1):
        value = value * k // math.gcd(value, k)
    return value


def read_starts(path):
    with open(path) as handle:
        return [int(line.split()[1]) for line in handle if line.startswith("D ")]


def derive(binary, list_path, n, t, out_path):
    period = period_of(n)
    starts = read_starts(list_path)
    present = set(starts)
    candidates = sorted(a for a in starts if (a + 1) % period in present)
    payload = "".join(f"{a}\n" for a in candidates)
    output = subprocess.run([binary, "check", str(n), str(t + 1)], input=payload, capture_output=True, text=True,
                            check=True).stdout
    deficient_lines = [line for line in output.splitlines() if line.startswith("D ")]
    with open(out_path, "w") as handle:
        for line in deficient_lines:
            handle.write(line + "\n")
    return {"n": n, "from_t": t, "t": t + 1, "listed_at_t": len(starts), "candidates": len(candidates),
            "deficient": len(deficient_lines)}


def main(argv):
    if len(argv) != 6:
        print("usage: derive.py BINARY DEFICIENT_LIST_AT_T N T OUT")
        return 2
    result = derive(argv[1], argv[2], int(argv[3]), int(argv[4]), argv[5])
    print(json.dumps(result))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
