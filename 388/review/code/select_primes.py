import sys


def load(path):
    rows = []
    with open(path) as fh:
        for line in fh:
            p, c = line.split()
            rows.append((int(p), int(c)))
    return rows


def lowest(rows, lo, hi, count, exclude=()):
    pool = [(c / p, p) for p, c in rows if lo <= p < hi and p not in exclude]
    pool.sort()
    return sorted(p for _, p in pool[:count])


def main():
    keep_path, k, out1, out2 = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
    rows = [(p, c) for p, c in load(keep_path) if p > k]
    wheel = lowest(rows, 16000, 33000, 2)
    dense1 = lowest(rows, 65, 2101, 12)
    sparse1 = lowest(rows, k + 1, 8000, 60, exclude=set(dense1))
    dense2 = lowest(rows, 8000, 16000, 12)
    sparse2 = lowest(rows, 33000, 40001, 60)
    s1 = set(wheel) | set(dense1) | set(sparse1)
    s2 = set(dense2) | set(sparse2)
    assert not (s1 & s2)
    with open(out1, "w") as fh:
        fh.write(" ".join(map(str, wheel)) + "\n")
        fh.write(" ".join(map(str, [len(dense1)] + dense1)) + "\n")
        fh.write(" ".join(map(str, [len(sparse1)] + sparse1)) + "\n")
    with open(out2, "w") as fh:
        fh.write(" ".join(map(str, [len(dense2)] + dense2)) + "\n")
        fh.write(" ".join(map(str, [len(sparse2)] + sparse2)) + "\n")
    keep = dict(rows)
    prod1 = 1.0
    for p in wheel + dense1 + sparse1:
        prod1 *= keep[p] / p
    prod2 = 1.0
    for p in dense2 + sparse2:
        prod2 *= keep[p] / p
    print("k", k, "wheel", wheel, "density1 %.3e" % prod1, "density2 %.3e" % prod2)


if __name__ == "__main__":
    main()
