import re
import sys

S = [3, 5, 6, 7, 9, 10, 14, 15, 16, 18, 20, 21, 24, 28, 30, 35, 36, 40, 42, 45, 48, 56, 60, 63, 70, 72, 80, 84]


def key_of(line):
    return tuple(sorted(int(x) for x in line.rsplit("|", 1)[1].split()))


def field(line, name):
    m = re.search(rf"\b{name}=(\S+)", line)
    return m.group(1) if m else ""


def load(paths):
    out = {}
    for p in paths:
        try:
            for line in open(p):
                if "|" in line and "result=" in line:
                    out[key_of(line)] = line
        except FileNotFoundError:
            pass
    return out


def main():
    s3 = load([a for a in sys.argv[1:] if "s3" in a])
    sat = load([a for a in sys.argv[1:] if "sat" in a])
    print("| s | type | solver3 | solver3 time | A0 leaves | row nodes | Pareto bound | SAT (method 2) | cubes | SAT CPU | SAT wall |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for s in S:
        k = tuple(m for m in S if m != s)
        a = s3.get(k, "")
        b = sat.get(k, "")
        kind = "A0" if 144 % s == 0 else ("E" if s % 35 == 0 else ("column" if s % 7 == 0 else "row"))
        pareto = "-" if not a else ("no" if field(a, "pareto") == "none" else "yes")
        print(f"| {s} | {kind} | {field(a, 'result') or 'not run'} | {field(a, 'time') or '-'} | {field(a, 'a0leaves') or '-'} | {field(a, 'rowNodes') or '-'} | {pareto} | {field(b, 'result') or 'not run'} | {field(b, 'cubes') or '-'} | {field(b, 'cpu_sum') or '-'} | {field(b, 'wall') or '-'} |")


main()
