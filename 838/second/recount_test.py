import os
import random
import subprocess
import sys
from itertools import combinations
from math import cos, pi, sin

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import canon


def cross(o, a, b):
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])


def general_position(points):
    return len(set(points)) == len(points) and all(cross(a, b, c) != 0 for a, b, c in combinations(points, 3))


def random_points(rng, n, style):
    while True:
        if style == 0:
            pts = [(rng.randint(-10000, 10000), rng.randint(-10000, 10000)) for _ in range(n)]
        elif style == 1:
            pts = [(-100000, -60000), (100000, -60000), (0, 110000)]
            pts += [(rng.randint(-3000, 3000), rng.randint(-3000, 3000)) for _ in range(n - 3)]
        else:
            pts = []
            scale = 100000
            while len(pts) < n:
                k = min(3, n - len(pts))
                angle0 = rng.random()
                for t in range(k):
                    a = 2 * pi * (angle0 + t / 3)
                    pts.append((int(scale * cos(a)) + rng.randint(-50, 50), int(scale * sin(a)) + rng.randint(-50, 50)))
                scale //= 4
        if general_position(pts):
            return pts


def orientation_string(points):
    return "".join("1" if cross(a, b, c) > 0 else "0" for a, b, c in combinations(points, 3))


def write_points(path, points):
    with open(path, "w") as handle:
        for x, y in points:
            handle.write(f"{x} {y}\n")


def run_search(binary, path):
    proc = subprocess.run([binary, "points", path], capture_output=True, text=True)
    if proc.returncode != 0:
        return None, proc.stderr.strip()
    fields = dict(line.split(" ", 1) for line in proc.stdout.strip().splitlines())
    return fields, None


def run_recount(path):
    proc = subprocess.run([sys.executable, os.path.join(HERE, "recount.py"), path], capture_output=True, text=True)
    return proc.returncode, proc.stdout.strip()


def main():
    binary, workdir = sys.argv[1], sys.argv[2]
    seed = int(sys.argv[3]) if len(sys.argv) > 3 else 838
    trials = int(sys.argv[4]) if len(sys.argv) > 4 else 30
    rng = random.Random(seed)
    os.makedirs(workdir, exist_ok=True)
    failures = 0
    for t in range(trials):
        n = 8 + t % 8
        style = t % 3
        pts = random_points(rng, n, style)
        path = os.path.join(workdir, f"set{t:02d}.txt")
        write_points(path, pts)
        fields, err = run_search(binary, path)
        code, text = run_recount(path)
        recount_conv = int(text.split(" conv ")[1].split()[0]) if code == 0 else None
        recount_ck = text.split(" ck ")[1].strip() if code == 0 else None
        search_conv = int(fields["conv"]) if fields else None
        search_ck = fields["ck"].strip() if fields else None
        perm = list(range(n))
        rng.shuffle(perm)
        mirror = rng.random() < 0.5
        moved = [((-pts[i][0] if mirror else pts[i][0]), pts[i][1]) for i in perm]
        moved_path = os.path.join(workdir, f"set{t:02d}_moved.txt")
        write_points(moved_path, moved)
        moved_fields, _ = run_search(binary, moved_path)
        py_canon = canon.canonical(orientation_string(pts))
        py_canon_moved = canon.canonical(orientation_string(moved))
        same_canon = (
            fields is not None
            and moved_fields is not None
            and fields["canonical"].strip() == moved_fields["canonical"].strip() == py_canon == py_canon_moved
        )
        ok = search_conv is not None and search_conv == recount_conv and search_ck == recount_ck and same_canon
        failures += 0 if ok else 1
        print(
            f"set{t:02d} n={n} style={style} search_conv={search_conv} recount_conv={recount_conv} "
            f"ck_equal={search_ck == recount_ck} canonical_equal(relabel{'+mirror' if mirror else ''}, C++ vs canon.py)={same_canon} "
            f"{'OK' if ok else 'FAIL'}"
        )
    bad = [(0, 0), (7, 3), (14, 6), (5, 11), (-3, 8), (9, -4), (12, 13), (-6, -7)]
    bad_path = os.path.join(workdir, "collinear.txt")
    write_points(bad_path, bad)
    fields, err = run_search(binary, bad_path)
    code, text = run_recount(bad_path)
    rejected = fields is None and code != 0 and "collinear" in text
    failures += 0 if rejected else 1
    print(f"collinear set: search says [{err}], recount says [{text}] -> {'OK' if rejected else 'FAIL'}")
    print(f"{trials} random sets, {failures} failures")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
