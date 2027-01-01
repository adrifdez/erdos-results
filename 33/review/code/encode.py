import sys

def q_lower_table(path, k):
    a = {}
    if path:
        for line in open(path):
            if line.startswith("#") or not line.strip():
                continue
            j, v = map(int, line.split()[:2])
            if j < k:
                a[j] = v
    m = 0
    while m + 1 in a:
        m += 1
    def q_lower(t):
        if t < 0:
            return 0
        for j in range(1, m + 1):
            if a[j] >= t:
                return j
        return m + 1
    return q_lower

def encode(n, k, table, out):
    q_lower = q_lower_table(table, k)
    clauses = []
    x = lambda d: d + 1
    next_var = n + 2
    for y in range(n + 1):
        clauses.append([x(y - j * j) for j in range(0, int(y ** 0.5) + 1) if j * j <= y])
    order = list(range(n, -1, -1))
    s = {}
    for idx, d in enumerate(order):
        for j in range(1, min(idx + 1, k + 1) + 1):
            s[(idx, j)] = next_var
            next_var += 1
    for idx, d in enumerate(order):
        top = min(idx + 1, k + 1)
        clauses.append([-x(d), s[(idx, 1)]])
        if idx > 0:
            for j in range(1, min(idx, k + 1) + 1):
                clauses.append([-s[(idx - 1, j)], s[(idx, j)]])
                if j + 1 <= top:
                    clauses.append([-s[(idx - 1, j)], -x(d), s[(idx, j + 1)]])
        clauses.append([-s[(idx, top)]] if top == k + 1 else [])
        if table:
            allowed = k - q_lower(d - 1)
            if allowed + 1 <= top:
                clauses.append([-s[(idx, allowed + 1)]])
    clauses = [c for c in clauses if c]
    with open(out, "w") as f:
        f.write(f"p cnf {next_var - 1} {len(clauses)}\n")
        for c in clauses:
            f.write(" ".join(map(str, c)) + " 0\n")

if __name__ == "__main__":
    n, k = int(sys.argv[1]), int(sys.argv[2])
    table = sys.argv[4] if len(sys.argv) > 4 and sys.argv[4] != "-" else None
    encode(n, k, table, sys.argv[3])
