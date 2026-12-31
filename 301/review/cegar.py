import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_cnf2 import Totalizer, minimal_edges

BIN = os.path.expanduser('~/ref301')


def write_cnf(pool, k, path):
    verts = sorted({v for e in pool for v in e})
    var_of = {v: i + 1 for i, v in enumerate(verts)}
    clauses = [sorted(var_of[v] for v in e) for e in pool]
    tot = Totalizer(k, len(verts) + 1, clauses)
    if k < len(verts):
        root = tot.build([var_of[v] for v in verts])
        clauses.append([-root[k]])
    with open(path, 'w') as fh:
        fh.write(f"p cnf {max(tot.next_var - 1, 1)} {len(clauses)}\n")
        for c in clauses:
            fh.write(' '.join(map(str, c)) + ' 0\n')
    return verts


def solve_hs(pool, k, n, tag):
    path = f"{tag}.pool"
    with open(path, 'w') as fh:
        for e in pool:
            fh.write(' '.join(map(str, sorted(e))) + '\n')
    r = subprocess.run([f"{BIN}/hs", str(n), str(k), path], capture_output=True, text=True)
    if r.returncode == 20:
        return None, 'UNSAT-hs'
    if r.returncode != 10 or 'verified yes' not in r.stdout:
        raise SystemExit(f"hs error {r.stdout}")
    line = r.stdout.splitlines()[0]
    hs = {int(t) for t in line.split(' H')[1].split()}
    assert all(e & hs for e in pool) and len(hs) <= k
    return hs, 'SAT'


def solve(pool, k, tag, prove, n=0, oracle='sat'):
    if not pool:
        return set(), 'SAT'
    if oracle == 'hs':
        return solve_hs(pool, k, n, tag)
    cnf = f"{tag}.cnf"
    verts = write_cnf(pool, k, cnf)
    if prove:
        fifo = f"{tag}.fifo"
        if os.path.exists(fifo):
            os.remove(fifo)
        os.mkfifo(fifo)
        chk = subprocess.Popen([f"{BIN}/lratcheck", cnf, fifo], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        res = subprocess.run(['cadical', '--lrat=true', '--binary=false', cnf, fifo], capture_output=True, text=True)
        chk_out = chk.communicate()[0]
        os.remove(fifo)
    else:
        res = subprocess.run(['cadical', '-q', cnf], capture_output=True, text=True)
        chk_out = ''
    if res.returncode == 20:
        if prove and 'VERIFIED UNSAT' not in chk_out:
            raise SystemExit(f"proof check failed: {chk_out}")
        return None, 'UNSAT-checked' if prove else 'UNSAT'
    if res.returncode != 10:
        raise SystemExit(f"cadical error {res.returncode}")
    model = set()
    for line in res.stdout.splitlines():
        if line.startswith('v'):
            model |= {int(t) for t in line.split()[1:] if int(t) > 0}
    hs = {verts[i - 1] for i in model if i <= len(verts)}
    assert all(e & hs for e in pool) and len(hs) <= k
    return hs, 'SAT'


def free_check(n, aset, tag, smooth):
    path = f"{tag}.set"
    with open(path, 'w') as fh:
        fh.write(' '.join(map(str, sorted(aset))) + '\n')
    out = subprocess.run([f"{BIN}/free", str(n), str(smooth), path, 'each'], capture_output=True, text=True, check=True).stdout
    rels = []
    for line in out.splitlines():
        t = line.split()
        if t[0] == 'REL':
            rels.append(frozenset(int(v) for v in t[2:]))
    return rels


def main():
    n0, n1, f_prev, tag, prove, smooth = (int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]),
                                          sys.argv[4], sys.argv[5] == 'prove', int(sys.argv[6]))
    oracle = sys.argv[7] if len(sys.argv) > 7 else 'sat'
    pool_in = sys.argv[8] if len(sys.argv) > 8 else None
    pool = set()
    if pool_in and os.path.exists(pool_in):
        for line in open(pool_in):
            if line.split():
                pool.add(frozenset(int(t) for t in line.split()))
    for n in range(n0, n1 + 1):
        t0 = time.time()
        target = f_prev + 1
        k = n - target
        iters = 0
        while True:
            iters += 1
            core = list(pool) if oracle == 'hs' else minimal_edges(pool)
            hs, verdict = solve(core, k, f"{tag}_{n}", prove, n, oracle)
            if hs is None:
                f_n = f_prev
                witness = None
                break
            aset = set(range(1, n + 1)) - hs
            rels = free_check(n, aset, f"{tag}_{n}", smooth)
            if not rels:
                f_n = target
                witness = sorted(aset)
                verdict = 'FREE-witness'
                break
            pool |= set(rels)
            with open(f"{tag}_progress.txt", 'a') as fh:
                fh.write(f"N {n} iter {iters} pool {len(pool)} added {len(rels)} t {time.time() - t0:.1f}\n")
        with open(f"{tag}_pool.txt", 'w') as fh:
            for e in sorted(pool, key=lambda e: (len(e), sorted(e))):
                fh.write(' '.join(map(str, sorted(e))) + '\n')
        print(f"N {n} f {f_n} via {verdict} iters {iters} pool {len(pool)} minimal {len(core)} secs {time.time() - t0:.1f}"
              + (f" witness {' '.join(map(str, witness))}" if witness else ''), flush=True)
        f_prev = f_n


if __name__ == '__main__':
    main()
