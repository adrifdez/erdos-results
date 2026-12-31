import re
import sys
from collections import defaultdict

PUBLISHED = [
    (1, [1]), (8, [2, 3]), (9, [1, 2, 3]), (25, [1, 4]), (27, [1, 2, 4]), (32, [2, 3, 4]), (121, [1, 5]),
    (128, [2, 3, 5]), (144, [4, 5]), (729, [1, 2, 3, 6]), (841, [1, 5, 6]), (864, [4, 5, 6]), (5041, [1, 7]),
    (5184, [4, 5, 7]), (40328, [2, 3, 8]), (41067, [1, 2, 4, 6, 8]), (45369, [1, 2, 3, 7, 8]),
    (45387, [1, 2, 4, 7, 8]), (46208, [2, 3, 5, 6, 7, 8]), (46225, [1, 4, 5, 6, 7, 8]), (363609, [1, 2, 3, 6, 9]),
    (403225, [1, 4, 8, 9]), (3674889, [1, 2, 3, 6, 7, 8, 10]), (43954688, [2, 3, 5, 6, 7, 8, 9, 10, 11]),
    (6230694987, [1, 2, 4, 7, 8, 10, 13]), (1401602635449, [1, 2, 3, 7, 8, 9, 10, 11, 12, 13, 14, 15]),
]


def expected_by_n():
    exp = defaultdict(set)
    for value, s in PUBLISHED:
        n = max(s)
        idx = sum(1 << (j - 1) for j in s if j != n)
        exp[n].add((idx, value))
    return exp


def main():
    exp = expected_by_n()
    seen_n = set()
    ok = True
    runs = 0
    for path in sys.argv[1:]:
        found = []
        for line in open(path):
            if line.startswith("FOUND "):
                m = re.match(r"FOUND N=(\d+) idx=(\d+) value=(\d+)", line)
                found.append((int(m.group(1)), int(m.group(2)), int(m.group(3))))
            elif line.startswith("SUMMARY "):
                d = dict(kv.split("=", 1) for kv in line.split()[1:])
                n = int(d["N"])
                got = {(i, v) for (nn, i, v) in found if nn == n}
                found = []
                if d.get("partial") != "0" or n > 32:
                    continue
                runs += 1
                seen_n.add(n)
                if got != exp[n] or int(d["bugs"]) != 0:
                    ok = False
                    print(f"DIFF N={n} got={sorted(got)} expected={sorted(exp[n])} bugs={d['bugs']}")
    missing = sorted(set(range(1, 33)) - seen_n)
    print(f"runs_checked={runs} N_covered={len(seen_n)} missing_N={missing} ALL_EQUAL_PUBLISHED={int(ok and not missing)}")


main()
