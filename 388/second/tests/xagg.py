import os
import sys


def main():
    xdir = sys.argv[1]
    list_out = sys.argv[2] if len(sys.argv) > 2 else None
    partial = len(sys.argv) > 3 and sys.argv[3] == "partial"
    plan = [line.split() for line in open(os.path.join(xdir, "plan.txt")) if line.strip()]
    tag = plan[0][1]
    info = {p[0]: p[1:] for p in plan}
    nres = int(info["wheel_residues_total"][0])
    nchunks = int(info["chunks"][0])
    count = total = sumsq = classes = final = 0
    mask = (1 << 64) - 1
    ranges = []
    survivors = []
    for c in range(nchunks):
        path = os.path.join(xdir, f"chunk_{c:06d}.txt")
        if partial and not os.path.exists(path):
            continue
        lines = [line.split() for line in open(os.path.join(xdir, f"chunk_{c:06d}.txt")) if line.strip()]
        assert lines[0] == ["tag", tag] and lines[-1] == ["end"], c
        for p in lines:
            if p[0] == "chunk":
                ranges.append((int(p[3]), int(p[5])))
            elif p[0] == "class_candidates":
                classes += int(p[1])
            elif p[0] == "stage2_survivors":
                count += int(p[1])
                total = (total + int(p[3])) & mask
                sumsq = (sumsq + int(p[5])) & mask
            elif p[0] == "final_survivors":
                final += int(p[1])
            elif p[0] == "survivor":
                survivors.append((int(p[2]), int(p[4])))
    ranges.sort()
    if not partial:
        pos = 0
        for b, e in ranges:
            assert b == pos
            pos = e
        assert pos == nres
    survivors.sort()
    print(f"W {info['W'][0]} wheel {' '.join(info['wheel'])}")
    print(f"class_candidates {classes}")
    print(f"stage2_survivors {count} sum {total} sumsq {sumsq}")
    print(f"final_survivors {final}")
    print(f"exact_squares {sum(flag for _, flag in survivors)}")
    if list_out:
        with open(list_out, "w") as fh:
            for x, flag in survivors:
                fh.write(f"{x} {flag}\n")


main()
