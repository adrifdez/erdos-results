#!/usr/bin/env python3
import argparse
import itertools
import json
import os
import random
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from check_witness import covers, prime_table, reach
import driver

PUBLISHED_M = {1: 3, 2: 8, 3: 14, 4: 26, 5: 39, 6: 94, 7: 118, 8: 149, 9: 179, 10: 302,
               11: 395, 12: 534, 13: 591, 14: 802, 15: 958}
WITNESS_1271 = [0, 1, 5, 7, 8, 14, 16, 17, 21, 25, 45, 60, 144, 206, 208, 279]
EXE = os.path.join(HERE, "split32")


class Report:
    def __init__(self, path):
        self.path = path
        self.items = []
        self.failed = 0

    def add(self, name, expected, got, ok, secs=None, extra=None):
        item = {"control": name, "expected": expected, "got": got, "ok": bool(ok)}
        if secs is not None:
            item["secs"] = round(secs, 3)
        if extra:
            item.update(extra)
        self.items.append(item)
        if not ok:
            self.failed += 1
        status = "PASS" if ok else "FAIL"
        print(f"[{status}] {name}: expected {expected}, got {got}" + (f" ({secs:.2f}s)" if secs is not None else ""), flush=True)
        with open(self.path, "w") as fh:
            json.dump({"failed": self.failed, "items": self.items}, fh, indent=1)


