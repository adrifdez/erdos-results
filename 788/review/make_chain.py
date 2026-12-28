import sys
from itertools import combinations
from pathlib import Path

folder = Path(sys.argv[1], f"s{sys.argv[2]}")
folder.mkdir(parents=True, exist_ok=True)
s = int(sys.argv[2])
for step in sys.argv[3:]:
    size, budget = map(int, step.split(":"))
    text = "\n".join(" ".join(map(str, group)) for group in combinations(range(1, size + 1), s + 1))
    Path(folder, f"N{size}_k{budget}.sets").write_text(text + "\n")
