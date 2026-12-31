import glob
import sys
from collections import Counter
from check711 import lcm_upto, obstacle_positions

N = 31
T = 74
LAM = lcm_upto(N)
LP = 10810800
HALF = LP // 2


def load_chunks(folder):
    chunks = []
    for log in sorted(glob.glob(f"{folder}/a_*.log")):
        d = dict(kv.split("=") for kv in open(log).read().split() if "=" in kv)
        lo, hi = int(d["lo"]), int(d["hi"])
        assert d["n"] == str(N) and d["t"] == str(T)
        xs = [int(l) for l in open(log[:-4] + ".def") if l.strip()]
        assert len(xs) == int(d["deficient"]), log
        chunks.append((lo, hi, xs, float(d["secs"]), int(d["baseDeficient"])))
    return chunks


def in_first(ap):
    return ap < HALF or ap >= LP - 72


def covered(chunks):
    iv = sorted((lo, hi) for lo, hi, _, _, _ in chunks)
    merged = []
    for lo, hi in iv:
        if merged and merged[-1][1] == lo:
            merged[-1][1] = hi
        else:
            merged.append([lo, hi])
    return merged


def main():
    folder = sys.argv[1]
    chunks = load_chunks(folder)
    merged = covered(chunks)
    print(f"chunks={len(chunks)} covered_intervals={merged}")
    print(f"cpu_secs={sum(c[3] for c in chunks):.0f} base_deficient={sum(c[4] for c in chunks)}")
    first_done = any(lo == 0 and hi >= HALF for lo, hi in merged) and any(lo <= LP - 72 and hi == LP for lo, hi in merged)
    print(f"representative_half_complete={first_done}")
    allx = [a for c in chunks for a in c[2]]
    assert len(allx) == len(set(allx))
    for lo, hi, xs, _, _ in chunks:
        assert all(lo <= a % LP < hi for a in xs)
    rep = {a for a in allx if in_first(a % LP)}
    full_from_rep = rep | {(1 - T - a) % LAM for a in rep}
    print(f"deficient_in_rep_half={len(rep)} full_set_by_reflection={len(full_from_rep)}")
    d = sorted(full_from_rep)
    print(f"first={d[0]} last={d[-1]}")
    step = LAM // 8
    rc = Counter(a // step for a in d)
    print("ranges8=" + ",".join(str(rc[i]) for i in range(8)))
    s = set(d)
    cons = [a for a in d if (a + 1) % LAM in s]
    gaps = [b - a for a, b in zip(d, d[1:])]
    print(f"consecutive_pairs={len(cons)} min_gap={min(gaps)}")
    second = [(lo, hi, xs) for lo, hi, xs, _, _ in chunks if not in_first(lo)]
    agree = 0
    disagree = 0
    covered_second = 0
    for lo, hi, xs in second:
        expect = {a for a in d if lo <= a % LP < hi}
        covered_second += hi - lo
        if set(xs) == expect:
            agree += 1
        else:
            disagree += 1
            print(f"SECOND_HALF_MISMATCH lo={lo} hi={hi} got={len(xs)} expected={len(expect)}")
    print(f"second_half_chunks_checked={len(second)} agree={agree} disagree={disagree} a_prime_values={covered_second}")
    S = [25, 26, 27, 28, 29, 31]
    pc = Counter(len(obstacle_positions(N, T, a, S)) for a in d)
    print(f"obstacle_S_position_counts={sorted(pc.items())}")
    with open(sys.argv[2], "w") as f:
        for a in d:
            f.write(f"{a}\n")


if __name__ == "__main__":
    main()