def decide(n, k, flags=()):
    t0 = time.time()
    res = subprocess.run([EXE, "decide", str(n), str(k)] + list(flags), capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(f"split32 decide {n} {k} {flags} failed: {res.stderr}")
    last = [l for l in res.stdout.splitlines() if l.startswith("decide ")][-1]
    kv = driver.parse_kv(last)
    splits = {}
    for l in res.stdout.splitlines():
        if l.startswith("split "):
            s = driver.parse_kv(l)
            splits[int(s["j"])] = int(s["outer_leaves"])
    cover = [int(x) for x in kv["cover"].split(",")] if kv["result"] == "cover" and kv.get("cover") else []
    return kv["result"], cover, int(kv["nodes"]), time.time() - t0, splits


def brute(n, k):
    table = prime_table(n)
    universe = list(range(0, max(n - 1, 1)))
    full = (1 << (n - 1)) - 1
    masks = []
    for a in universe:
        m = 0
        for t in range(2, n + 1):
            if t - a >= 2 and table[t - a]:
                m |= 1 << (t - 2)
        masks.append(m)
    size = min(k, len(universe))
    for combo in itertools.combinations(range(len(universe)), size):
        acc = 0
        for i in combo:
            acc |= masks[i]
        if acc == full:
            return True
    return False


def control_brute(rep, kmax_full, k5):
    for k in range(1, kmax_full + 1):
        for n in range(2, PUBLISHED_M[k] + 4):
            want = brute(n, k)
            res, cover, _, secs, _ = decide(n, k)
            got = res == "cover"
            ok = got == want and (not got or (covers(cover, n) and len(cover) <= k))
            rep.add(f"brute k={k} N={n}", "cover" if want else "none", res, ok, secs)
    if k5:
        k = 5
        for n in range(PUBLISHED_M[5] - 3, PUBLISHED_M[5] + 3):
            t0 = time.time()
            want = brute(n, k)
            res, cover, _, secs, _ = decide(n, k)
            got = res == "cover"
            ok = got == want and (not got or (covers(cover, n) and len(cover) <= k))
            rep.add(f"brute k={k} N={n}", "cover" if want else "none", res, ok, time.time() - t0)


def control_mk_single(rep, kmax, found_covers):
    for k in range(1, kmax + 1):
        m = PUBLISHED_M[k]
        res, cover, nodes, secs, _ = decide(m, k)
        ok = res == "cover" and covers(cover, m) and len(cover) <= k
        if ok:
            found_covers[k] = cover
        rep.add(f"M({k}) cover at N={m}", "cover", f"{res} {cover}", ok, secs, {"nodes": nodes})
        res, cover, nodes, secs, _ = decide(m + 1, k)
        rep.add(f"M({k}) none at N={m + 1}", "none", res, res == "none", secs, {"nodes": nodes})


def control_flag_agreement(rep, kmax, flag):
    for k in range(6, kmax + 1):
        m = PUBLISHED_M[k]
        for n in (m, m + 1):
            r0, _, _, _, s0 = decide(n, k)
            r1, c1, _, secs, s1 = decide(n, k, [flag])
            same = r0 == r1 and (r1 != "cover" or covers(c1, n))
            rep.add(f"{flag} agrees k={k} N={n}", r0, r1, same, secs)


def control_pieces_vs_whole(rep, threads, state_root):
    n, k = PUBLISHED_M[13] + 1, 13
    _, _, _, _, whole = decide(n, k)
    st = os.path.join(state_root, f"pieces_vs_whole_{n}_{k}")
    s = driver.solve(n, k, threads, st, EXE, [], False, target_pieces=300, quiet=True)
    per = {}
    for kv in driver.load_done(os.path.join(st, "done.txt")).values():
        per[int(kv["j"])] = per.get(int(kv["j"]), 0) + int(kv["outer_leaves"])
    ok = s["result"] == "none" and all(per.get(j, 0) == whole.get(j, 0) for j in range(1, k + 1))
    rep.add(f"pieces vs whole run k={k} N={n} (outer leaves per split)", str(whole), str(per), ok, None,
            {"pieces": s["pieces"]})


def control_mk_driver(rep, ks, threads, state_root, measures):
    for k in ks:
        m = PUBLISHED_M[k]
        t0 = time.time()
        s = driver.solve(m, k, threads, os.path.join(state_root, f"cover_{m}_{k}"), EXE, [], True, quiet=True)
        ok = s["result"] == "cover" and covers(s["cover"], m) and len(s["cover"]) <= k
        rep.add(f"M({k}) cover at N={m} (driver)", "cover", f"{s['result']} {s.get('cover')}", ok, time.time() - t0)
        t0 = time.time()
        s = driver.solve(m + 1, k, threads, os.path.join(state_root, f"none_{m + 1}_{k}"), EXE, [], False, quiet=True)
        wall = time.time() - t0
        rep.add(f"M({k}) none at N={m + 1} (driver, {threads} threads)", "none", s["result"], s["result"] == "none", wall,
                {"cpu_seconds": s["cpu_seconds"], "pieces": s["pieces"], "outer_nodes": s["outer_nodes"], "inner_nodes": s["inner_nodes"]})
        measures[k] = {"N": m + 1, "threads": threads, "wall_seconds": round(wall, 2), "cpu_seconds": s["cpu_seconds"],
                       "pieces": s["pieces"], "outer_nodes": s["outer_nodes"], "inner_nodes": s["inner_nodes"]}


def control_must_succeed(rep, ns, threads, state_root):
    for n in ns:
        t0 = time.time()
        s = driver.solve(n, 16, threads, os.path.join(state_root, f"succeed_{n}_16"), EXE, [], True, quiet=True)
        ok = s["result"] == "cover" and covers(s["cover"], n) and len(s["cover"]) <= 16
        rep.add(f"k=16 cover at N={n}", "cover", f"{s['result']} {s.get('cover')}", ok, time.time() - t0,
                {"cpu_seconds": s["cpu_seconds"]})


def control_planted(rep, found_covers, seed):
    rng = random.Random(seed)
    made = 0
    while made < 12:
        k = rng.randint(4, 13)
        shifts = [0] + rng.sample(range(1, 3 * k + 1), k - 1)
        n = reach(shifts)
        if n < 4 * k:
            continue
        made += 1
        res, cover, _, secs, _ = decide(n, k)
        ok = res == "cover" and covers(cover, n) and len(cover) <= k
        rep.add(f"planted random k={k} A={sorted(shifts)} N={n}", "cover", f"{res} {cover}", ok, secs)
    for k in sorted(found_covers):
        if k < 9:
            continue
        base = found_covers[k]
        shifts = list(base)
        idx = rng.randrange(1, len(shifts))
        while True:
            new = rng.randint(1, 2 * max(shifts))
            if new not in shifts:
                break
        shifts[idx] = new
        n = reach(shifts)
        res, cover, _, secs, _ = decide(n, k)
        ok = res == "cover" and covers(cover, n) and len(cover) <= k
        rep.add(f"planted perturbed k={k} A={sorted(shifts)} N={n}", "cover", f"{res} {cover}", ok, secs)


def control_planted_16(rep, threads, state_root, seed, count):
    rng = random.Random(seed + 16)
    for case in range(count):
        best_shifts, n = None, -1
        for attempt in range(150):
            shifts = list(WITNESS_1271)
            idx = rng.randrange(1, len(shifts))
            while True:
                new = rng.randint(1, 400)
                if new not in shifts:
                    break
            shifts[idx] = new
            r = reach(shifts)
            if r > n:
                best_shifts, n = shifts, r
        shifts = best_shifts
        t0 = time.time()
        s = driver.solve(n, 16, threads, os.path.join(state_root, f"planted16_{n}"), EXE, [], True, quiet=True)
        ok = s["result"] == "cover" and covers(s["cover"], n) and len(s["cover"]) <= 16
        rep.add(f"planted perturbed k=16 A={sorted(shifts)} N={n}", "cover", f"{s['result']} {s.get('cover')}", ok,
                time.time() - t0)


def control_checker_rejects(rep):
    ok_base = covers(WITNESS_1271, 1271)
    rep.add("checker accepts published 16-shift witness at N=1271", "accept", "accept" if ok_base else "reject", ok_base)
    rep.add("checker rejects published witness at N=1272", "reject", "accept" if covers(WITNESS_1271, 1272) else "reject",
            not covers(WITNESS_1271, 1272))
    for a in WITNESS_1271:
        reduced = [x for x in WITNESS_1271 if x != a]
        acc = covers(reduced, 1271)
        rep.add(f"checker rejects witness without {a}", "reject", "accept" if acc else "reject", not acc)
    for a in (279, 60, 0):
        changed = [x + 1 if x == a else x for x in WITNESS_1271]
        acc = covers(changed, 1271)
        rep.add(f"checker rejects witness with {a} -> {a + 1}", "reject", "accept" if acc else "reject", not acc)
    res = subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), "1271",
                          ",".join(str(x) for x in WITNESS_1271 if x != 279)], capture_output=True, text=True)
    rep.add("check_witness.py CLI exit code on a broken witness", "1", str(res.returncode), res.returncode == 1)


