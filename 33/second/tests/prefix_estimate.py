#!/usr/bin/env python3
import os
import re
import sys


def load(directory):
    pieces = {}
    if not os.path.isdir(directory):
        return pieces
    for name in os.listdir(directory):
        if not name.endswith(".res"):
            continue
        fields = {}
        with open(os.path.join(directory, name)) as handle:
            for line in handle:
                parts = line.split()
                if parts:
                    fields[parts[0]] = parts[1] if len(parts) > 1 else ""
        if "end" not in fields:
            continue
        path = tuple(int(x) for x in fields["path"].split(",")) if fields["path"] != "-" else ()
        pieces[path] = int(fields["nodes"])
    return pieces


def wall_seconds(err_file):
    if not os.path.exists(err_file):
        return None
    text = open(err_file).read()
    found = re.findall(r"^elapsed=([0-9.]+)", text, re.M)
    return float(found[-1]) if found else None


def last_progress(err_file):
    if not os.path.exists(err_file):
        return None
    found = re.findall(r"^progress \d+/\d+ nodes=(\d+) elapsed=([0-9.]+)", open(err_file).read(), re.M)
    return (int(found[-1][0]), float(found[-1][1])) if found else None


def main():
    work, threads = sys.argv[1], int(sys.argv[2])
    complete = {}
    for name in ("k26", "k27"):
        pieces = load(os.path.join(work, name))
        seconds = wall_seconds(os.path.join(work, name + ".err"))
        if pieces and seconds:
            complete[name] = (pieces, seconds)
    if len(complete) < 2:
        print("need complete k26 and k27 runs")
        return
    (p26, t26), (p27, t27) = complete["k26"], complete["k27"]
    growth = t27 / t26
    print(f"complete runs on {threads} threads: k26 {t26:.1f}s nodes={sum(p26.values())}, k27 {t27:.1f}s nodes={sum(p27.values())}, time ratio {growth:.2f}")
    order27 = sorted(p27)
    total27 = sum(p27.values())
    for frac in (0.01, 0.05, 0.1, 0.25, 0.5):
        cut = order27[int(frac * len(order27))]
        share26 = sum(v for p, v in p26.items() if p <= cut) / sum(p26.values())
        share27 = sum(v for p, v in p27.items() if p <= cut) / total27
        print(f"first {frac:.0%} of pieces by path: node share k26={share26:.3f} k27={share27:.3f}")
    for name, k in (("k28_prefix", 28), ("k30_prefix", 30)):
        pieces = load(os.path.join(work, name))
        if not pieces:
            continue
        done_nodes = sum(pieces.values())
        progress = last_progress(os.path.join(work, name + ".err"))
        if not progress:
            continue
        progress_nodes, seconds = progress
        last = max(pieces)
        shares = []
        for ref in (p26, p27):
            shares.append(sum(v for p, v in ref.items() if p <= last) / sum(ref.values()))
        share = sum(shares) / len(shares)
        rate = progress_nodes / seconds
        est_nodes = done_nodes / share if share > 0 else float("inf")
        est_seconds = est_nodes / rate
        est_8 = est_seconds * threads / 8
        print(
            f"{name}: last progress line at {seconds:.0f}s, pieces done={len(pieces)} nodes={done_nodes} rate={rate:.0f}/s on {threads} threads; "
            f"reference share k26={shares[0]:.4f} k27={shares[1]:.4f}; "
            f"estimated total nodes={est_nodes:.3g}, time {est_seconds / 3600:.2f} h on {threads} threads, "
            f"{est_8 / 3600:.2f} h on 8 threads"
        )
    for k in (28, 29, 30, 31):
        t = t27 * growth ** (k - 27)
        print(f"growth extrapolation k={k}: {t / 3600:.2f} h on {threads} threads, {t * threads / 8 / 3600:.2f} h on 8 threads")


if __name__ == "__main__":
    main()
