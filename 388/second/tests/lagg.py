import os
import sys


def main():
    ldir = sys.argv[1]
    plan = {l.split()[0]: l.split()[1:] for l in open(os.path.join(ldir, "lplan.txt")) if l.strip()}
    tag = plan["tag"][0]
    nblocks = int(plan["blocks"][0])
    mask = (1 << 64) - 1
    tested = sum_x = sum_r = 0
    hits = []
    final_x = None
    counters = {}
    for b in range(nblocks):
        lines = [l.split() for l in open(os.path.join(ldir, f"block_{b:06d}.txt")) if l.strip()]
        assert lines[0] == ["tag", tag] and lines[-1] == ["end"], b
        for p in lines:
            if p[0] == "tested":
                tested += int(p[1])
            elif p[0] == "sumX":
                sum_x = (sum_x + int(p[1])) & mask
                sum_r = (sum_r + int(p[3])) & mask
            elif p[0] == "final_X":
                final_x = p[1]
            elif p[0] == "gmp_steps":
                for i in range(0, len(p), 2):
                    counters[p[i]] = counters.get(p[i], 0) + int(p[i + 1])
            elif p[0] == "hit":
                hits.append((int(p[2]), int(p[4]), int(p[6]), int(p[8])))
    print(f"tested {tested}")
    print(f"sumX {sum_x} sumR {sum_r}")
    print(f"final_X {final_x}")
    print(f"hits {len(hits)}")
    for l, x, off, odd in sorted(hits):
        print(f"hit l {l} X {x} offset {off} odd {odd}")
    print("steps " + " ".join(f"{k} {v}" for k, v in counters.items()))


main()
