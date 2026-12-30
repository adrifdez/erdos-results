#!/usr/bin/env python3
import argparse
import json
import os
import queue
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from check_witness import covers, reach


def parse_kv(line):
    out = {}
    for tok in line.split():
        if "=" in tok:
            key, val = tok.split("=", 1)
            out[key] = val
    return out


def split_order(k):
    return sorted(range(1, k + 1), key=lambda j: (abs(2 * j - k), j))


class DurableLog:
    def __init__(self, path, sync_every=5.0):
        self.fh = open(path, "a")
        self.sync_every = sync_every
        self.last_sync = time.time()

    def append(self, text):
        self.fh.write(text)
        self.fh.flush()
        if time.time() - self.last_sync >= self.sync_every:
            os.fsync(self.fh.fileno())
            self.last_sync = time.time()

    def close(self):
        self.fh.flush()
        os.fsync(self.fh.fileno())
        self.fh.close()


def write_atomic(path, text):
    tmp = path + ".tmp"
    with open(tmp, "w") as fh:
        fh.write(text)
        fh.flush()
        os.fsync(fh.fileno())
    os.replace(tmp, path)


def list_pieces(exe, n, k, j, extra, target_pieces, max_depth):
    best = None
    for depth in range(0, max_depth + 1):
        res = subprocess.run([exe, "pieces", str(n), str(k), str(j), str(depth)] + extra,
                             capture_output=True, text=True, check=True)
        paths = [p for p in res.stdout.split() if p]
        best = (depth, paths)
        if len(paths) >= target_pieces:
            break
        if depth >= 2 and len(paths) == 0:
            break
    return best


def load_done(path):
    done = {}
    if not os.path.exists(path):
        return done
    with open(path) as fh:
        for line in fh:
            if not line.endswith("\n") or not line.startswith("piece "):
                continue
            kv = parse_kv(line)
            done[(int(kv["j"]), kv["path"])] = kv
    return done


