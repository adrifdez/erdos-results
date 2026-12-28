import fcntl
import subprocess
import sys
from pathlib import Path


def main():
    terms, last, folder = int(sys.argv[1]), int(sys.argv[2]), Path(sys.argv[3])
    folder.mkdir(parents=True, exist_ok=True)
    lock = (folder / "lock").open("w")
    fcntl.flock(lock, fcntl.LOCK_EX)
    values = folder / "minimum.txt"
    minimum = {0: 0}
    if values.exists():
        for line in values.read_text().splitlines():
            blocks, amount = map(int, line.split())
            minimum[blocks] = amount
    if sorted(minimum) != list(range(len(minimum))):
        sys.exit(f"gap in {values}")
    for blocks in range(len(minimum), last + 1):
        budget = minimum[blocks - 1]
        lemmas = [f"{size}:{amount}" for size, amount in minimum.items() if amount > 0]
        output = folder / f"N{blocks:02d}_r{budget:02d}.tuples"
        run = subprocess.run(["./cegar", str(terms), str(blocks), str(budget), str(output), *lemmas], capture_output=True, text=True)
        if run.returncode not in (10, 20):
            sys.exit(f"solver failed at N={blocks}: {run.returncode} {run.stderr}")
        refuted = run.returncode == 20
        minimum[blocks] = budget + refuted
        with values.open("a") as handle:
            handle.write(f"{blocks} {minimum[blocks]}\n")
        relation = "<=" if refuted else "="
        print(f"g_{terms}({blocks}) {relation} {blocks - minimum[blocks] + 1} | {run.stdout.strip()}", flush=True)


main()
