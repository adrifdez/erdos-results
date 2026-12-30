import sys
from collections import Counter
from check711 import lcm_upto, decide, verify_obstacle, verify_sdr, max_matching


def load(path):
    with open(path) as f:
        return [int(line) for line in f if line.strip()]


def analyze(n, t, paths, families, full_check_every=1, extend_check_every=0):
    L = lcm_upto(n)
    raw = []
    for p in paths:
        raw.extend(load(p))
    xs = sorted(set(raw))
    print(f"n={n} t={t} period={L} lines={len(raw)} distinct={len(xs)}")
    if not xs:
        return
    print(f"first={xs[0]} last={xs[-1]}")
    step = L // 8
    assert step * 8 == L
    ranges = Counter(a // step for a in xs)
    print("ranges8=" + ",".join(str(ranges[i]) for i in range(8)))
    sxs = set(xs)
    refl_ok = all(((1 - t - a) % L) in sxs for a in xs)
    print(f"reflection_closed={refl_ok}")
    fam_counts = Counter()
    for a in xs:
        hits = tuple(i for i, S in enumerate(families) if verify_obstacle(n, t, a, S))
        fam_counts[hits] += 1
    for hits, c in sorted(fam_counts.items()):
        print(f"obstacle_family_hits={[families[i] for i in hits]} count={c}")
    if full_check_every:
        bad = 0
        sizes = Counter()
        checked = 0
        for idx, a in enumerate(xs):
            if idx % full_check_every:
                continue
            good, cert = decide(n, t, a)
            checked += 1
            if good:
                bad += 1
                print(f"NOT_DEFICIENT a={a}")
            else:
                sizes[(len(cert), tuple(cert))] += 1
        print(f"python_full_check checked={checked} not_deficient={bad}")
        for (sz, S), c in sorted(sizes.items()):
            print(f"  minimal_obstacle_found size={sz} S={list(S)} count={c}")
    if extend_check_every:
        fails = 0
        checked = 0
        for idx, a in enumerate(xs):
            if idx % extend_check_every:
                continue
            for b in (a, a - 1):
                sdr, obst = max_matching(n, t + 1, b)
                checked += 1
                if sdr is None or not verify_sdr(n, t + 1, b, sdr):
                    fails += 1
                    print(f"EXTENSION_DEFICIENT a={b} t={t + 1}")
        print(f"python_extension_check t={t + 1} windows_checked={checked} deficient={fails}")


def main():
    n = int(sys.argv[1])
    t = int(sys.argv[2])
    every = int(sys.argv[3])
    ext = int(sys.argv[4])
    fams = []
    paths = []
    for arg in sys.argv[5:]:
        if arg.startswith("S="):
            fams.append([int(x) for x in arg[2:].split(",")])
        else:
            paths.append(arg)
    analyze(n, t, paths, fams, every, ext)


if __name__ == "__main__":
    main()
