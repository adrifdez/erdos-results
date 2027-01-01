import sys
import os
import json
import time
import argparse
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))


def done(path):
    if not os.path.exists(path):
        return False
    with open(path) as fh:
        return "DONE" in fh.read().split()


def run_to(cmd, path):
    tmp = path + ".part"
    with open(tmp, "w") as fh:
        subprocess.run(cmd, stdout=fh, check=True)
    os.replace(tmp, path)


def stat_fields(path):
    with open(path) as fh:
        for line in fh:
            if line.startswith("STAT"):
                return dict(p.split("=", 1) for p in line.split()[1:] if "=" in p)
    raise RuntimeError("no STAT in " + path)


def collect(paths, tag):
    rows = []
    for p in paths:
        with open(p) as fh:
            for line in fh:
                parts = line.split()
                if parts and parts[0] == tag:
                    rows.append(line.strip())
    return rows


def log(msg, fh):
    line = time.strftime("%Y-%m-%d %H:%M:%S ") + msg
    print(line, flush=True)
    fh.write(line + "\n")
    fh.flush()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("k", type=int)
    ap.add_argument("x1", type=int)
    ap.add_argument("--threads", type=int, default=2)
    ap.add_argument("--sieve1", action="store_true")
    ap.add_argument("--sieve2", action="store_true")
    ap.add_argument("--lloop1", action="store_true")
    ap.add_argument("--lloop2", action="store_true")
    ap.add_argument("--unrestricted", action="store_true")
    ap.add_argument("--s1chunks", type=int, default=64)
    ap.add_argument("--s2chunks", type=int, default=64)
    ap.add_argument("--lchunks", type=int, default=64)
    ap.add_argument("--primes1", default=None)
    ap.add_argument("--primes2", default=None)
    ap.add_argument("--tag", default="")
    args = ap.parse_args()
    k, x1, th = args.k, args.x1, args.threads
    root = os.path.dirname(HERE)
    rundir = os.path.join(root, "runs", "k%d%s" % (k, args.tag))
    os.makedirs(rundir, exist_ok=True)
    logfh = open(os.path.join(rundir, "driver.log"), "a")
    t_start = time.time()
    log("start k=%d x1=%d threads=%d args=%s" % (k, x1, th, vars(args)), logfh)
    params_path = os.path.join(rundir, "params.json")
    if not os.path.exists(params_path):
        subprocess.run(["python3", os.path.join(HERE, "certify.py"), str(k), str(x1), params_path], stdout=subprocess.DEVNULL, check=True)
    prm = json.load(open(params_path))
    assert prm["x1"] == x1 and prm["k"] == k
    log("params X1=%d N_lo=%s N_hi=%s W=%s e=%d r0=%d l_min=%d l_max=%d certified=%s" % (
        prm["X1"], prm["N_lo"], prm["N_hi"], prm["W"], prm["e"], prm["r0"], prm["l_min"], prm["l_max"], prm["all_certified"]), logfh)
    if not prm["all_certified"]:
        log("certificate failed; stopping", logfh)
        sys.exit(3)
    summary = {"k": k, "x1": x1, "X1": prm["X1"]}
    primes1 = args.primes1 or os.path.join(root, "data", "primes1_%d.txt" % k)
    primes2 = args.primes2 or os.path.join(root, "data", "primes2_%d.txt" % k)

    if args.sieve1:
        t0 = time.time()
        probe = os.path.join(rundir, "s1_probe.out")
        run_to([os.path.join(HERE, "sieve1"), str(k), "1", "1", primes1, "0", "0", "1"], probe)
        na = int(stat_fields(probe)["na"])
        step = -(-na // args.s1chunks)
        paths = []
        covered = []
        for c0 in range(0, na, step):
            c1 = min(na, c0 + step)
            path = os.path.join(rundir, "s1_%06d_%06d.out" % (c0, c1))
            if not done(path):
                run_to([os.path.join(HERE, "sieve1"), str(k), "1", str(x1), primes1, str(c0), str(c1), str(th)], path)
                log("sieve1 chunk %d..%d of %d done" % (c0, c1, na), logfh)
            st = stat_fields(path)
            covered.append(tuple(int(v) for v in st["chunk"].split("..")))
            paths.append(path)
        covered.sort()
        assert covered[0][0] == 0 and covered[-1][1] == na
        assert all(covered[i][1] == covered[i + 1][0] for i in range(len(covered) - 1))
        bits = sum(int(stat_fields(p)["bits"]) for p in paths)
        surv = collect(paths, "S")
        spath = os.path.join(rundir, "s1_survivors.txt")
        with open(spath, "w") as fh:
            fh.write("\n".join(surv) + ("\n" if surv else ""))
        chk = subprocess.run(["python3", os.path.join(HERE, "exact_check.py"), "survivors", str(k), spath], capture_output=True, text=True, check=True).stdout.strip()
        summary["sieve1"] = {"chunks": len(paths), "na": na, "bits": bits, "survivors": len(surv), "exact": chk, "seconds": round(time.time() - t0, 1)}
        log("sieve1 %s" % summary["sieve1"], logfh)

    if args.sieve2:
        t0 = time.time()
        step = -(-x1 // args.s2chunks)
        paths = []
        spans = []
        for a in range(1, x1 + 1, step):
            b = min(x1, a + step - 1)
            path = os.path.join(rundir, "s2_%015d_%015d.out" % (a, b))
            if not done(path):
                run_to([os.path.join(HERE, "sieve2"), str(k), str(a), str(b), primes2, str(th)], path)
                log("sieve2 chunk %d..%d done" % (a, b), logfh)
            st = stat_fields(path)
            spans.append((int(st["x_lo"]), int(st["x_hi"]), int(st["bits"])))
            paths.append(path)
        spans.sort()
        assert spans[0][0] == 1 and spans[-1][1] == x1
        assert all(spans[i][1] + 1 == spans[i + 1][0] for i in range(len(spans) - 1))
        assert all(s[2] == s[1] - s[0] + 1 for s in spans)
        surv = collect(paths, "S")
        spath = os.path.join(rundir, "s2_survivors.txt")
        with open(spath, "w") as fh:
            fh.write("\n".join(surv) + ("\n" if surv else ""))
        chk = subprocess.run(["python3", os.path.join(HERE, "exact_check.py"), "survivors", str(k), spath], capture_output=True, text=True, check=True).stdout.strip()
        summary["sieve2"] = {"chunks": len(paths), "bits": sum(s[2] for s in spans), "survivors": len(surv), "exact": chk, "seconds": round(time.time() - t0, 1)}
        log("sieve2 %s" % summary["sieve2"], logfh)

    def lranges(lo, hi, mod, nchunks):
        if hi < lo:
            return []
        count = (hi - lo) // mod + 1
        per = -(-count // nchunks)
        out = []
        i = 0
        while i < count:
            j = min(count, i + per)
            out.append((lo + i * mod, lo + (j - 1) * mod))
            i = j
        return out

    def run_lloop(name, lo, hi, e, r0, parallel_python):
        t0 = time.time()
        mod = 1 << e
        ranges = lranges(lo, hi, mod, args.lchunks)
        paths = [os.path.join(rundir, "%s_%020d_%020d.out" % (name, a, b)) for a, b in ranges]
        if parallel_python:
            todo = [(a, b, p) for (a, b), p in zip(ranges, paths) if not done(p)]
            while todo:
                batch, todo = todo[:th], todo[th:]
                procs = []
                for a, b, p in batch:
                    fh = open(p + ".part", "w")
                    procs.append((subprocess.Popen(["python3", os.path.join(HERE, "lloop2.py"), prm["N_lo"], prm["N_hi"], str(r0), str(e), str(a), str(b)], stdout=fh), fh, p))
                for pr, fh, p in procs:
                    if pr.wait() != 0:
                        raise RuntimeError("lloop2 failed")
                    fh.close()
                    os.replace(p + ".part", p)
                log("%s batch done, %d chunks left" % (name, len(todo)), logfh)
        else:
            for (a, b), p in zip(ranges, paths):
                if not done(p):
                    run_to([os.path.join(HERE, "lloop1"), prm["N_lo"], prm["N_hi"], str(r0), str(e), str(a), str(b), str(th)], p)
                    log("%s chunk %d..%d done" % (name, a, b), logfh)
        tested = 0
        prev_last = None
        for (a, b), p in zip(ranges, paths):
            st = stat_fields(p)
            assert int(st["first"]) == a and int(st["last"]) == b
            if prev_last is not None:
                assert a == prev_last + mod
            prev_last = b
            tested += int(st["tested"])
        expected = (hi - lo) // mod + 1 if hi >= lo else 0
        assert tested == expected
        hits = collect(paths, "H")
        hpath = os.path.join(rundir, "%s_hits.txt" % name)
        with open(hpath, "w") as fh:
            fh.write("\n".join(hits) + ("\n" if hits else ""))
        res = {"l_first": lo, "l_last": prev_last, "tested": tested, "hits": len(hits), "seconds": round(time.time() - t0, 1)}
        log("%s %s" % (name, res), logfh)
        return res, hpath

    if int(prm["N_hi"]) < int(prm["N_lo"]):
        summary["window"] = "empty: N_hi < N_lo, no X >= X1 possible"
        log(summary["window"], logfh)
        args.lloop1 = args.lloop2 = args.unrestricted = False
    mod = 1 << prm["e"]
    l_lo = prm["l_min"]
    l_hi = l_lo + ((prm["l_max"] - l_lo) // mod) * mod if prm["l_max"] >= l_lo else l_lo - mod
    if args.lloop1:
        res, hpath = run_lloop("L1", l_lo, l_hi, prm["e"], prm["r0"], False)
        res["exact"] = subprocess.run(["python3", os.path.join(HERE, "exact_check.py"), "hits", params_path, hpath], capture_output=True, text=True, check=True).stdout.strip().splitlines()
        summary["lloop1"] = res
    if args.lloop2:
        res, hpath = run_lloop("L2", l_lo, l_hi, prm["e"], prm["r0"], True)
        summary["lloop2"] = res
        h1 = set(open(os.path.join(rundir, "L1_hits.txt")).read().split("\n")) - {""} if args.lloop1 else None
        h2 = set(open(hpath).read().split("\n")) - {""}
        summary["lloop1_equals_lloop2"] = (h1 == h2) if h1 is not None else None
    if args.unrestricted:
        res, hpath = run_lloop("U1", 1, prm["l_max"] + 1, 0, 0, False)
        uniq = set()
        for line in open(hpath):
            parts = line.split()
            if parts:
                uniq.add((int(parts[1]), int(parts[2])))
        X1 = prm["X1"]
        res["hits_all"] = len(uniq)
        res["hits_odd_X"] = sum(1 for l, X in uniq if X % 2 == 1)
        res["hits_X_ge_X1"] = sum(1 for l, X in uniq if X >= X1)
        res["hits_odd_X_ge_X1"] = sum(1 for l, X in uniq if X % 2 == 1 and X >= X1)
        res["hits_in_class"] = sum(1 for l, X in uniq if (l - prm["r0"]) % mod == 0)
        exact_out = subprocess.run(["python3", os.path.join(HERE, "exact_check.py"), "hits", params_path, hpath, "any"], capture_output=True, text=True, check=True).stdout
        with open(os.path.join(rundir, "U1_exact.txt"), "w") as fh:
            fh.write(exact_out)
        res["exact_last_line"] = exact_out.strip().splitlines()[-1]
        summary["unrestricted"] = res
    summary["total_seconds"] = round(time.time() - t_start, 1)
    with open(os.path.join(rundir, "summary.json"), "w") as fh:
        json.dump(summary, fh, indent=1)
    log("summary %s" % json.dumps(summary), logfh)
    log("FINISHED", logfh)


if __name__ == "__main__":
    main()
