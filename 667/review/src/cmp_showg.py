import sys
mine = [l.split() for l in open(sys.argv[1])]
blocks = open(sys.argv[2]).read().strip().split('\n\n')
assert len(blocks) == len(mine), (len(blocks), len(mine))
bad = 0
for b, m in zip(blocks, mine):
    lines = b.strip().split('\n')
    n, e = map(int, lines[1].split())
    nums = list(map(int, ' '.join(lines[2:]).split()))
    edges_showg = {(min(nums[i], nums[i+1]), max(nums[i], nums[i+1])) for i in range(0, len(nums), 2)}
    edges_mine = {tuple(map(int, x.split('-'))) for x in m[2:]}
    if int(m[1]) != n or edges_mine != edges_showg or len(edges_showg) != e:
        bad += 1
print("graphs", len(mine), "mismatches", bad)
