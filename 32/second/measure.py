#!/usr/bin/env python3
import argparse
import json
import os
import random
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import driver

PUBLISHED_M = {13: 591, 14: 802, 15: 958}
EXE = os.path.join(HERE, "split32")


def measure_full(ks, threads, state_root):
    out = {}
    for k in ks:
        n = PUBLISHED_M[k] + 1
        st = os.path.join(state_root, f"measure_{n}_{k}_t{threads}")
        t0 = time.time()
        s = driver.solve(n, k, threads, st, EXE, [], False, quiet=True)
        wall = time.time() - t0
        out[k] = {"N": n, "threads": threads, "result": s["result"], "wall_seconds": round(wall, 2),
                  "cpu_seconds": s["cpu_seconds"], "pieces": s["pieces"], "outer_nodes": s["outer_nodes"],
                  "inner_nodes": s["inner_nodes"], "outer_leaves": s["outer_leaves"]}
        print(json.dumps({k: out[k]}), flush=True)
    return out


def sample_estimate(n, k, j, depth, fraction, seed, cap, threads):
    res = subprocess.run([EXE, "pieces", str(n), str(k), str(j), str(depth)], capture_output=True, text=True, check=True)
    paths = res.stdout.split()
    rng = random.Random(seed)
    m = max(1, int(len(paths) * fraction))
    sample = rng.sample(paths, m)
    chunks = [sample[i::threads] for i in range(threads)]
    results = []
    procs = []
    for chunk in chunks:
        proc = subprocess.Popen(["timeout", str(cap * max(1, len(chunk))), EXE, "serve", str(n), str(k)],
                                stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        procs.append((chunk, proc))
    for chunk, proc in procs:
        out, _ = proc.communicate("".join(f"{j} {p}\n" for p in chunk))
        for line in out.splitlines():
            if line.startswith("piece "):
                kv = driver.parse_kv(line)
                results.append({"secs": float(kv["secs"]), "nodes": int(kv["outer_nodes"]) + int(kv["inner_nodes"]),
                                "result": kv["result"]})
    done = len(results)
    total_secs = sum(r["secs"] for r in results)
    est = total_secs * len(paths) / max(done, 1)
    return {"N": n, "k": k, "j": j, "depth": depth, "pieces_total": len(paths), "sampled": m, "finished": done,
            "sample_cpu_seconds": round(total_secs, 3), "estimated_cpu_seconds": round(est, 1),
            "sample_nodes": sum(r["nodes"] for r in results),
            "estimated_nodes": int(sum(r["nodes"] for r in results) * len(paths) / max(done, 1)),
            "max_piece_secs": max((r["secs"] for r in results), default=0.0),
            "covers_in_sample": sum(1 for r in results if r["result"] == "cover"), "seed": seed}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["full", "sample"])
    ap.add_argument("--threads", type=int, default=2)
    ap.add_argument("--state", default=os.path.join(HERE, "state", "measure"))
    ap.add_argument("--ks", default="13,14,15")
    ap.add_argument("--N", type=int)
    ap.add_argument("--k", type=int)
    ap.add_argument("--j", type=int)
    ap.add_argument("--depth", type=int, default=5)
    ap.add_argument("--fraction", type=float, default=0.01)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--cap", type=int, default=600)
    ap.add_argument("--out", default=os.path.join(HERE, "measure.json"))
    args = ap.parse_args()
    data = {}
    if os.path.exists(args.out):
        with open(args.out) as fh:
            data = json.load(fh)
    if args.mode == "full":
        ks = [int(x) for x in args.ks.split(",")]
        data.setdefault("full", {}).update({str(k): v for k, v in measure_full(ks, args.threads, args.state).items()})
    else:
        r = sample_estimate(args.N, args.k, args.j, args.depth, args.fraction, args.seed, args.cap, args.threads)
        data.setdefault("sample", []).append(r)
        print(json.dumps(r), flush=True)
    with open(args.out, "w") as fh:
        json.dump(data, fh, indent=1)


if __name__ == "__main__":
    main()