def control_broken(rep, kmax):
    disagreements = []
    for k in range(6, kmax + 1):
        m = PUBLISHED_M[k]
        r_cover, c, _, _, _ = decide(m, k, ["--broken"])
        if r_cover != "cover":
            disagreements.append(f"k={k} N={m} gives {r_cover}")
        r_none, _, _, _, _ = decide(m + 1, k, ["--broken"])
        if r_none != "none":
            disagreements.append(f"k={k} N={m + 1} gives {r_none}")
    rep.add("deliberately broken mod-3 bound (--broken) makes some M(k) control disagree", "at least one disagreement",
            "; ".join(disagreements) if disagreements else "no disagreement", len(disagreements) > 0)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--threads", type=int, default=int(os.environ.get("THREADS", "8")))
    ap.add_argument("--state", default=os.path.join(HERE, "state", "controls"))
    ap.add_argument("--skip-heavy", action="store_true")
    ap.add_argument("--skip-1271", action="store_true")
    ap.add_argument("--seed", type=int, default=20261230)
    args = ap.parse_args()
    os.makedirs(args.state, exist_ok=True)
    rep = Report(os.path.join(HERE, "controls_report.json"))
    t0 = time.time()
    found = {}
    control_checker_rejects(rep)
    control_brute(rep, 4, True)
    control_mk_single(rep, 13, found)
    control_flag_agreement(rep, 13, "--no-exclusion")
    control_flag_agreement(rep, 13, "--no-cross")
    control_pieces_vs_whole(rep, args.threads, args.state)
    control_broken(rep, 13)
    measures = {}
    if not args.skip_heavy:
        control_mk_driver(rep, [14, 15], args.threads, args.state, measures)
        for k in (14, 15):
            res = decide(PUBLISHED_M[k], k)
            if res[0] == "cover":
                found[k] = res[1]
        control_planted(rep, found, args.seed)
        control_planted_16(rep, args.threads, args.state, args.seed, 3)
        succeed = [1210, 1270] if args.skip_1271 else [1210, 1270, 1271]
        control_must_succeed(rep, succeed, args.threads, args.state)
    else:
        control_planted(rep, found, args.seed)
    with open(os.path.join(HERE, "controls_measures.json"), "w") as fh:
        json.dump(measures, fh, indent=1)
    print(f"controls: {len(rep.items)} run, {rep.failed} failed, {time.time() - t0:.1f}s", flush=True)
    sys.exit(1 if rep.failed else 0)


if __name__ == "__main__":
    main()
