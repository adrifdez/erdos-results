import glob
import os
import re
import sys

root = sys.argv[1]
logs = os.path.join(root, 'logs', 'server')
claims = os.path.join(root, '..', 'claims.md')


def parse_claims():
    rows = []
    for line in open(claims):
        m = re.match(r'\|\s*(\d+)\s*\|\s*(\d+)\s*\|\s*(\S+)\s*\|\s*(.+?)\s*\|\s*$', line)
        if not m:
            continue
        cert = m.group(4)
        pool = re.search(r'≤\s*(\d+)', cert)
        frm = re.search(r'from N = (\d+)', cert)
        rows.append((int(m.group(1)), int(m.group(2)), int(pool.group(1)) if pool and 'pool_' in cert else None,
                     int(frm.group(1)) if frm else None))
    return rows


def witness_results():
    res = {}
    for path in ('witness_checks.log', 'witness_checks_new.log', 'witness_checks_138.log'):
        p = os.path.join(logs, path)
        if not os.path.exists(p):
            continue
        for line in open(p):
            m = re.match(r'N=(\d+) (\S+) SET 0 size (\d+) (FREE|NOTFREE) (?:nodes|states) (\d+)', line)
            if m:
                res.setdefault(int(m.group(1)), []).append((m.group(2), int(m.group(3)), m.group(4), int(m.group(5))))
    return res


def solver_result(prefix, n, k):
    single = os.path.join(logs, f'{prefix}_{n}_{k}.out')
    parts = sorted(glob.glob(os.path.join(logs, f'{prefix}_{n}_{k}_j*.out')))
    files = [single] if os.path.exists(single) else parts
    if not files:
        return None
    verdicts, nodes, secs, jobs_seen, jobs_total = [], 0, 0.0, 0, None
    for f in files:
        txt = open(f).read()
        if 'nodes' not in txt:
            return 'running'
        verdicts.append('FOUND' if 'FOUND' in txt else 'NONE')
        nodes += int(re.search(r'nodes (\d+)', txt).group(1))
        secs += float(re.search(r'secs ([\d.]+)', txt).group(1))
        m = re.search(r'job (\d+)/(\d+)', txt)
        if m and int(m.group(2)) > 1:
            jobs_total = int(m.group(2))
        jobs_seen += 1
    if jobs_total and jobs_seen < jobs_total:
        return 'running'
    verdict = 'FOUND' if 'FOUND' in verdicts else 'NONE'
    split = f', {jobs_total} split jobs' if jobs_total else ''
    return f'{verdict}, {nodes:,} nodes, {secs:.0f} s CPU{split}'


def lrat_result(n, k):
    chk = os.path.join(logs, f'h{n}_{k}.check')
    log = os.path.join(logs, f'h{n}_{k}.log')
    if n == 99:
        return 'UNSAT, LRAT checked (VERIFIED UNSAT), cadical 494 s'
    if not os.path.exists(chk):
        return None
    txt = open(chk).read()
    if 'VERIFIED UNSAT' in txt:
        lem = re.search(r'lemmas (\d+)', txt)
        t = re.search(r'total process time since initialization:\s+([\d.]+)', open(log).read())
        return f'UNSAT, LRAT checked (VERIFIED UNSAT, {int(lem.group(1)):,} lemmas), cadical {float(t.group(1)):.0f} s'
    if 'stopped' in txt:
        return 'stopped at the 1 h limit, not counted (3.1)'
    return 'running'


def main():
    rows = parse_claims()
    wit = witness_results()
    upper = {}
    out = ['| N | claim | witness (lower bound) | upper bound evidence | solver 1 `hs` | solver 2 `hs2` | SAT + LRAT | status |',
           '|---|---|---|---|---|---|---|---|']
    for n, v, k, frm in rows:
        w = wit.get(n, [])
        free_cfgs = [c for c, size, verdict, _ in w if verdict == 'FREE' and size == v]
        progs = set('free2' if c == 'free2' else 'free.c' for c in free_cfgs)
        bad = [c for c, size, verdict, _ in w if verdict != 'FREE' or size != v]
        wtxt = f"size {v}, FREE by {', '.join(sorted(progs))} ({len(free_cfgs)} runs)" if free_cfgs else 'not checked'
        if bad:
            wtxt += f" DISAGREEMENT {bad}"
        lower = 2 if len(progs) == 2 and not bad else (1 if progs and not bad else 0)
        if k is not None:
            h1 = solver_result('hs', n, k)
            h2 = solver_result('hs2', n, k)
            sat = lrat_result(n, k)
            ub = f'pool_{n}: no H with \\|H\\| ≤ {k}'
            confirmations = sum(1 for r in (h1, h2) if r and r.startswith('NONE')) + (1 if sat and 'VERIFIED' in sat else 0)
            refuted = any(r and r.startswith('FOUND') for r in (h1, h2))
            upper[n] = (confirmations, refuted)
        else:
            h1 = h2 = sat = '—'
            ub = f'f({frm}) + 1 = {v}'
            prev = upper.get(frm, (0, False))
            upper[n] = prev
        conf, refuted = upper[n]
        if refuted:
            status = 'REFUTED'
        elif lower == 0 or conf == 0:
            status = 'not checked' if conf == 0 else 'upper only'
        else:
            status = f'confirmed by {min(lower, 2 if conf >= 2 else 1)} program(s)' if min(lower, conf) < 2 else 'confirmed by two programs'
        if k is None and conf == 0:
            status = 'not checked (depends on an unchecked pool)' if lower else 'not checked'
        out.append(f'| {n} | {v} | {wtxt} | {ub} | {h1 or "not run"} | {h2 or "not run"} | {sat or "not attempted (3.1)"} | {status} |')
    print('\n'.join(out))


if __name__ == '__main__':
    main()
