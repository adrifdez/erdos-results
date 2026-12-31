import re
import sys


def parse_claims(path):
    rows = []
    for line in open(path):
        m = re.match(r'\|\s*(\d+)\s*\|\s*(\d+)\s*\|\s*(\S+)\s*\|\s*(.+?)\s*\|\s*$', line)
        if not m:
            continue
        n, val, wit, cert = int(m.group(1)), int(m.group(2)), m.group(3), m.group(4)
        pool = re.search(r'pool_(\d+)\.txt.*?\|H\\?\|\s*≤\s*(\d+)', cert)
        frm = re.search(r'from N = (\d+)', cert)
        rows.append({'n': n, 'val': val, 'witness': wit,
                     'pool_k': int(pool.group(2)) if pool else None,
                     'from': int(frm.group(1)) if frm else None})
    return rows


def main():
    rows = parse_claims(sys.argv[1])
    witness_ok = {}
    for line in open(sys.argv[2]):
        n, size, verdict = line.split()
        witness_ok[int(n)] = (int(size), verdict)
    pool_none = {}
    for line in open(sys.argv[3]):
        n, k, verdict = line.split()
        pool_none[int(n)] = (int(k), verdict)
    upper = {}
    all_ok = True
    for r in sorted(rows, key=lambda r: r['n']):
        n, v = r['n'], r['val']
        notes = []
        size, verdict = witness_ok.get(n, (None, 'MISSING'))
        lower_ok = verdict == 'FREE' and size == v
        if r['pool_k'] is not None:
            k, pv = pool_none.get(n, (None, 'MISSING'))
            expected_k = n - v - 1
            up_ok = pv == 'NONE' and k == r['pool_k'] == expected_k
            notes.append(f"pool: no H of size <= {k} ({pv}); needed k = N - value - 1 = {expected_k}")
            if up_ok:
                upper[n] = v
        else:
            prev = r['from']
            up_ok = prev == n - 1 and upper.get(prev) is not None and upper[prev] + 1 == v
            notes.append(f"from f({prev}) <= {upper.get(prev)}, so f({n}) <= {upper[prev] + 1 if upper.get(prev) is not None else None}")
            if up_ok:
                upper[n] = v
        ok = lower_ok and up_ok
        all_ok &= ok
        print(f"N {n}: claimed {v}; witness size {size} {verdict}; {'; '.join(notes)} -> {'EXACT' if ok else 'NOT ESTABLISHED'}")
    print('ALL ESTABLISHED' if all_ok else 'SOME NOT ESTABLISHED')


if __name__ == '__main__':
    main()
