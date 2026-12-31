import sys

data = sys.argv[1]
for n in [int(x) for x in sys.argv[2:]] or [99, 102, 104, 105, 108, 114, 117, 119]:
    w = set(int(t) for t in open(f"{data}/witness_{n}.txt").read().split())
    inside = 0
    total = 0
    for line in open(f"{data}/pool_{n}.txt"):
        e = set(int(t) for t in line.split())
        if e:
            total += 1
            inside += e <= w
    print(f"N {n} witness {len(w)} complement {n - len(w)} pool {total} lines_inside_witness {inside}")
