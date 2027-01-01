import sys

claimed = {}
for line in open(sys.argv[1]):
    j, y, n = map(int, line.split())
    claimed[j] = (y, n)
mine = {}
for line in open(sys.argv[2]):
    if line.startswith("N "):
        _, j, y, n = line.split()
        mine[int(j)] = (int(y), int(n))
B = 2957807053316399
diff = 0
for j in range(1, 24):
    ok = claimed[j] == mine[j] and (B >> (23 - j)) == mine[j][0]
    diff += not ok
    print(j, mine[j][0], claimed[j][1], mine[j][1], "OK" if ok else "DIFF")
print("differences:", diff)
