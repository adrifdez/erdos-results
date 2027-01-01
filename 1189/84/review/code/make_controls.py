import sys

lines = [l.split() for l in open(sys.argv[1]) if l.strip()]
sets = {f"k{len(t)}": [int(x.split(":")[0]) for x in t] for t in lines}
S = [3, 5, 6, 7, 9, 10, 14, 15, 16, 18, 20, 21, 24, 28, 30, 35, 36, 40, 42, 45, 48, 56, 60, 63, 70, 72, 80, 84]
out = sys.argv[2]
with open(f"{out}/ctl_full.txt", "w") as fh:
    for name in ("k26", "k27"):
        fh.write(" ".join(map(str, sets[name])) + "\n")
    fh.write(" ".join(map(str, S)) + "\n")
for name in ("k26", "k27"):
    with open(f"{out}/ctl_{name}_del.txt", "w") as fh:
        for s in sets[name]:
            fh.write(" ".join(str(m) for m in sets[name] if m != s) + "\n")
