import argparse
import math
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sat_cubes


def verify_covering(pairs, L):
    covered = bytearray(L)
    for m, a in pairs:
        for x in range(a % m, L, m):
            covered[x] = 1
    return all(covered)


def parse_output(text):
    status = "UNKNOWN"
    model = []
    for line in text.splitlines():
        if line.startswith("s "):
            status = line[2:].strip()
        elif line.startswith("v "):
            model.extend(int(t) for t in line[2:].split() if t != "0")
    return status, model


def run_all(paths, par, limit, cadical):
    pending = list(paths)
    running = {}
    while pending or running:
        while pending and len(running) < par:
            path = pending.pop(0)
            out_path = path + ".out"
            fh = open(out_path, "w")
            proc = subprocess.Popen([cadical, "-q", path], stdout=fh, stderr=subprocess.DEVNULL)
            running[proc.pid] = (proc, path, out_path, fh, time.time())
        time.sleep(0.05)
        for pid in list(running):
            proc, path, out_path, fh, t0 = running[pid]
            rc = proc.poll()
            elapsed = time.time() - t0
            if rc is None and elapsed <= limit:
                continue
            if rc is None:
                proc.kill()
                proc.wait()
                fh.close()
                del running[pid]
                stop = yield path, "TIMEOUT", elapsed, []
            else:
                fh.close()
                del running[pid]
                status, model = parse_output(open(out_path).read())
                stop = yield path, status, elapsed, model
            os.remove(out_path)
            if stop:
                for proc2, path2, out2, fh2, _ in running.values():
                    proc2.kill()
                    proc2.wait()
                    fh2.close()
                    os.remove(out2)
                return


def default_cube_moduli(moduli, k):
    L = math.lcm(*moduli)
    f = sat_cubes.factorize(L)
    Q = math.prod(p ** e for p, e in f.items() if e >= 2)
    cands = [m for m in sorted(moduli) if Q > 1 and math.gcd(m, Q) > 1]
    a0 = [m for m in cands if Q % m == 0]
    rest = [m for m in cands if Q % m != 0]
    return (a0 + rest)[:k]


def solve(moduli, workdir, k, par, limit, cadical, rgs, break_mode):
    enc = sat_cubes.Encoder(moduli)
    enc.base(rgs, break_mode)
    cube_mods = default_cube_moduli(enc.moduli, k)
    cubes = sat_cubes.tree_cubes(enc.moduli, enc.L, cube_mods, break_mode=break_mode) if cube_mods else [[]]
    os.makedirs(workdir, exist_ok=True)
    jobs = []
    for idx, cube in enumerate(cubes):
        path = os.path.join(workdir, f"cube{idx}.cnf")
        enc.write(path, sat_cubes.cube_units(enc, cube))
        jobs.append((path, limit, cadical))
    t0 = time.time()
    statuses = {"SATISFIABLE": 0, "UNSATISFIABLE": 0}
    other = 0
    witness = None
    max_cube = 0.0
    sum_cube = 0.0
    per_cube = open(os.path.join(workdir, "per_cube.txt"), "w")
    gen = run_all([j[0] for j in jobs], par, limit, cadical)
    item = next(gen, None)
    while item is not None:
        path, status, secs, model = item
        max_cube = max(max_cube, secs)
        sum_cube += secs
        per_cube.write(f"{os.path.basename(path)} {status} {secs:.2f}\n")
        per_cube.flush()
        stop = False
        if status in statuses:
            statuses[status] += 1
        else:
            other += 1
        if status == "SATISFIABLE" and witness is None:
            true = set(l for l in model if l > 0)
            pairs = []
            for m in enc.moduli:
                chosen = [a for a in range(m) if enc.var[(m, a)] in true]
                pairs.append((m, chosen[0] if len(chosen) == 1 else -1))
            ok = all(a >= 0 for _, a in pairs) and verify_covering(pairs, enc.L)
            witness = (ok, pairs)
            stop = True
        try:
            item = gen.send(stop)
        except StopIteration:
            item = None
    wall = time.time() - t0
    per_cube.close()
    for j in jobs:
        try:
            os.remove(j[0])
        except OSError:
            pass
    if witness is not None:
        ok, pairs = witness
        verdict = "COVERS"
        extra = f" verified={'yes' if ok else 'NO'} witness=" + " ".join(f"{m}:{a}" for m, a in pairs)
    elif other:
        verdict = "UNDECIDED"
        extra = ""
    else:
        verdict = "NOCOVER"
        extra = ""
    cube_desc = ",".join(map(str, cube_mods))
    return f"result={verdict} cubes={len(cubes)} cube_moduli={cube_desc} unsat={statuses['UNSATISFIABLE']} other={other} max_cube={max_cube:.1f}s cpu_sum={sum_cube:.1f}s wall={wall:.1f}s{extra}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("instances")
    ap.add_argument("workroot")
    ap.add_argument("--k", type=int, default=5)
    ap.add_argument("--par", type=int, default=4)
    ap.add_argument("--limit", type=float, default=3600)
    ap.add_argument("--cadical", default="cadical")
    ap.add_argument("--rgs", default="auto")
    ap.add_argument("--break", dest="break_mode", type=int, default=0)
    args = ap.parse_args()
    for n, line in enumerate(open(args.instances)):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        moduli = [int(x) for x in line.split()]
        L = math.lcm(*moduli)
        f = sat_cubes.factorize(L)
        if args.rgs == "auto":
            rgs = [p for p, e in f.items() if e == 1]
        else:
            rgs = [int(x) for x in args.rgs.split(",") if x]
        res = solve(moduli, os.path.join(args.workroot, f"i{n}"), args.k, args.par, args.limit, args.cadical, rgs, args.break_mode)
        print(f"{res} L={L} | {line}", flush=True)


if __name__ == "__main__":
    main()
