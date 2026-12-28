import itertools
import subprocess
import sys
import tempfile
from pathlib import Path

source = Path(sys.argv[1]).read_text()
namespace = {}
exec(compile(source[: source.rindex("\nmain()")], "check", "exec"), namespace)


def every_tuple(terms, top):
    def grow(members):
        if len(members) == terms:
            yield members
            return
        for integer in range(members[-1] + 1 if members else -top, 2 * top + 1):
            if all(1 <= integer + other <= top for other in members):
                yield from grow([*members, integer])

    return list(grow([]))


omitted = {5: [0, 0, 0, 0, 1, 1, 2, 3, 4, 5], 6: [0, 0, 0, 0, 0, 1, 1, 1, 2, 3, 3], 7: [0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 3], 10: [0] * 9 + [1, 1, 1, 1]}
wrong = checked = 0
for terms, least in omitted.items():
    for blocks in range(4, len(least)):
        rows = every_tuple(terms, 2 * blocks)
        proven = {size: least[size] for size in range(1, blocks) if least[size]}
        for budget in range(0, least[blocks] + 2):
            text = namespace["cnf"](blocks, budget, rows, proven)
            with tempfile.NamedTemporaryFile("w", suffix=".cnf") as handle:
                handle.write(text)
                handle.flush()
                code = subprocess.run(["cadical", "-q", handle.name], capture_output=True).returncode
            checked += 1
            if (code == 10) != (budget >= least[blocks]):
                wrong += 1
                print("DIFFERS", terms, blocks, budget, code)
print(f"formulas {checked} disagreements {wrong}")
