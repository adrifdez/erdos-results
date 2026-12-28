import os
import shutil
import subprocess
import sys
from pathlib import Path

ours, tools, work = Path(sys.argv[1]).resolve(), sys.argv[2], Path(sys.argv[3]).resolve()
results = []


def steps(folder):
    return sorted(folder.glob("N*_r*.tuples"), key=lambda path: int(path.stem.split("_r")[1]))


def label(path):
    size, budget = path.stem[1:].split("_r")
    return int(size), int(budget)


def renamed(path, size, budget):
    path.rename(path.with_name(f"N{size:02d}_r{budget:02d}.tuples"))


def check(folder, terms, goal, bound, environment=None, tool_folder=tools):
    command = [sys.executable, str(ours / "certify/check.py"), str(folder), str(terms), tool_folder, str(goal), str(bound)]
    run = subprocess.run(command, capture_output=True, text=True, cwd=work, env=environment)
    last = (run.stdout.strip().splitlines() or run.stderr.strip().splitlines() or [""])[-1]
    return run.returncode, last if run.returncode == 0 or not run.stderr.strip() else run.stderr.strip().splitlines()[-1]


def trial(name, expected, terms, goal, bound, damage=None, source=None, **options):
    folder = work / "damaged"
    if folder.exists():
        shutil.rmtree(folder)
    shutil.copytree(source or work / f"chains/k{terms}", folder)
    if damage:
        damage(folder)
    code, last = check(folder, terms, goal, bound, **options)
    good = (code == 0) == expected
    results.append(good)
    print(f"{'ok ' if good else 'BAD'} exit={code} expected={'accept' if expected else 'reject'} {name} | {last}", flush=True)


def edit_first_line(change):
    def damage(folder):
        path = steps(folder)[-1]
        lines = path.read_text().splitlines()
        integers = [int(word) for word in lines[0].split()]
        lines[0] = " ".join(map(str, change(integers, label(path)[0])))
        path.write_text("\n".join(lines) + "\n")

    return damage


def drop_step(index):
    return lambda folder: steps(folder)[index].unlink()


def relabel_last_smaller(only_fitting):
    def damage(folder):
        path = steps(folder)[-1]
        size, budget = label(path)
        if only_fitting:
            rows = [[int(word) for word in line.split()] for line in path.read_text().splitlines()]
            path.write_text("".join(" ".join(map(str, row)) + "\n" for row in rows if row[-1] + row[-2] <= 2 * size - 2))
        renamed(path, size - 1, budget)

    return damage


def swap_last_two_budgets(folder):
    before, after = steps(folder)[-2:]
    (size_a, budget_a), (size_b, budget_b) = label(before), label(after)
    spare = folder / "spare"
    before.rename(spare)
    renamed(after, size_b, budget_a)
    spare.rename(folder / f"N{size_a:02d}_r{budget_b:02d}.tuples")


def add_false_step(folder):
    size, budget = label(steps(folder)[-1])
    text = steps(folder)[-1].read_text()
    (folder / f"N{size:02d}_r{budget + 1:02d}.tuples").write_text(text)


def inflate_middle_lemma(folder):
    path = steps(folder)[2]
    size, budget = label(path)
    rest = steps(folder)[3:]
    for later in reversed(rest):
        renamed(later, label(later)[0], label(later)[1] + 1)
    shutil.copy(path, folder / f"N{size:02d}_r{budget + 1:02d}.tuples")


