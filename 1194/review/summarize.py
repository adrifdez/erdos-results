import re
import sys
from pathlib import Path


def summarize(run_dir, jobs):
    run_dir = Path(run_dir)
    totals = {"nodes": 0, "pruned": 0, "pair_conflicts": 0, "pieces_owned": 0, "found": 0, "recheck_failures": 0}
    cpu = 0.0
    pieces_total_values = set()
    max_wall = 0.0
    missing = []
    found_lines = []
    header = None
    for j in range(jobs):
        out = run_dir / f"piece_{j}.out"
        if not (run_dir / f"piece_{j}.done").exists() or not out.exists():
            missing.append(j)
            continue
        text = out.read_text()
        result = [line for line in text.splitlines() if line.startswith("RESULT")]
        if len(result) != 1:
            missing.append(j)
            continue
        fields = dict(re.findall(r"(\w+)=([^\s]+)", result[0]))
        header = header or f"N={fields['N']} R={fields['R']} mode={fields['mode']}"
        if fields["job"] != f"{j}/{jobs}":
            raise SystemExit(f"piece {j} reports job {fields['job']}")
        if fields["limit_hit"] != "0":
            raise SystemExit(f"piece {j} hit a node limit")
        for key in totals:
            totals[key] += int(fields[key])
        cpu += float(fields["cpu"])
        max_wall = max(max_wall, float(fields["wall"]))
        pieces_total_values.add(int(fields["pieces_total"]))
        found_lines += [line for line in text.splitlines() if line.startswith("FOUND")]
    wall_log = (run_dir / "wall.log").read_text().split() if (run_dir / "wall.log").exists() else []
    starts = [int(wall_log[i + 1]) for i in range(0, len(wall_log), 3) if wall_log[i] == "start"]
    ends = [int(wall_log[i + 1]) for i in range(0, len(wall_log), 3) if wall_log[i] == "end"]
    span = (max(ends) - min(starts)) if starts and ends else None
    pieces_total = pieces_total_values.pop() if len(pieces_total_values) == 1 else sorted(pieces_total_values)
    complete = not missing and isinstance(pieces_total, int) and totals["pieces_owned"] == pieces_total
    print(
        f"{header} jobs={jobs} complete={complete} missing={len(missing)} pieces_total={pieces_total} "
        f"pieces_owned_sum={totals['pieces_owned']} found={totals['found']} recheck_failures={totals['recheck_failures']} "
        f"nodes={totals['nodes']} pruned={totals['pruned']} pair_conflicts={totals['pair_conflicts']} "
        f"cpu_s={cpu:.1f} longest_piece_s={max_wall:.1f} wall_span_s={span}"
    )
    for line in found_lines[:20]:
        print(line)


if __name__ == "__main__":
    summarize(sys.argv[1], int(sys.argv[2]))
