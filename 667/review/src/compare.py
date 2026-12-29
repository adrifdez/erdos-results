import sys, glob, re
claims = {}
for l in open(sys.argv[1]):
    r = l.split()
    claims[(int(r[0]), int(r[1]), int(r[2]))] = (int(r[3]), int(r[4]))
res = {}
for f in glob.glob(sys.argv[2] + '/levels_*.log'):
    txt = open(f).read()
    mm = re.search(r'RESULT p=(\d+) q=(\d+) m=(\d+) N=(\d+) count_at_N-1=(\d+)', txt)
    if mm:
        p, q, m, N, c = map(int, mm.groups())
        res[(p, q, m)] = (N, c)
agree = dis = 0
for k in sorted(res):
    if k in claims:
        ok = claims[k] == res[k]
        agree += ok
        dis += not ok
        print(*k, 'claim', *claims[k], 'mine', *res[k], 'AGREE' if ok else 'DISAGREE')
    else:
        print(*k, 'mine', *res[k], '(not a claimed cell)')
print('agree', agree, 'disagree', dis)
