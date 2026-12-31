import sys

n = int(sys.argv[1])
w = [int(t) for t in open(sys.argv[2]).read().split()]
ws = set(w)
for x in range(1, n + 1):
    if x not in ws:
        print(' '.join(map(str, sorted(ws | {x}))))
