import os
import random
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_cnf2 import Totalizer

BIN = os.path.expanduser('~/ref301')


def hs_decide(n, k, path):
    r = subprocess.run([f"{BIN}/{os.environ.get('HS_BIN', 'hs')}", str(n), str(k), path], capture_output=True, text=True)
    assert r.returncode in (10, 20), r.stdout
    if r.returncode == 10:
        assert 'verified yes' in r.stdout
    return r.returncode == 10


def sat_decide(edges, k, path):
    verts = sorted({v for e in edges for v in e})
    var_of = {v: i + 1 for i, v in enumerate(verts)}
    clauses = [sorted(var_of[v] for v in e) for e in edges]
    tot = Totalizer(k, len(verts) + 1, clauses)
    if k < len(verts):
        root = tot.build([var_of[v] for v in verts])
        clauses.append([-root[k]])
    with open(path, 'w') as fh:
        fh.write(f"p cnf {tot.next_var - 1} {len(clauses)}\n")
        for c in clauses:
            fh.write(' '.join(map(str, c)) + ' 0\n')
    r = subprocess.run(['cadical', '-q', path], capture_output=True, text=True)
    assert r.returncode in (10, 20)
    return r.returncode == 10


def brute_min(edges, verts):
    best = len(verts)
    masks = [sum(1 << verts.index(v) for v in e) for e in edges]
    for h in range(1 << len(verts)):
        c = bin(h).count('1')
        if c < best and all(m & h for m in masks):
            best = c
    return best


def write(edges, path):
    with open(path, 'w') as fh:
        for e in edges:
            fh.write(' '.join(map(str, sorted(e))) + '\n')


def main():
    rng = random.Random(20261231)
    mism = 0
    for t in range(150):
        nv = rng.randint(6, 14)
        verts = list(range(1, nv + 1))
        edges = [frozenset(rng.sample(verts, rng.randint(1, min(5, nv)))) for _ in range(rng.randint(1, 25))]
        write(edges, 'ctl.pool')
        b = brute_min(edges, sorted({v for e in edges for v in e}))
        ok = (b == 0 or not hs_decide(nv, b - 1, 'ctl.pool')) and hs_decide(nv, b, 'ctl.pool')
        mism += not ok
    print('tiny random hypergraphs vs brute force: 150 cases, mismatches', mism, flush=True)
    for src in sys.argv[1:]:
        n = int(src.split('_')[-1].split('.')[0])
        lines = [frozenset(int(x) for x in l.split()) for l in open(src) if l.split()]
        mism = 0
        cases = 0
        for t in range(40):
            sub = rng.sample(lines, rng.randint(20, 400))
            write(sub, 'ctl.pool')
            k = 0
            while not hs_decide(n, k, 'ctl.pool'):
                k += 1
            ok = sat_decide(sub, k, 'ctl.cnf') and (k == 0 or not sat_decide(sub, k - 1, 'ctl.cnf'))
            mism += not ok
            cases += 1
        print(f'{src}: {cases} random sub-pools, hs minimum vs cadical, mismatches {mism}', flush=True)


if __name__ == '__main__':
    main()
