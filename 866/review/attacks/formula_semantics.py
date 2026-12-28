import itertools
import subprocess
import sys
import tempfile
from pathlib import Path

source = Path(sys.argv[1]).read_text()
body = source[: source.rindex("\nmain()")]
namespace = {}
exec(compile(body, "check", "exec"), namespace)
cnf = namespace["cnf"]


def satisfiable(text, units):
    header, *clauses = text.splitlines()
    _, _, names, count = header.split()
    full = "\n".join([f"p cnf {names} {int(count) + len(units)}", *clauses, *(f"{unit} 0" for unit in units)]) + "\n"
    with tempfile.NamedTemporaryFile("w", suffix=".cnf") as handle:
        handle.write(full)
        handle.flush()
        code = subprocess.run(["cadical", "-q", handle.name], capture_output=True).returncode
    assert code in (10, 20)
    return code == 10


def expected(removed, blocks, budget, proven, tuples):
    if len(removed) > budget:
        return False
    for size, minimum in proven.items():
        for first in range(blocks - size + 1):
            if sum(2 * first < value <= 2 * (first + size) for value in removed) < minimum:
                return False
    return all(any(a + b in removed for a, b in itertools.combinations(row, 2)) for row in tuples)


cases = [
    (4, 0, {}, []),
    (4, 2, {}, []),
    (4, 3, {2: 1}, []),
    (4, 3, {1: 1, 3: 2}, []),
    (4, 2, {3: 2}, [[-1, 2, 3], [0, 1, 4]]),
    (4, 4, {2: 1, 3: 2}, [[1, 2, 3], [0, 3, 4]]),
    (4, 1, {2: 1, 3: 1}, [[-1, 2, 3, 4]]),
]
wrong = checked = 0
for blocks, budget, proven, tuples in cases:
    text = cnf(blocks, budget, tuples, proven)
    for pattern in itertools.product([False, True], repeat=2 * blocks):
        removed = {value for value, out in enumerate(pattern, 1) if out}
        units = [value if value in removed else -value for value in range(1, 2 * blocks + 1)]
        checked += 1
        measured, wanted = satisfiable(text, units), expected(removed, blocks, budget, proven, tuples)
        if measured != wanted:
            wrong += 1
            print("DIFFERS", blocks, budget, proven, tuples, sorted(removed), "formula", measured, "expected", wanted)
print(f"assignments {checked} disagreements {wrong}")
