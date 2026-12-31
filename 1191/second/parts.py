import re
import subprocess
import sys
import time
from pathlib import Path

BINARY = str(Path(__file__).resolve().parent / "profile2")


def run_parts(mark_count, bound_text, mode, part_total, prefix_depth, extra=(), log_directory=None):
    started = time.monotonic()
    processes = []
    for part in range(part_total):
        command = ["nice", "-n", "19", BINARY, str(mark_count), bound_text, mode,
                   "-p", f"{part}/{part_total}", "-d", str(prefix_depth), *extra]
        processes.append(subprocess.Popen(command, stdout=subprocess.PIPE, text=True))
    outputs = [process.communicate()[0] for process in processes]
    wall_seconds = time.monotonic() - started
    if any(process.returncode != 0 for process in processes):
        raise RuntimeError("a part failed")
    if log_directory:
        Path(log_directory).mkdir(parents=True, exist_ok=True)
        for part, output in enumerate(outputs):
            name = f"n{mark_count}_{bound_text.replace('/', '-')}_{mode}_{part}of{part_total}.txt"
            (Path(log_directory) / name).write_text(output)
    nodes = sum(int(re.search(r"nodes=(\d+)", output).group(1)) for output in outputs)
    cpu_seconds = [float(re.search(r"seconds=([\d.]+)", output).group(1)) for output in outputs]
    rulers = [re.search(r"RULER ([\d ]+)", output).group(1).strip() for output in outputs if "verdict=FOUND" in output]
    verdict = "FOUND" if rulers else "NONE"
    return {
        "verdict": verdict,
        "nodes": nodes,
        "wall_seconds": wall_seconds,
        "part_seconds": cpu_seconds,
        "rulers": rulers,
        "complete": verdict == "NONE",
    }


def main():
    mark_count = int(sys.argv[1])
    bound_text = sys.argv[2]
    mode = sys.argv[3]
    part_total = int(sys.argv[4]) if len(sys.argv) > 4 else 8
    prefix_depth = int(sys.argv[5]) if len(sys.argv) > 5 else 8
    log_directory = sys.argv[6] if len(sys.argv) > 6 else None
    summary = run_parts(mark_count, bound_text, mode, part_total, prefix_depth, log_directory=log_directory)
    seconds = summary["part_seconds"]
    print(f"PARTS n={mark_count} V={bound_text} mode={mode} parts={part_total} depth={prefix_depth} "
          f"verdict={summary['verdict']} nodes={summary['nodes']} wall={summary['wall_seconds']:.1f} "
          f"cpu_sum={sum(seconds):.1f} part_min={min(seconds):.1f} part_max={max(seconds):.1f}")
    for ruler in summary["rulers"]:
        print(f"RULER {ruler}")


if __name__ == "__main__":
    main()
