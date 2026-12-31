import glob
import os
import sys
from fractions import Fraction
from itertools import combinations


def parse(path):
    result = {"rulers": [], "depths": None, "progress": 0}
    with open(path) as handle:
        for line in handle:
            if line.startswith("RULER"):
                result["rulers"].append([int(x) for x in line.split()[1:]])
            elif line.startswith("DEPTHS"):
                result["depths"] = [int(x) for x in line.split()[1:]]
            elif line.startswith("PROGRESS"):
                result["progress"] += 1
            elif line.startswith("RESULT"):
                for field in line.split()[1:]:
                    key, value = field.split("=", 1)
                    result[key] = value
    return result


def golomb_max_ratio(marks):
    diffs = [b - a for a, b in combinations(marks, 2)]
    if marks[0] != 0 or len(set(diffs)) != len(diffs) or any(d <= 0 for d in diffs):
        return None
    return max(Fraction(marks[k], k * k) for k in range(1, len(marks)))


def main():
    folder = sys.argv[1]
    parts = int(sys.argv[2])
    files = sorted(glob.glob(os.path.join(folder, "part_*.out")))
    results = [parse(f) for f in files]
    finished = [r for r in results if r.get("complete") is not None]
    complete = [r for r in finished if r["complete"] == "1"]
    print("files", len(files), "expected", parts, "finished", len(finished), "complete", len(complete))
    if not finished:
        return
    split = int(finished[0]["split"])
    totals = {r["prefixes_total"] for r in finished}
    mine = sum(int(r["prefixes_mine"]) for r in finished)
    print("prefixes_total values", sorted(totals), "sum prefixes_mine", mine)
    nodes_sum = sum(int(r["nodes"]) for r in finished)
    above = sum(finished[0]["depths"][:split])
    if any(r["depths"][:split] != finished[0]["depths"][:split] for r in finished):
        print("WARNING depth profile above split differs between parts")
    unique_nodes = nodes_sum - (len(finished) - 1) * above
    times = [float(r["time"]) for r in finished]
    print("nodes_sum", nodes_sum, "unique_nodes", unique_nodes, "cpu_seconds", round(sum(times), 1), "max_part_seconds", max(times))
    depth_total = [0] * len(finished[0]["depths"])
    for r in finished:
        for d, v in enumerate(r["depths"]):
            depth_total[d] += v if d >= split else 0
    for d in range(split):
        depth_total[d] = finished[0]["depths"][d]
    print("depths", " ".join(map(str, depth_total)))
    solutions = sum(int(r["solutions"]) for r in finished)
    print("solutions", solutions)
    for r in finished:
        for marks in r["rulers"]:
            ratio = golomb_max_ratio(marks)
            argmax = [k for k in range(1, len(marks)) if ratio is not None and Fraction(marks[k], k * k) == ratio]
            print("ruler", " ".join(map(str, marks)), "golomb", ratio is not None, "max_ratio", ratio, "argmax", argmax)
    ok = len(files) == parts and len(complete) == parts and len(totals) == 1 and mine == int(next(iter(totals)))
    print("ALL_PARTS_COMPLETE_AND_CONSISTENT", ok)


if __name__ == "__main__":
    main()
