import sys
from pathlib import Path

source = Path(sys.argv[1]).read_text()
body = source[: source.rindex("\nmain()")]
faulty = "if False in premises or True in conclusions:"
assert body.count(faulty) == 1
strict = body.replace(faulty, "if any(p is False for p in premises) or any(c is True for c in conclusions):")
Path(sys.argv[2]).write_text(strict + "\nmain()\n")
original, repaired = {}, {}
exec(compile(body, "original", "exec"), original)
exec(compile(strict, "repaired", "exec"), repaired)
extra = missing = formulas = 0
patterns = set()
for blocks in range(1, 26):
    for budget in range(0, 18):
        proven = {size: max(1, size * budget // (blocks + 1)) for size in range(1, blocks) if size % 3 == 0 and budget}
        first = original["cnf"](blocks, budget, [], proven).splitlines()[1:]
        second = repaired["cnf"](blocks, budget, [], proven).splitlines()[1:]
        formulas += 1
        extra += len(set(first) - set(second))
        gone = set(second) - set(first)
        missing += len(gone)
        patterns |= {line in {f"-{2 * blocks + amount} 1 0" for amount in range(1, budget + 2)} for line in gone}
print(f"formulas {formulas} clauses only in original {extra} only in repaired {missing} all of the form not-count(1,amount) or out(1): {patterns == {True}}")
