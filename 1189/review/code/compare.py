import sys

def load(path):
    res = {}
    for line in open(path):
        if '|' not in line:
            continue
        left, inst = line.rsplit('|', 1)
        inst = inst.strip()
        if 'result=' in left:
            verdict = left.split('result=')[1].split()[0]
            verified = 'verified=yes' in left if verdict == 'COVERS' else None
        else:
            verdict = left.split()[0]
            verified = None
        res[inst] = (verdict, verified)
    return res

def main():
    ref = load(sys.argv[1])
    for other in sys.argv[2:]:
        got = load(other)
        missing = [k for k in ref if k not in got]
        dis = [k for k in ref if k in got and got[k][0] != ref[k][0]]
        unverified = [k for k, v in got.items() if v[0] == 'COVERS' and v[1] is False]
        covers = sum(1 for v in ref.values() if v[0] == 'COVERS')
        print(f"{other}: instances={len(ref)} brute_covers={covers} brute_nocover={len(ref)-covers} compared={len(ref)-len(missing)} not_run={len(missing)} disagreements={len(dis)} unverified_witnesses={len(unverified)}")
        for k in dis[:10]:
            print('   DISAGREE', k, ref[k], got.get(k))

main()