def halve_middle_lemma(folder):
    path = steps(folder)[2]
    lines = path.read_text().splitlines()
    path.write_text("\n".join(lines[: len(lines) // 3]) + "\n")


def empty_last(folder):
    steps(folder)[-1].write_text("")


def duplicate_budget(folder):
    path = steps(folder)[-1]
    size, budget = label(path)
    shutil.copy(path, folder / f"N{size + 1:02d}_r{budget:02d}.tuples")


def script(folder, name, body):
    path = folder / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("#!/bin/sh\n" + body + "\n")
    path.chmod(0o755)


liar = work / "liar"
script(liar, "cadical", 'printf "0\\n" > "$3"\nexit 20')
silent = work / "silent"
script(silent, "cadical", ': > "$3"\nexit 20')
refuser = work / "refuser"
script(refuser, "drat-trim/drat-trim", 'echo "c s VERIFIED is not the verdict"\necho "s NOT VERIFIED"\nexit 0')
timer = work / "timer"
script(timer, "drat-trim/drat-trim", 'echo "s TIMEOUT"\nexit 0')


def with_path(folder):
    return {**os.environ, "PATH": f"{folder}:{os.environ['PATH']}"}


tables = {6: [2, 3, 4, 5, 5, 6, 7, 7, 7, 8, 8, 8, 8], 7: [2, 3, 4, 5, 6, 6, 7, 8, 9, 9, 9, 10, 10, 10], 10: [2, 3, 4, 5, 6, 7, 8, 9, 9, 10, 11, 12, 13, 14, 15, 15, 15]}
for terms, values in tables.items():
    goal = len(values)
    trial(f"k={terms} intact, true bound", True, terms, goal, values[-1])
    trial(f"k={terms} intact, bound one too small", False, terms, goal, values[-1] - 1)
    for smaller in range(1, goal):
        trial(f"k={terms} intact, goal N={smaller}", True, terms, smaller, values[smaller - 1])
        trial(f"k={terms} intact, goal N={smaller}, bound one too small", False, terms, smaller, values[smaller - 1] - 1)
goal, value = len(tables[6]), tables[6][-1]
trial("first step missing", False, 6, goal, value, drop_step(0))
trial("middle step missing", False, 6, goal, value, drop_step(2))
trial("last step missing", False, 6, goal, value, drop_step(-1))
trial("repeated integer", False, 6, goal, value, edit_first_line(lambda row, size: [*row[:-1], row[-2]]))
trial("largest sum above 2N", False, 6, goal, value, edit_first_line(lambda row, size: [*row[:-1], 2 * size + 1 - row[-2]]))
trial("smallest sum zero", False, 6, goal, value, edit_first_line(lambda row, size: [-row[1], *row[1:]]))
trial("tuple of five integers", False, 6, goal, value, edit_first_line(lambda row, size: row[1:]))
trial("tuple of seven integers", False, 6, goal, value, edit_first_line(lambda row, size: [*row, row[-1] + 1]))
trial("last step labelled N-1", False, 6, goal, value, relabel_last_smaller(False))
trial("last step labelled N-1, fitting tuples only", False, 6, goal, value, relabel_last_smaller(True))
trial("last step labelled N-1, claim for N-1", False, 6, goal - 1, value - 1, relabel_last_smaller(True))
trial("budgets of last two steps swapped", False, 6, goal, value, swap_last_two_budgets)
trial("extra step for a false lemma", False, 6, goal, value - 1, add_false_step)
trial("false lemma in the middle, later budgets shifted", False, 6, goal, value - 1, inflate_middle_lemma)
trial("middle lemma with a third of its tuples", False, 6, goal, value, halve_middle_lemma)
trial("last file empty", False, 6, goal, value, empty_last)
trial("two files for one budget", False, 6, goal, value, duplicate_budget)
trial("k=7 chain offered for k=6", False, 6, goal, value, source=work / "chains/k7")
trial("k=6 chain offered for k=7", False, 7, goal, 9, source=work / "chains/k6")
trial("solver lies with a false proof, false step", False, 6, goal, value - 1, add_false_step, environment=with_path(liar))
trial("solver lies with an empty proof, false step", False, 6, goal, value - 1, add_false_step, environment=with_path(silent))
trial("proof checker says NOT VERIFIED with exit 0", False, 6, goal, value, tool_folder=str(refuser))
trial("proof checker times out", False, 6, goal, value, tool_folder=str(timer))
trial("proof checker missing", False, 6, goal, value, tool_folder=str(work / "nowhere"))
print(f"trials {len(results)} unexpected {results.count(False)}")
sys.exit(not all(results))