def solve(n, k, threads, state, exe, extra, stop_on_cover, target_pieces=2000, max_depth=9, quiet=False):
    os.makedirs(state, exist_ok=True)
    meta_path = os.path.join(state, "meta.json")
    meta = {"N": n, "k": k, "extra": extra, "pieces": {}}
    if os.path.exists(meta_path):
        with open(meta_path) as fh:
            old = json.load(fh)
        if old.get("N") != n or old.get("k") != k or old.get("extra") != extra:
            raise SystemExit(f"state {state} belongs to another run")
        meta = old
    for j in split_order(k):
        pfile = os.path.join(state, f"pieces_j{j}.txt")
        if not os.path.exists(pfile):
            depth, paths = list_pieces(exe, n, k, j, extra, target_pieces, max_depth)
            write_atomic(pfile, "".join(p + "\n" for p in paths))
            meta["pieces"][str(j)] = {"depth": depth, "count": len(paths)}
            write_atomic(meta_path, json.dumps(meta, indent=1))
    write_atomic(meta_path, json.dumps(meta, indent=1))
    done_path = os.path.join(state, "done.txt")
    done = load_done(done_path)
    todo = []
    total = 0
    for j in split_order(k):
        with open(os.path.join(state, f"pieces_j{j}.txt")) as fh:
            for p in fh.read().split():
                total += 1
                if (j, p) not in done:
                    todo.append((j, p))
    found = [kv for kv in done.values() if kv.get("result") == "cover"]
    if not quiet:
        print(f"[driver] N={n} k={k} pieces={total} done={len(done)} todo={len(todo)} threads={threads}", flush=True)
    if found and stop_on_cover:
        todo = []
    log = DurableLog(done_path)
    q = queue.Queue()
    for item in todo:
        q.put(item)
    lock = threading.Lock()
    stop = threading.Event()
    t0 = time.time()
    progress = {"n": 0}

    def start_proc():
        return subprocess.Popen([exe, "serve", str(n), str(k)] + extra, stdin=subprocess.PIPE,
                                stdout=subprocess.PIPE, text=True, bufsize=1)

    def worker():
        proc = start_proc()
        try:
            while not stop.is_set():
                try:
                    j, p = q.get_nowait()
                except queue.Empty:
                    break
                line = ""
                for attempt in range(3):
                    try:
                        proc.stdin.write(f"{j} {p}\n")
                        proc.stdin.flush()
                        line = proc.stdout.readline()
                    except (BrokenPipeError, OSError):
                        line = ""
                    if line.startswith("piece "):
                        break
                    proc.kill()
                    proc.wait()
                    with lock:
                        print(f"[driver] worker exited with code {proc.returncode} on piece j={j} path={p}; restarting it",
                              flush=True)
                    proc = start_proc()
                if not line.startswith("piece "):
                    stop.set()
                    raise RuntimeError(f"worker failed three times on piece j={j} path={p}: {line!r}")
                kv = parse_kv(line)
                with lock:
                    log.append(line)
                    done[(j, p)] = kv
                    progress["n"] += 1
                    if kv["result"] == "cover":
                        found.append(kv)
                        if stop_on_cover:
                            stop.set()
                    if not quiet and progress["n"] % 200 == 0:
                        print(f"[driver] {progress['n']}/{len(todo)} pieces, {time.time() - t0:.0f}s", flush=True)
        finally:
            try:
                proc.stdin.close()
            except OSError:
                pass
            if stop.is_set():
                proc.kill()
            proc.wait()

    errors = []

    def run_worker():
        try:
            worker()
        except Exception as exc:
            errors.append(exc)

    ths = [threading.Thread(target=run_worker) for _ in range(max(1, threads))]
    for th in ths:
        th.start()
    for th in ths:
        th.join()
    log.close()
    if errors:
        raise SystemExit(f"[driver] error: {errors[0]}")
    wall = time.time() - t0
    complete = all((j, p) in done for j in split_order(k)
                   for p in open(os.path.join(state, f"pieces_j{j}.txt")).read().split())
    cpu = sum(float(kv["secs"]) for kv in done.values())
    outer = sum(int(kv["outer_nodes"]) for kv in done.values())
    inner = sum(int(kv["inner_nodes"]) for kv in done.values())
    leaves = sum(int(kv["outer_leaves"]) for kv in done.values())
    summary = {"N": n, "k": k, "pieces": total, "pieces_done": len(done), "complete": complete,
               "outer_nodes": outer, "inner_nodes": inner, "outer_leaves": leaves,
               "cpu_seconds": round(cpu, 3), "wall_seconds_this_session": round(wall, 3)}
    if found:
        cover = sorted(int(x) for x in found[0]["cover"].split(","))
        if not covers(cover, n) or len(cover) > k:
            raise SystemExit(f"[driver] checker rejects reported cover {cover}")
        summary["result"] = "cover"
        summary["cover"] = cover
        summary["cover_reach"] = reach(cover)
    elif complete:
        summary["result"] = "none"
    else:
        summary["result"] = "incomplete"
    write_atomic(os.path.join(state, "summary.json"), json.dumps(summary, indent=1))
    per_split = {}
    for (j, p), kv in done.items():
        s = per_split.setdefault(j, [0, 0, 0.0, 0])
        s[0] += int(kv["outer_nodes"]) + int(kv["inner_nodes"])
        s[1] += int(kv["outer_leaves"])
        s[2] += float(kv["secs"])
        s[3] += 1
    lines = [f"j={j} pieces={v[3]} nodes={v[0]} outer_leaves={v[1]} cpu_secs={v[2]:.2f}" for j, v in sorted(per_split.items())]
    write_atomic(os.path.join(state, "per_split.txt"), "\n".join(lines) + "\n")
    if not quiet:
        print("[driver] " + json.dumps(summary), flush=True)
    return summary


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["solve", "target"])
    ap.add_argument("--N", type=int, required=True)
    ap.add_argument("--k", type=int, required=True)
    ap.add_argument("--threads", type=int, default=int(os.environ.get("THREADS", "8")))
    ap.add_argument("--state", required=True)
    ap.add_argument("--exe", default=os.path.join(HERE, "split32"))
    ap.add_argument("--stop-on-cover", action="store_true")
    ap.add_argument("--broken", action="store_true")
    ap.add_argument("--target-pieces", type=int, default=2000)
    ap.add_argument("--lower-witness", default="0,1,5,7,8,14,16,17,21,25,45,60,144,206,208,279")
    args = ap.parse_args()
    extra = ["--broken"] if args.broken else []
    if args.mode == "solve":
        s = solve(args.N, args.k, args.threads, args.state, args.exe, extra, args.stop_on_cover, args.target_pieces)
        print(json.dumps(s))
        return
    n = args.N
    lower = sorted(int(x) for x in args.lower_witness.split(","))
    if not (covers(lower, n - 1) and len(lower) <= args.k):
        raise SystemExit(f"[target] lower witness {lower} does not cover [2,{n - 1}] with at most {args.k} shifts")
    history = []
    while True:
        s = solve(n, args.k, args.threads, os.path.join(args.state, f"N{n}"), args.exe, extra, True, args.target_pieces)
        history.append(s)
        if s["result"] == "incomplete":
            print("[target] incomplete run; rerun to resume", flush=True)
            sys.exit(1)
        if s["result"] == "none":
            break
        n = s["cover_reach"] + 1
    final = history[-1]
    lines = [f"N={args.N - 1}: cover {lower} (checked from the definition)"]
    for s in history:
        if s["result"] == "cover":
            lines.append(f"N={s['N']}: cover {s['cover']} (reaches {s['cover_reach']})")
        else:
            lines.append(f"N={s['N']}: no set of {args.k} shifts covers [2,{s['N']}]; "
                         f"pieces={s['pieces']} outer_nodes={s['outer_nodes']} inner_nodes={s['inner_nodes']} cpu_seconds={s['cpu_seconds']}")
    lines.append(f"M({args.k}) = {final['N'] - 1}")
    write_atomic(os.path.join(args.state, "RESULT.txt"), "\n".join(lines) + "\n")
    print("\n".join(lines), flush=True)


if __name__ == "__main__":
    main()
