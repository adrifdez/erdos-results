import re
import subprocess
import sys
from itertools import combinations
from pathlib import Path

source = Path("../check.py").read_text().rsplit("main()", 1)[0]
scope = {}
exec(compile(source, "check", "exec"), scope)
truth = {}
for line in Path("brute.log").read_text().splitlines():
    found = re.match(r"n=(\d+) f=(\d+) K: ([\d ]+)$", line)
    if found:
        for s, k in enumerate(map(int, found[3].split()), 1):
            truth[int(found[1]) - 1, s] = k
wrong, tested = [], 0
for size in range(2, int(sys.argv[1]) + 1):
    for s in range(1, size):
        known = {length: truth[length, s] for length in range(s + 1, size)}
        groups = list(combinations(range(1, size + 1), s + 1))
        for budget in range(0, truth[size, s] + 2):
            for minimum in (known, {}):
                formula = scope["cnf"](size, budget, groups, minimum)
                status = subprocess.run(["cadical", "-q"], input=formula, capture_output=True, text=True).returncode
                tested += 1
                if status != (20 if budget < truth[size, s] else 10):
                    wrong.append((size, s, budget, bool(minimum), status))
print("formulas", tested, "wrong", wrong)
