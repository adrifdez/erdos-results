import sys, re
sys.path.insert(0, sys.argv[1])
from g6 import decode, encode
claims = [l.split() for l in open(sys.argv[2])]
logrows = [l.split() for l in open(sys.argv[3])]
cells = {(int(r[0]), int(r[1]), int(r[2])): int(r[3]) for r in claims}
rt = sum(encode(*decode(r[5])) == r[5] for r in claims)
print("roundtrip ok", rt, "of", len(claims))
info = []
for r in logrows:
    d = dict(x.split('=') for x in r if '=' in x)
    info.append({k: int(v) for k, v in d.items()})
viol = 0
checks = 0
for (p, q, m, N), W in zip([tuple(map(int, r[:4])) for r in claims], info):
    for (p2, q2, m2), N2 in cells.items():
        mp = W['min%d' % p2]
        if mp >= q2 and W['omega'] <= m2:
            checks += 1
            if W['n'] > N2 - 1:
                viol += 1
                print("VIOLATION witness", (p, q, m, N), "is (%d,%d)-dense K_%d-free on %d vertices but claim N=%d" % (p2, q2, m2 + 1, W['n'], N2))
print("applicable witness/cell pairs", checks, "violations", viol)
tight_n = sum(W['n'] == N - 1 for (p, q, m, N), W in zip([tuple(map(int, r[:4])) for r in claims], info))
tight_om = sum(W['omega'] == m for (p, q, m, N), W in zip([tuple(map(int, r[:4])) for r in claims], info))
print("witnesses with omega == m:", tight_om)
mono = 0
for (p, q, m), N in cells.items():
    for (p2, q2, m2), N2 in cells.items():
        if p2 >= p and q2 <= q and m2 >= m and (p, q, m) != (p2, q2, m2) and N2 < N:
            mono += 1
            print("MONOTONICITY VIOLATION", (p, q, m, N), (p2, q2, m2, N2))
        if p2 == p and q2 == q and m2 > m and N2 < N + (m2 - m):
            mono += 1
            print("STEP VIOLATION", (p, q, m, N), (p2, q2, m2, N2))
print("monotonicity violations", mono)
