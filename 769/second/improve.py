import argparse
import shutil
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path


def read_header(path):
    with open(path) as f:
        n, side, size = (int(v) for v in f.readline().split())
    return n, side, size


def load_best(directory, modulus):
    for leftover in directory.glob("r*.txt.new"):
        leftover.unlink()
    best = {}
    for r in range(modulus):
        _, side, size = read_header(directory / f"r{r}.txt")
        best[r] = (size, side)
    write_summary(directory, best)
    return best


def write_summary(directory, best):
    lines = [f"{r} {size} {side}" for r, (size, side) in sorted(best.items())]
    (directory / "summary.txt").write_text("\n".join(lines) + "\n")


def run_refill(job):
    binary, source, remove_side, max_remove, budget, tries, seed, out_dir, tag = job
    subprocess.run(
        [binary, str(source), str(remove_side), str(max_remove), str(budget), str(tries), str(seed), str(out_dir), tag],
        check=True,
    )
    return out_dir / f"{tag}.summary"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--n", type=int, required=True)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--target", type=Path, required=True)
    parser.add_argument("--rounds", type=int, default=4)
    parser.add_argument("--max-grid-side", type=int, default=16)
    parser.add_argument("--min-size", type=int, default=200)
    parser.add_argument("--remove-sides", default="3")
    parser.add_argument("--max-remove", type=int, default=3)
    parser.add_argument("--budget", type=int, default=40)
    parser.add_argument("--tries", type=int, default=2)
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--refill", type=Path, default=Path("./refill"))
    args = parser.parse_args()

    modulus = 2 ** args.n - 1
    target = args.target
    work = target / "work"
    state = target / "round.txt"
    if not state.exists():
        if target.exists():
            shutil.rmtree(target)
        target.mkdir(parents=True)
        for r in range(modulus):
            shutil.copy(args.source / f"r{r}.txt", target / f"r{r}.txt")
        shutil.copy(args.source / "summary.txt", target / "summary.txt")
        (target / "history.txt").write_text("")
        state.write_text("0\n")
    best = load_best(target, modulus)
    remove_sides = [int(v) for v in args.remove_sides.split(",")]

    start_round = int(state.read_text())
    for round_index in range(start_round, args.rounds):
        if work.exists():
            shutil.rmtree(work)
        work.mkdir()
        jobs = []
        for r in range(modulus):
            size, side = best[r]
            if side > args.max_grid_side or size < args.min_size:
                continue
            for remove_side in remove_sides:
                seed = 1000003 * (round_index + 1) + 101 * r + remove_side
                tag = f"from{r}_side{remove_side}"
                jobs.append((args.refill.resolve(), target / f"r{r}.txt", remove_side, args.max_remove,
                             args.budget, args.tries, seed, work, tag))
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            summaries = list(pool.map(run_refill, jobs))
        improved = []
        for summary in summaries:
            for row in summary.read_text().splitlines():
                r, size, side, path = row.split()
                r, size, side = int(r), int(size), int(side)
                if size < best[r][0]:
                    best[r] = (size, side)
                    shutil.copy(path, target / f"r{r}.txt.new")
                    improved.append(r)
        for r in set(improved):
            (target / f"r{r}.txt.new").replace(target / f"r{r}.txt")
        write_summary(target, best)
        worst = max(size for size, _ in best.values())
        with open(target / "history.txt", "a") as history:
            history.write(f"round {round_index + 1} improved {len(set(improved))} classes worst {worst}\n")
        print(f"round {round_index + 1}: improved {len(set(improved))} classes, worst {worst}", flush=True)
        state.write_text(f"{round_index + 1}\n")
        shutil.rmtree(work)
        if not improved:
            break


if __name__ == "__main__":
    main()
