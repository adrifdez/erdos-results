import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
BINARY = os.path.join(HERE, "sweep711")
CHECKER = os.path.join(HERE, "check_witness.py")


def lcm_up_to(n):
    import math
    value = 1
    for k in range(2, n + 1):
        value = value * k // math.gcd(value, k)
    return value


def run(arguments, log):
    started = time.time()
    completed = subprocess.run(arguments, capture_output=True, text=True)
    elapsed = time.time() - started
    if completed.returncode != 0:
        log(f"COMMAND FAILED ({completed.returncode}): {' '.join(arguments)}")
        log(completed.stdout[-2000:])
        log(completed.stderr[-2000:])
        raise RuntimeError("command failed")
    return completed.stdout, elapsed


def run_checker(arguments, log):
    completed = subprocess.run([sys.executable, "-I", CHECKER] + arguments, capture_output=True, text=True)
    return completed.returncode, completed.stdout.strip()


def sweep(n, t, directory, threads, pieces, log, extra=()):
    stdout, elapsed = run([BINARY, "sweep", str(n), str(t), directory, "--threads", str(threads),
                           "--pieces", str(pieces)] + list(extra), log)
    return read_sweep(directory), elapsed


def read_sweep(directory):
    meta = open(os.path.join(directory, "meta.txt")).read().split()
    fields = dict(zip(meta[0::2], meta[1::2]))
    piece_count = int(fields["pieces"])
    pieces = []
    starts = []
    for index in range(piece_count):
        path = os.path.join(directory, f"p{index:05d}.txt")
        with open(path) as handle:
            header = handle.readline().split()
            info = dict(zip(header[0::2], header[1::2]))
            listed = []
            for line in handle:
                line = line.strip()
                if line == "end":
                    break
                listed.append(int(line))
            else:
                raise RuntimeError(f"piece without end marker: {path}")
        if len(listed) != int(info["count"]):
            raise RuntimeError(f"count mismatch in {path}")
        pieces.append({"index": index, "lo": int(info["lo"]), "hi": int(info["hi"]), "count": int(info["count"]),
                       "wall": float(info["wall"]), "cpu": float(info["cpu"])})
        starts.extend(listed)
    covered = sum(p["hi"] - p["lo"] for p in pieces)
    period = int(fields["period"])
    if covered != period:
        raise RuntimeError(f"pieces cover {covered} of {period}")
    return {"n": int(fields["n"]), "t": int(fields["t"]), "period": period, "pieces": pieces,
            "starts": sorted(starts), "count": len(starts), "cpu": sum(p["cpu"] for p in pieces)}


def range_counts(result, parts):
    size = result["period"] // parts
    counts = [0] * parts
    for a in result["starts"]:
        counts[min(a // size, parts - 1)] += 1
    return counts


def reflection_closed(result):
    period = result["period"]
    t = result["t"]
    present = set(result["starts"])
    return all(((1 - t - a) % period) in present for a in present)


def read_extend(path):
    summary = {"counts": {}, "obstacles": {}, "windows": []}
    with open(path) as handle:
        for line in handle:
            parts = line.split()
            if not parts:
                continue
            if parts[0] == "count":
                summary["counts"][int(parts[2])] = int(parts[3])
            elif parts[0] == "largest_deficient_t":
                summary["largest"] = int(parts[1])
            elif parts[0] == "M":
                summary["M"] = int(parts[1])
            elif parts[0] == "obstacle_t0":
                summary["obstacles"][parts[1]] = int(parts[2])
            elif parts[0] == "a":
                fields = dict(zip(parts[0::2], parts[1::2]))
                summary["windows"].append(fields)
    return summary
