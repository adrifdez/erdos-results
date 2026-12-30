import glob
import re

main = {29: set(), 30: set()}
for n in (29, 30):
    for p in glob.glob(f"data/main/n{n}_t68_c*.def"):
        main[n].update(int(l) for l in open(p) if l.strip())
total_windows = 0
for log in sorted(glob.glob("data/brute29/*.log")):
    d = dict(kv.split("=") for kv in open(log).read().split() if "=" in kv)
    n, t, lo, hi = int(d["n"]), int(d["t"]), int(d["lo"]), int(d["hi"])
    found = {int(l) for l in open(log[:-4] + ".def") if l.strip()}
    expected = {a for a in main[n] if lo <= a < hi} if t == 68 else set()
    total_windows += hi - lo
    print(f"n={n} t={t} range=[{lo},{hi}) brute={len(found)} expected={len(expected)} identical={found == expected}")
print(f"total_windows={total_windows}")
