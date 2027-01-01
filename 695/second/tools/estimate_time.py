#!/usr/bin/env python3
import math
import pathlib
import re
import sys

TARGET_CHAIN_LENGTH = 23
TARGET_BOUND = 2957807053316399


def read_resources(path):
    text = path.read_text()
    user = float(re.search(r"User time \(seconds\): ([\d.]+)", text).group(1))
    system = float(re.search(r"System time \(seconds\): ([\d.]+)", text).group(1))
    rss_kb = int(re.search(r"Maximum resident set size \(kbytes\): (\d+)", text).group(1))
    elapsed = re.search(r"Elapsed \(wall clock\) time \(h:mm:ss or m:ss\): ([\d:.]+)", text).group(1)
    seconds = 0.0
    for part in elapsed.split(":"):
        seconds = seconds * 60 + float(part)
    return {"wall": seconds, "cpu": user + system, "rss_gb": rss_kb / 1024**2}


def read_timing(path):
    phase_a = 0.0
    phase_b = 0.0
    candidates = 0
    for line in path.read_text().splitlines():
        fields = line.split()
        if fields[0] == "phase_a":
            phase_a = float(fields[4])
        elif fields[0] == "level" and fields[2] == "seconds":
            phase_b += float(fields[3])
        elif fields[0] == "level" and fields[2] == "candidates":
            candidates += int(fields[3])
    return {"phase_a": phase_a, "phase_b": phase_b, "candidates": candidates}


def read_size(path):
    values = {}
    for line in path.read_text().splitlines():
        fields = line.split()
        if len(fields) == 2 and fields[0] in ("H", "B"):
            values[fields[0]] = int(fields[1])
    return values["B"] / 2 ** values["H"]


def fit(points):
    xs = [math.log(x) for x, _ in points]
    ys = [math.log(y) for _, y in points]
    mean_x = sum(xs) / len(xs)
    mean_y = sum(ys) / len(ys)
    slope = sum((x - mean_x) * (y - mean_y) for x, y in zip(xs, ys)) / sum((x - mean_x) ** 2 for x in xs)
    return slope, mean_y - slope * mean_x


def main():
    directory = pathlib.Path(sys.argv[1])
    target = TARGET_BOUND / 2**TARGET_CHAIN_LENGTH
    rows = []
    for timing_path in sorted(directory.glob("timing_*.txt")):
        name = timing_path.stem[len("timing_"):]
        row = {"name": name, "size": read_size(directory / f"summary_{name}.txt")}
        row.update(read_timing(timing_path))
        row.update(read_resources(directory / f"resources_{name}.txt"))
        rows.append(row)
    rows.sort(key=lambda row: row["size"])
    metrics = ["phase_a", "phase_b", "wall", "cpu", "rss_gb", "candidates"]
    print("size s = B / 2^H; target s = %.4g (H = 23, B = %d)" % (target, TARGET_BOUND))
    print("%-14s %10s " % ("run", "s") + " ".join("%12s" % metric for metric in metrics))
    for row in rows:
        print("%-14s %10.4g " % (row["name"], row["size"]) + " ".join("%12.4g" % row[metric] for metric in metrics))
    print("%-14s %10.4g " % ("fit H=23", target), end="")
    estimates = {}
    for metric in metrics:
        slope, intercept = fit([(row["size"], row[metric]) for row in rows])
        last_two = rows[-2:]
        local_slope = math.log(last_two[1][metric] / last_two[0][metric]) / math.log(last_two[1]["size"] / last_two[0]["size"])
        steepest = max(slope, local_slope)
        estimates[metric] = (slope, math.exp(intercept) * target**slope,
                             last_two[1][metric] * (target / last_two[1]["size"]) ** steepest, steepest)
        print("%12.4g " % estimates[metric][1], end="")
    print()
    print("%-14s %10s " % ("steep H=23", "") + " ".join("%12.4g" % estimates[m][2] for m in metrics))
    print("exponents (least squares): " + ", ".join("%s %.3f" % (m, estimates[m][0]) for m in metrics))
    print("exponents (steepest of fit and last pair): " + ", ".join("%s %.3f" % (m, estimates[m][3]) for m in metrics))


if __name__ == "__main__":
    main()
