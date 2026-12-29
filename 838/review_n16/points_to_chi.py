import sys
pts = [tuple(map(int, l.split())) for l in open(sys.argv[1]) if l.strip()]
n = len(pts)
out = []
for a in range(n):
    for b in range(a + 1, n):
        for c in range(b + 1, n):
            (ax, ay), (bx, by), (cx, cy) = pts[a], pts[b], pts[c]
            d = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
            assert d != 0
            out.append('1' if d > 0 else '0')
print(''.join(out))
