import sys


def read_pool(path):
    lines = []
    with open(path) as fh:
        for raw in fh:
            toks = raw.split()
            if toks:
                lines.append(sorted({int(t) for t in toks}))
    return lines


def sequential_counter(xs, k, next_var, clauses):
    n = len(xs)
    if k == 0:
        for x in xs:
            clauses.append([-x])
        return next_var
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
    n_max = int(sys.argv[1])
    k = int(sys.argv[2])
    pool = read_pool(sys.argv[3])
    out = sys.argv[4]
    verts = sorted({v for line in pool for v in line})
    assert all(1 <= v <= n_max for v in verts)
    var_of = {v: i + 1 for i, v in enumerate(verts)}
    clauses = [[var_of[v] for v in line] for line in pool]
    next_var = len(verts) + 1
    next_var = sequential_counter([var_of[v] for v in verts], k, next_var, clauses)
    with open(out, 'w') as fh:
        fh.write(f"p cnf {next_var - 1} {len(clauses)}\n")
        for c in clauses:
            fh.write(' '.join(map(str, c)) + ' 0\n')
    with open(out + '.map', 'w') as fh:
        fh.write(' '.join(map(str, verts)) + '\n')
    print(f"vars {next_var - 1} clauses {len(clauses)} xvars {len(verts)} edges {len(pool)} k {k}")


if __name__ == '__main__':
    main()
