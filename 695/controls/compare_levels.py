import re
import sys


def program_levels(path):
    levels = {}
    params = None
    for line in open(path):
        if line.startswith("params"):
            fields = dict(token.split("=") for token in line.split()[1:])
            params = (int(fields["H"]), int(fields["B"]))
        match = re.match(r"level j=(\d+) Y=(\d+) count=(\d+) min=(\d+)", line)
        if match:
            j, y, count, least = (int(x) for x in match.groups())
            levels[j] = (y, count, least)
    return params, levels


def brute_levels(path):
    table = {}
    for line in open(path):
        match = re.match(r"case H=(\d+) B=(\d+) level j=(\d+) Y=(\d+) count=(\d+) min=(\d+)", line)
        if match:
            top, bound, j, y, count, least = (int(x) for x in match.groups())
            table.setdefault((top, bound), {})[j] = (y, count, least)
    return table


def main():
    brute = brute_levels(sys.argv[1])
    failures = 0
    for path in sys.argv[2:]:
        params, levels = program_levels(path)
        expected = brute[params]
        bad = [j for j in expected if levels.get(j) != expected[j]]
        failures += bool(bad)
        print(f"{path}: H={params[0]} B={params[1]} levels={len(levels)} {'OK' if not bad else 'MISMATCH at ' + str(bad)}")
    print("PASS" if failures == 0 else f"FAIL {failures}")
    return 1 if failures else 0


sys.exit(main())
