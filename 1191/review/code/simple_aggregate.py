import glob
import os
import sys


def main():
    folder, parts, split = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    reference = sys.argv[4] if len(sys.argv) > 4 else None
    files = sorted(glob.glob(os.path.join(folder, "part_*.out")))
    levels_total = None
    seen = set()
    taken = 0
    solutions = 0
    cpu = 0.0
    finished = 0
    rulers = []
    for path in files:
        info = {}
        levels = None
        with open(path) as handle:
            for line in handle:
                if line.startswith("SIMPLE"):
                    info = dict(field.split("=", 1) for field in line.split()[1:])
                elif line.startswith("LEVELS"):
                    levels = [int(x) for x in line.split()[1:]]
                elif line.startswith("RULER"):
                    rulers.append(line.split()[1:])
        if not info or levels is None:
            continue
        finished += 1
        seen.add(info["prefixes_seen"])
        taken += int(info["prefixes_taken"])
        solutions += int(info["solutions"])
        cpu += float(info["cpu"])
        if levels_total is None:
            levels_total = list(levels)
        else:
            for d in range(split, len(levels)):
                levels_total[d] += levels[d]
            if levels[:split] != levels_total[:split]:
                print("WARNING levels above split differ")
    print("files", len(files), "finished", finished, "expected", parts)
    print("prefixes_seen values", sorted(seen), "sum prefixes_taken", taken)
    print("unique_nodes", sum(levels_total), "solutions", solutions, "cpu_seconds", round(cpu, 1))
    print("levels", " ".join(map(str, levels_total)))
    for r in rulers:
        print("ruler", " ".join(r))
    consistent = finished == parts and len(seen) == 1 and taken == int(next(iter(seen)))
    print("ALL_PARTS_COMPLETE_AND_CONSISTENT", consistent)
    if reference:
        with open(reference) as handle:
            ref = None
            for line in handle:
                if line.startswith("depths"):
                    ref = [int(x) for x in line.split()[1:]]
        print("MATCHES_MAIN_PROGRAM_DEPTH_PROFILE", ref == levels_total)


if __name__ == "__main__":
    main()
