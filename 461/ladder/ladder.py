import json
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "out")
STATE = os.path.join(OUT, "state.jsonl")

PROGRAMS = {
    "first": (os.path.join(HERE, "dfs461"), ["1", "1", "1", "1"]),
    "second": (os.path.join(HERE, "part461"), ["1", "1", "1"]),
}


def pair_count(program, t, bound):
    binary, flags = PROGRAMS[program]
    header = subprocess.run([binary, str(t), str(bound), "0", "0", *flags], capture_output=True, text=True).stdout
    return int(header.split("pairs=")[1].split()[0])


def run_pieces(program, t, bound, threads, stop_on_found, tag):
    binary, flags = PROGRAMS[program]
    pairs = pair_count(program, t, bound)
    pieces = threads * 8
    bounds = [pairs * k // pieces for k in range(pieces + 1)]
    folder = os.path.join(OUT, f"{program}_t{t}_b{bound}_{tag}")
    os.makedirs(folder, exist_ok=True)
    pending = list(range(pieces))
    running = {}
    finished = {}
    found_line = None
    start = time.time()
    while pending or running:
        while pending and len(running) < threads and not (stop_on_found and found_line):
            k = pending.pop(0)
            path = os.path.join(folder, f"piece{k:04d}.txt")
            handle = open(path, "w")
            proc = subprocess.Popen([binary, str(t), str(bound), str(bounds[k]), str(bounds[k + 1]), *flags], stdout=handle)
            running[k] = (proc, handle, path)
        if stop_on_found and found_line and not running:
            break
        time.sleep(0.2)
        for k in list(running):
            proc, handle, path = running[k]
            if proc.poll() is None:
                continue
            handle.close()
            if proc.returncode != 0:
                raise RuntimeError(f"{program} t={t} bound={bound} piece {k} exit {proc.returncode}")
            text = open(path).read()
            done = [line for line in text.splitlines() if line.startswith("DONE")]
            if not done:
                raise RuntimeError(f"{program} t={t} bound={bound} piece {k} without DONE")
            found = [line for line in text.splitlines() if line.startswith("FOUND")]
            finished[k] = done[0]
            if found and not found_line:
                found_line = found[0]
            del running[k]
        if stop_on_found and found_line:
            for k, (proc, handle, path) in list(running.items()):
                proc.kill()
                proc.wait()
                handle.close()
                del running[k]
            pending.clear()
    elapsed = time.time() - start
    nodes = sum(int(line.split(" nodes ")[1].split()[0]) for line in finished.values())
    complete = len(finished) == pieces and not found_line
    return {
        "program": program,
        "t": t,
        "bound": bound,
        "pairs": pairs,
        "pieces": pieces,
        "pieces_done": len(finished),
        "verdict": "FOUND" if found_line else ("NONE" if complete else "INCOMPLETE"),
        "witness": found_line,
        "nodes": nodes,
        "wall_seconds": round(elapsed, 2),
        "folder": os.path.relpath(folder, HERE),
    }


def load_state():
    if not os.path.exists(STATE):
        return []
    return [json.loads(line) for line in open(STATE) if line.strip()]


def save(record):
    with open(STATE, "a") as handle:
        handle.write(json.dumps(record) + "\n")
    print(json.dumps(record), flush=True)


def main():
    t_first, t_last, m_before, threads = (int(x) for x in sys.argv[1:5])
    max_none_seconds = float(sys.argv[5]) if len(sys.argv) > 5 else 4 * 3600
    os.makedirs(OUT, exist_ok=True)
    done = {(r["kind"], r["t"]): r for r in load_state()}
    m_prev = m_before
    for t in range(t_first, t_last + 1):
        if ("value", t) in done:
            m_prev = done[("value", t)]["m"]
            continue
        attempt = run_pieces("first", t, m_prev, threads, True, "search")
        if attempt["verdict"] == "FOUND":
            save({"kind": "value", "t": t, "m": m_prev, "reason": "witness at m(t-1), monotonicity", "search": attempt})
            continue
        if attempt["verdict"] != "NONE":
            raise RuntimeError(f"incomplete search at t={t}")
        upper = run_pieces("first", t, m_prev + 1, threads, True, "search")
        if upper["verdict"] != "FOUND":
            save({"kind": "stalled", "t": t, "none": attempt, "upper": upper})
            return
        m_prev += 1
        save({"kind": "value", "t": t, "m": m_prev, "reason": "exhaustive none at m-1 plus witness", "none": attempt,
              "search": upper})
        if attempt["wall_seconds"] > max_none_seconds:
            print(f"stopping: none run at t={t} took {attempt['wall_seconds']} s", flush=True)
            return


if __name__ == "__main__":
    main()
