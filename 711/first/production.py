#!/usr/bin/env python3
import argparse
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from common import BINARY, range_counts, read_extend, reflection_closed, run, run_checker, sweep

KNOWN_LOWER_BOUND = {29: 70, 30: 70, 31: 76}
KNOWN_WINDOWS = {29: [21348171603, 3298730], 30: [3298730], 31: [68972126]}


def log(text):
    print(text, flush=True)


def sweep_dir(out, n, t):
    return os.path.join(out, f"n{n:02d}_t{t:03d}")


def produce(n, t0, options):
    lines = []

    def note(text):
        log(text)
        lines.append(text)

    started = time.time()
    result, elapsed = sweep(n, t0, sweep_dir(options.out, n, t0), options.threads, options.pieces, log)
    note(f"n={n} t={t0}: {result['count']} deficient windows over [0, {result['period']}), "
         f"cpu {result['cpu']:.0f} s, wall of this call {elapsed:.0f} s, "
         f"{1e9 * result['cpu'] / result['period']:.2f} ns per window")
    note(f"n={n} t={t0}: eight ranges {range_counts(result, 8)}")
    note(f"n={n} t={t0}: reflection closure {'holds' if reflection_closed(result) else 'FAILS'}")
    starts = set(result["starts"])
    for a in KNOWN_WINDOWS.get(n, []):
        note(f"n={n} t={t0}: published witness start {a} {'listed' if a in starts else 'MISSING'}")
    extend_path = os.path.join(options.out, f"extend_n{n:02d}_t{t0:03d}.txt")
    run([BINARY, "extend", str(n), str(t0), sweep_dir(options.out, n, t0), extend_path], log)
    summary = read_extend(extend_path)
    for length, count in sorted(summary["counts"].items()):
        note(f"n={n}: deficient windows at t={length}: {count}")
    largest = summary["largest"]
    note(f"n={n}: largest deficient length {largest}, so M({n}) = {summary['M']}")
    for obstacle, count in sorted(summary["obstacles"].items(), key=lambda item: -item[1]):
        note(f"n={n} t={t0}: obstacle {{{obstacle}}} in {count} windows")
    every = max(1, len(summary["windows"]) // 200000)
    code, text = run_checker(["extend", str(n), str(t0), extend_path, "--every", str(every), "--largest",
                              str(largest)], log)
    note(f"n={n}: checker on the listed windows (every {every}, all at the largest length): {text}")
    healthy = code == 0 and result["count"] > 0 and reflection_closed(result)
    healthy = healthy and all(a in starts for a in KNOWN_WINDOWS.get(n, []))
    healthy = healthy and summary["M"] >= KNOWN_LOWER_BOUND.get(n, 0)
    if options.confirm and result["count"] > 0:
        confirm_lengths = sorted({largest, largest + 1} - {t0})
        for length in confirm_lengths:
            direct, direct_elapsed = sweep(n, length, sweep_dir(options.out, n, length), options.threads,
                                           options.pieces, log)
            expected = summary["counts"][length]
            same = direct["count"] == expected and sorted(direct["starts"]) == sorted(
                int(w["a"]) for w in summary["windows"] if int(w["least_good"]) > length)
            note(f"n={n} t={length}: direct sweep {direct['count']} deficient windows, derived {expected}, "
                 f"{'agree' if same else 'DISAGREE'}, cpu {direct['cpu']:.0f} s, "
                 f"{1e9 * direct['cpu'] / direct['period']:.2f} ns per window")
            healthy = healthy and same
    note(f"n={n}: windows at the largest deficient length {largest}:")
    for window in summary["windows"]:
        if int(window["last_deficient"]) == largest:
            note(f"  a={window['a']} obstacle {{{window['obstacle_last']}}} offsets {window['offsets_last']} "
                 f"least good length {window['least_good']}")
    note(f"n={n}: {'ALL CHECKS PASSED' if healthy else 'SOME CHECK FAILED'} in {time.time() - started:.0f} s")
    with open(os.path.join(options.out, f"result_n{n:02d}.txt"), "w") as handle:
        handle.write("\n".join(lines) + "\n")
    return healthy


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--threads", type=int, default=int(os.environ.get("THREADS", "8")))
    parser.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "out",
                                                      "production"))
    parser.add_argument("--n", default=os.environ.get("TARGET_N", "29,30"))
    parser.add_argument("--t0", type=int, default=int(os.environ.get("TARGET_T0", "68")))
    parser.add_argument("--pieces", type=int, default=1080)
    parser.add_argument("--no-confirm", dest="confirm", action="store_false")
    options = parser.parse_args()
    if os.environ.get("CONFIRM", "1") == "0":
        options.confirm = False
    os.makedirs(options.out, exist_ok=True)
    healthy = True
    for n in [int(x) for x in options.n.split(",")]:
        healthy = produce(n, options.t0, options) and healthy
    sys.exit(0 if healthy else 1)


if __name__ == "__main__":
    main()
