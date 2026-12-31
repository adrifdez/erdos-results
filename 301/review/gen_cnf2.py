import sys


def read_pool(path):
    lines = []
    with open(path) as fh:
        for raw in fh:
            toks = raw.split()
            if toks:
                lines.append(frozenset(int(t) for t in toks))
    return lines


def minimal_edges(edges):
    kept, masks = [], []
    for e in sorted(set(edges), key=len):
        m = sum(1 << v for v in e)
        if any(k & m == k for k in masks):
            continue
        masks.append(m)
        kept.append(e)
    return kept


class Totalizer:
    def __init__(self, k, next_var, clauses):
        self.cap = k + 1
        self.next_var = next_var
        self.clauses = clauses

    def fresh(self):
        v = self.next_var
        self.next_var += 1
        return v

    def build(self, xs):
        if len(xs) == 1:
            return [xs[0]]
        mid = len(xs) // 2
        left = self.build(xs[:mid])
        right = self.build(xs[mid:])
        m = min(self.cap, len(left) + len(right))
        out = [self.fresh() for _ in range(m)]
        for i in range(len(left) + 1):
            for j in range(len(right) + 1):
                if i + j == 0 or i + j > m:
                    continue
                c = [out[i + j - 1]]
                if i:
                    c.append(-left[i - 1])
                if j:
                    c.append(-right[j - 1])
                self.clauses.append(c)
        return out


def sequential_counter(xs, k, next_var, clauses):
    n = len(xs)
    s = [[0] * (k + 1) for _ in range(n)]
    for i in range(n - 1):
        for j in range(1, k + 1):
            s[i][j] = next_var
            next_var += 1
    clauses.append([-xs[0], s[0][1]])
    for j in range(2, k + 1):
        clauses.append([-s[0][j]])
    for i in range(1, n - 1):
        clauses.append([-xs[i], s[i][1]])
        clauses.append([-s[i - 1][1], s[i][1]])
        for j in range(2, k + 1):
            clauses.append([-xs[i], -s[i - 1][j - 1], s[i][j]])
            clauses.append([-s[i - 1][j], s[i][j]])
        clauses.append([-xs[i], -s[i - 1][k]])
    clauses.append([-xs[n - 1], -s[n - 2][k]])
    return next_var


def main():
    n_max, k, path, out, enc, minimal = (int(sys.argv[1]), int(sys.argv[2]), sys.argv[3],
                                         sys.argv[4], sys.argv[5], sys.argv[6] == 'min')
    pool = read_pool(path)
    if minimal:
        pool = minimal_edges(pool)
    verts = sorted({v for e in pool for v in e})
    assert all(1 <= v <= n_max for v in verts) and k >= 1 and len(verts) > k
    var_of = {v: i + 1 for i, v in enumerate(verts)}
    clauses = [sorted(var_of[v] for v in e) for e in pool]
    next_var = len(verts) + 1
    xs = [var_of[v] for v in verts]
    if enc == 'seq':
        next_var = sequential_counter(xs, k, next_var, clauses)
    else:
        tot = Totalizer(k, next_var, clauses)
        root = tot.build(xs)
        next_var = tot.next_var
        clauses.append([-root[k]])
    with open(out, 'w') as fh:
        fh.write(f"p cnf {next_var - 1} {len(clauses)}\n")
        for c in clauses:
            fh.write(' '.join(map(str, c)) + ' 0\n')
    with open(out + '.map', 'w') as fh:
        fh.write(' '.join(map(str, verts)) + '\n')
    print(f"vars {next_var - 1} clauses {len(clauses)} xvars {len(verts)} edges {len(pool)} k {k} enc {enc} minimal {minimal}")


if __name__ == '__main__':
    main()
