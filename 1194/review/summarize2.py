import re
import sys
from pathlib import Path


def summarize(run_dir, jobs):
    run_dir = Path(run_dir)
    cores = nodes = owned = 0
    cpu = 0.0
    pieces_total_values = set()
    missing = []
    core_lines = []
    header = None
    for j in range(jobs):
        out = run_dir / f"piece_{j}.out"
        if not (run_dir / f"piece_{j}.done").exists() or not out.exists():
            missing.append(j)
            continue
        text = out.read_text()
        result = [line for line in text.splitlines() if line.startswith("RESULT2")]
        if len(result) != 1:
            missing.append(j)
            continue
        fields = dict(re.findall(r"(\w+)=([^\s]+)", result[0]))
        header = header or f"N={fields['N']} R={fields['R']} mode={fields['mode']}"
        if fields["job"] != f"{j}/{jobs}":
            raise SystemExit(f"piece {j} reports job {fields['job']}")
        cores += int(fields["cores"])
        nodes += int(fields["nodes"])
        owned += int(fields["pieces_owned"])
        cpu += float(fields["cpu"])
        pieces_total_values.add(int(fields["pieces_total"]))
        core_lines += [line for line in text.splitlines() if line.startswith("CORE")]
    wall_log = (run_dir / "wall.log").read_text().split() if (run_dir / "wall.log").exists() else []
    starts = [int(wall_log[i + 1]) for i in range(0, len(wall_log), 3) if wall_log[i] == "start"]
    ends = [int(wall_log[i + 1]) for i in range(0, len(wall_log), 3) if wall_log[i] == "end"]
    span = (max(ends) - min(starts)) if starts and ends else None
    pieces_total = pieces_total_values.pop() if len(pieces_total_values) == 1 else sorted(pieces_total_values)
    complete = not missing and isinstance(pieces_total, int) and owned == pieces_total
    print(
        f"{header} program=search2 jobs={jobs} complete={complete} missing={len(missing)} pieces_total={pieces_total} "
        f"pieces_owned_sum={owned} cores={cores} nodes={nodes} cpu_s={cpu:.1f} wall_span_s={span}"
    )
    for line in core_lines[:20]:
        print(line)


if __name__ == "__main__":
    summarize(sys.argv[1], int(sys.argv[2]))
