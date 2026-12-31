import sys
from collections import Counter


def read_pool(path):
    out = []
    with open(path) as fh:
        for raw in fh:
            toks = raw.split()
            if toks:
                out.append(frozenset(int(t) for t in toks))
    return out


def minimal_edges(edges):
    edges = sorted(set(edges), key=len)
    kept = []
    masks = []
    for e in edges:
        m = 0
        for v in e:
            m |= 1 << v
        if any(k & m == k for k in masks):
            continue
        masks.append(m)
        kept.append(e)
    return kept


def main():
    pool = read_pool(sys.argv[1])
    mins = minimal_edges(pool)
    verts = sorted({v for e in pool for v in e})
    print("lines", len(pool), "minimal", len(mins), "vertices", len(verts))
    print("sizes", sorted(Counter(len(e) for e in mins).items()))
    print("verts", ' '.join(map(str, verts)))
    if len(sys.argv) > 2:
        with open(sys.argv[2], 'w') as fh:
            for e in mins:
                fh.write(' '.join(map(str, sorted(e))) + '\n')


if __name__ == '__main__':
    main()
