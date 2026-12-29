import sys


def read_varint(data, pos):
    value, shift = 0, 0
    while True:
        byte = data[pos]
        pos += 1
        value |= (byte & 127) << shift
        if byte < 128:
            return value, pos
        shift += 7


def write_varint(value):
    out = bytearray()
    while value >= 128:
        out.append((value & 127) | 128)
        value >>= 7
    out.append(value)
    return bytes(out)


def unzigzag(z):
    return -((z + 1) // 2) if z & 1 else z // 2


def skip_node(data, pos):
    size, pos = read_varint(data, pos)
    colours, pos = read_varint(data, pos)
    if colours:
        pos += size * (1 if colours <= 255 else 2)
    children, pos = read_varint(data, pos)
    for _ in range(children):
        pos = skip_node(data, pos)
    return pos


def parse(data):
    assert data[:4] == b"P352"
    pos = 4
    n, pos = read_varint(data, pos)
    assert data[pos] == ord("B")
    bx, pos = read_varint(data, pos + 1)
    by, pos = read_varint(data, pos)
    branches = []
    while data[pos] != ord("E"):
        start = pos
        tag = chr(data[pos])
        pos += 1
        high = None
        if tag == "H":
            hx, pos = read_varint(data, pos)
            hy, pos = read_varint(data, pos)
            high = (unzigzag(hx), unzigzag(hy))
        t_start = pos
        t, pos = read_varint(data, pos)
        node_start = pos
        pos = skip_node(data, pos)
        branches.append(dict(tag=tag, high=high, t=t, start=start, t_start=t_start, node_start=node_start, end=pos))
    return n, (bx, by), branches


def avoids(n, p, q, r):
    area2 = abs((q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0]))
    longest = max((p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2, (p[0] - r[0]) ** 2 + (p[1] - r[1]) ** 2,
                  (q[0] - r[0]) ** 2 + (q[1] - r[1]) ** 2)
    return (area2 - 2 * n) ** 2 > 4 * longest


def low_pool(n, b):
    d2 = b[0] ** 2 + b[1] ** 2
    pool = []
    for x in range(-n, n + 1):
        for y in range(-n, n + 1):
            q = (x, y)
            if q in ((0, 0), b):
                continue
            if x * x + y * y > d2 or (x - b[0]) ** 2 + (y - b[1]) ** 2 > d2:
                continue
            if avoids(n, (0, 0), b, q) and abs(b[0] * y - b[1] * x) < 2 * n:
                pool.append(q)
    return sorted(pool), d2


def merge_colour(data):
    n, b, branches = parse(data)
    low = branches[0]
    assert low["tag"] == "L"
    pool, d2 = low_pool(n, b)
    pos = low["node_start"]
    size, pos = read_varint(data, pos)
    colours, pos = read_varint(data, pos)
    assert size == len(pool) and 0 < colours <= 255
    missing = low["t"] - 2
    for i in range(size):
        for j in range(i + 1, size):
            ci, cj = data[pos + i], data[pos + j]
            if ci == cj or ci >= missing or cj >= missing:
                continue
            u, w = pool[i], pool[j]
            linked = (u[0] - w[0]) ** 2 + (u[1] - w[1]) ** 2 <= d2 and avoids(n, (0, 0), u, w) and avoids(n, b, u, w)
            if linked:
                out = bytearray(data)
                out[pos + i] = cj
                print(f"vertex {u} recoloured {ci} -> {cj}, same colour as linked vertex {w}")
                return bytes(out)
    raise SystemExit("no suitable pair")


def find_branch(branches, which):
    for br in branches:
        if which == "L" and br["tag"] == "L":
            return br
        if which != "L" and br["high"] == which:
            return br
    raise SystemExit(f"branch {which} not found")


def main():
    op, src, dst = sys.argv[1:4]
    data = open(src, "rb").read()
    if op == "truncate":
        out = data[: len(data) // 2]
    elif op == "drop-first-high":
        _, _, branches = parse(data)
        br = next(b for b in branches if b["tag"] == "H")
        out = data[: br["start"]] + data[br["end"]:]
        print(f"removed branch H={br['high']}")
    elif op == "lower-t":
        _, _, branches = parse(data)
        which = "L" if sys.argv[4] == "L" else tuple(int(v) for v in sys.argv[4].split(","))
        br = find_branch(branches, which)
        out = data[: br["t_start"]] + write_varint(br["t"] - 1) + data[br["node_start"]:]
        print(f"branch {which}: t {br['t']} -> {br['t'] - 1}")
    elif op == "merge-colour":
        out = merge_colour(data)
    else:
        raise SystemExit("unknown operation")
    open(dst, "wb").write(out)


if __name__ == "__main__":
    main()
