import sys
from fractions import Fraction

n = int(sys.argv[1])
sets = [set(int(t) for t in line.split()) for line in open(sys.argv[2]) if line.strip()]
ok = 0
bad = 0
for line in open(sys.argv[3]):
    t = line.split()
    if t[0] != 'REL':
        continue
    idx, a, bs = int(t[1]), int(t[2]), [int(v) for v in t[3:]]
    rel = [a] + bs
    good = (len(set(rel)) == len(rel) and len(rel) >= 3 and all(1 <= v <= n for v in rel)
            and all(v in sets[idx] for v in rel) and min(rel) == a
            and Fraction(1, a) == sum(Fraction(1, b) for b in bs))
    ok += good
    bad += not good
print(f"verified {ok} bad {bad}")
