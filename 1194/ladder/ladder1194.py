import json
import os
import re
import subprocess
import sys
import threading
import time
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait
from fractions import Fraction

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_ruler import ruler_score

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.join(HERE, "ruler1")
OUT = os.path.join(HERE, "out")
STATE = os.path.join(OUT, "state.jsonl")
PIECE_LOG = os.path.join(OUT, "pieces.jsonl")
WORKERS = int(os.environ.get("WORKERS", "8"))
PIECES = int(os.environ.get("PIECES", "256"))
SPLIT_DEPTH = int(os.environ.get("SPLIT_DEPTH", "2"))
CANDIDATES = os.environ.get("CANDIDATES", "3")
FINAL_N = int(os.environ.get("FINAL_N", "90"))
DEADLINE = time.time() + float(os.environ.get("HOURS", "20")) * 3600


def fraction_text(value):
    return f"{value.numerator}/{value.denominator}"


def append(path, record):
    with open(path, "a") as handle:
        handle.write(json.dumps(record) + "\n")
        handle.flush()
        os.fsync(handle.fileno())


def load_state():
    records = []
    if os.path.exists(STATE):
        with open(STATE) as handle:
            records = [json.loads(line) for line in handle if line.strip()]
    return records


def first_missing(marks):
    present = {b - a for i, a in enumerate(marks) for b in marks[i + 1:]}
    d = 1
    while d in present:
        d += 1
    return d


RUNNING = {}
STOP = threading.Event()


def run_piece(mode, n, bound, strict, piece):
    args = [PROGRAM, mode, str(n), str(bound.numerator), str(bound.denominator), str(int(strict)), CANDIDATES,
            str(SPLIT_DEPTH), str(piece), str(PIECES)]
    if STOP.is_set():
        return None
    started = time.time()
    process = subprocess.Popen(args, stdout=subprocess.PIPE, text=True)
    RUNNING[piece] = process
    stdout, _ = process.communicate()
    RUNNING.pop(piece, None)
    elapsed = time.time() - started
    if process.returncode != 0:
        if STOP.is_set():
            return None
        raise RuntimeError(f"piece {piece} exited with {process.returncode}")
    best = None
    for line in stdout.splitlines():
        match = re.search(r"marks=\[([0-9, ]*)\]", line)
        if match:
            marks = [int(x) for x in match.group(1).replace(" ", "").split(",") if x]
            score = ruler_score(n, marks)
            if best is None or score < best[0]:
                best = (score, marks)
    nodes = sum(int(x) for x in re.findall(r"nodes (\d+) verdict", stdout))
    done = [line for line in stdout.splitlines() if line.startswith("DONE")]
    if len(done) != 1:
        raise RuntimeError(f"piece {piece} output malformed: {stdout[-500:]}")
    return {"piece": piece, "pieces": PIECES, "split_depth": SPLIT_DEPTH, "mode": mode, "bound": fraction_text(bound),
            "strict": strict, "nodes": nodes,
            "seconds": round(elapsed, 2), "best": fraction_text(best[0]) if best else None,
            "marks": best[1] if best else None}


def stop_all():
    STOP.set()
    for process in list(RUNNING.values()):
        process.terminate()


def hint_from_log(n):
    if not os.path.exists(PIECE_LOG):
        return None
    best = None
    with open(PIECE_LOG) as handle:
        for line in handle:
            record = json.loads(line)
            if record.get("N") != n or not record.get("marks"):
                continue
            score = ruler_score(n, record["marks"])
            if best is None or score < best[0]:
                best = (score, record["marks"])
    return best


