import sys
from fractions import Fraction


def parse(path):
    out = []
    with open(path) as fh:
        for raw in fh:
            toks = raw.replace(',', ' ').split()
            if toks:
                out.append([int(t) for t in toks])
    return out


def is_relation(line, n):
    if len(line) < 3 or len(set(line)) != len(line):
        return False
    if min(line) < 1 or max(line) > n:
        return False
    a = min(line)
    return Fraction(1, a) == sum(Fraction(1, b) for b in line if b != a)


def main():
    n = int(sys.argv[1])
    lines = parse(sys.argv[2])
    bad = [i for i, line in enumerate(lines) if not is_relation(line, n)]
    keys = [tuple(sorted(line)) for line in lines]
    dup = len(keys) - len(set(keys))
    verts = sorted({v for line in lines for v in line})
    sizes = [len(line) for line in lines]
    print(f"N {n} lines {len(lines)} invalid {len(bad)} duplicates {dup} "
          f"vertices {len(verts)} minsize {min(sizes) if sizes else 0} maxsize {max(sizes) if sizes else 0}")
    for i in bad[:20]:
        print("INVALID line", i + 1, lines[i])


if __name__ == '__main__':
    main()
