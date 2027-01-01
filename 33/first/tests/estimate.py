#!/usr/bin/env python3
import math
import sys


def read_end(manifest):
    with open(manifest) as fh:
        for line in fh:
            if line.startswith("MANIFEST "):
                head = dict(p.split("=", 1) for p in line.split()[1:])
            if line.startswith("END "):
                end = dict(p.split("=", 1) for p in line.split()[1:])
    return head, end


def main():
    if len(sys.argv) != 4:
        print("usage: estimate.py MANIFEST SAMPLE_OUTPUT THREADS", file=sys.stderr)
        return 2
    head, end = read_end(sys.argv[1])
    threads = int(sys.argv[3])
    pieces = int(end["pieces"])
    top = int(end["topnodes"])
    rows = []
    with open(sys.argv[2]) as fh:
        for line in fh:
            if line.startswith("SAMPLE "):
                rec = dict(p.split("=", 1) for p in line.split()[1:])
                rows.append((int(rec["order"]), int(rec["nodes"]), float(rec["seconds"]), rec["status"]))
    rows.sort()
    unfinished = [o for o, _, _, s in rows if s == "ABORTED"]
    cut = min(unfinished) if unfinished else len(rows)
    used = [r for r in rows if r[0] < cut]
    orders = sorted(r[0] for r in used)
    if orders != list(range(len(orders))):
        print("sample is not a prefix of the shuffled order", file=sys.stderr)
        return 1
    m = len(used)
    if m < 2:
        print("too few samples", file=sys.stderr)
        return 1
    covers = sum(1 for r in used if r[3] == "COVERS")
    nodes = [r[1] for r in used]
    secs = [r[2] for r in used]

    def mean_se(xs):
        mu = sum(xs) / len(xs)
        var = sum((x - mu) ** 2 for x in xs) / (len(xs) - 1)
        fpc = max(0.0, 1 - len(xs) / pieces)
        return mu, math.sqrt(var / len(xs) * fpc)

    mn, sn = mean_se(nodes)
    ms, ss = mean_se(secs)
    total_nodes = top + pieces * mn
    total_cpu = pieces * ms
    print(f"N={head['N']} K={head['K']} depth={head['depth']} pieces={pieces} topnodes={top} "
          f"sampled={m} covers_in_sample={covers} max_sampled_piece_nodes={max(nodes)} "
          f"max_sampled_piece_seconds={max(secs):.2f}")
    print(f"estimated_nodes={total_nodes:.4g} (+-{pieces * sn:.2g}, one standard error) "
          f"estimated_cpu_seconds={total_cpu:.4g} (+-{pieces * ss:.2g}) "
          f"rate={sum(nodes) / max(sum(secs), 1e-9):.0f} nodes/s/thread "
          f"wall_hours_on_{threads}_threads={total_cpu / threads / 3600:.3f}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