def optimize_below(n, start_bound, start_strict, floor, incumbent=None):
    STOP.clear()
    pieces_done = []
    total_nodes = 0

    def current_bound():
        if incumbent is None:
            return start_bound, start_strict
        return incumbent[0], True

    with ThreadPoolExecutor(WORKERS) as pool:
        pending = {}
        next_piece = 0
        while (next_piece < PIECES or pending) and not STOP.is_set():
            while next_piece < PIECES and len(pending) < WORKERS:
                bound, strict = current_bound()
                pending[pool.submit(run_piece, "optimize", n, bound, strict, next_piece)] = next_piece
                next_piece += 1
            finished, _ = wait(set(pending), return_when=FIRST_COMPLETED)
            for future in finished:
                pending.pop(future)
                record = future.result()
                if record is None:
                    continue
                total_nodes += record["nodes"]
                append(PIECE_LOG, {"N": n, "stage": "optimize", **record})
                pieces_done.append(record)
                if record["best"]:
                    score = Fraction(record["best"])
                    if incumbent is None or score < incumbent[0]:
                        incumbent = (score, record["marks"])
                    if score <= floor:
                        stop_all()
        for future in pending:
            future.result()
    reached_floor = incumbent is not None and incumbent[0] <= floor
    return incumbent, pieces_done, total_nodes, reached_floor


def certify_optimize(incumbent, pieces_done):
    covered = sorted(r["piece"] for r in pieces_done)
    if covered != list(range(PIECES)):
        return False
    value = incumbent[0]
    for record in pieces_done:
        floor_of_piece = Fraction(record["best"] or record["bound"])
        if floor_of_piece < value:
            return False
    return True


def main():
    os.makedirs(OUT, exist_ok=True)
    records = load_state()
    if not records:
        seed_marks = [int(x) for x in os.environ["SEED_MARKS"].split(",")]
        seed_n = int(os.environ["SEED_N"])
        seed_value = Fraction(os.environ["SEED_R"])
        if ruler_score(seed_n, seed_marks) != seed_value:
            raise SystemExit("seed witness does not match")
        append(STATE, {"N": seed_n, "R": fraction_text(seed_value), "marks": seed_marks, "how": "seed"})
        records = load_state()
    last = [r for r in records if "R" in r][-1]
    n = last["N"] + 1
    previous_value = Fraction(last["R"])
    previous_marks = last["marks"]
    while n <= FINAL_N and time.time() < DEADLINE:
        started = time.time()
        if first_missing(previous_marks) > n and ruler_score(n, previous_marks) == previous_value:
            append(STATE, {"N": n, "R": fraction_text(previous_value), "marks": previous_marks, "how": "carry",
                           "seconds": 0, "nodes": 0})
            n += 1
            continue
        step = Fraction(1, 8)
        cleared = [Fraction(r["bound"]) for r in load_state() if r.get("N") == n and r.get("event") == "none_at_most"]
        while cleared and previous_value + step <= max(cleared):
            step *= 2
        nodes = 0
        hint = hint_from_log(n)
        if hint and hint[0] <= previous_value:
            append(STATE, {"N": n, "R": fraction_text(previous_value), "marks": hint[1], "how": "found_at_prev",
                           "seconds": 0, "nodes": 0})
            previous_marks = hint[1]
            n += 1
            continue
        while True:
            if hint:
                start_bound, start_strict = hint[0], True
                append(STATE, {"N": n, "event": "resume_with_hint", "bound": fraction_text(hint[0])})
            else:
                start_bound, start_strict = previous_value + step, False
            incumbent, pieces_done, opt_nodes, reached_floor = optimize_below(
                n, start_bound, start_strict, previous_value, hint)
            nodes += opt_nodes
            if incumbent:
                break
            append(STATE, {"N": n, "event": "none_at_most", "bound": fraction_text(start_bound), "nodes": opt_nodes})
            step *= 2
        if reached_floor:
            marks = incumbent[1]
            if ruler_score(n, marks) != previous_value:
                raise SystemExit(f"floor witness mismatch at N={n}")
            append(STATE, {"N": n, "R": fraction_text(previous_value), "marks": marks, "how": "found_at_prev",
                           "seconds": round(time.time() - started, 1), "nodes": nodes})
            previous_marks = marks
            n += 1
            continue
        if not certify_optimize(incumbent, pieces_done):
            raise SystemExit(f"certificate check failed at N={n}")
        value = ruler_score(n, incumbent[1])
        if value != incumbent[0]:
            raise SystemExit(f"score mismatch at N={n}")
        append(STATE, {"N": n, "R": fraction_text(value), "marks": incumbent[1], "how": "optimized",
                       "start_bound": fraction_text(start_bound), "seconds": round(time.time() - started, 1),
                       "nodes": nodes})
        previous_value = value
        previous_marks = incumbent[1]
        n += 1


if __name__ == "__main__":
    main()
