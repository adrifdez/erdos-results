#!/usr/bin/env python3
import os
import subprocess
import sys

MUTANTS = [
    (
        "lp-budget-off-by-one",
        "multiplicative-weights dual compared with r-1 instead of r",
        "if (weight > (u64)r * (u64)maxLoad) return true;",
        "if (weight > (u64)(r - 1) * (u64)maxLoad) return true;",
    ),
    (
        "greedy-dual-skips-own-shift",
        "augmentation pass of the greedy dual ignores the first candidate shift of each point",
        "        if (cnt[d] && slack[d] < y) y = slack[d];",
        "        if (j > 0 && cnt[d] && slack[d] < y) y = slack[d];",
    ),
    (
        "capacity-off-by-one",
        "capacity bound prunes when the r largest coverages sum to exactly |U|",
        "    return capacity < npts;",
        "    return capacity <= npts;",
    ),
    (
        "last-candidate-skipped",
        "the last kept candidate of every branching is never tried",
        "    for (int i = 0; i < e.nkeep; i++) {\n      int d = e.keep[i];\n      stack[used] = d;",
        "    for (int i = 0; i + 1 < e.nkeep; i++) {\n      int d = e.keep[i];\n      stack[used] = d;",
    ),
    (
        "dominance-without-subset",
        "a candidate is declared dominated by any candidate covering more uncovered points, without the subset test",
        "        if (!bitsSubset(cu[i], cu[j])) continue;\n",
        "",
    ),
    (
        "dominance-ties-drop-all",
        "candidates with equal coverage all dominate each other, so the whole class is dropped",
        "(cnt[cd[j]] == cnt[cd[i]] && cd[j] < cd[i])",
        "(cnt[cd[j]] == cnt[cd[i]])",
    ),
    (
        "forbid-later-siblings",
        "each child also forbids the candidates that come after it",
        "      if (dfs(U2, F2, used + 1)) return true;",
        "      Bits F3 = F2;\n      for (int t = i + 1; t < e.nkeep; t++) bitsSet(F3, e.keep[t]);\n"
        "      if (dfs(U2, F3, used + 1)) return true;",
    ),
    (
        "square-shift-missing",
        "the candidate list of a point x omits the shift x - m^2 with m^2 = x",
        "    for (int m = 0; m * m <= x; m++) P.cands[x][c++] = x - m * m;",
        "    for (int m = 0; m * m < x; m++) P.cands[x][c++] = x - m * m;",
    ),
]


def main():
    if len(sys.argv) < 4:
        print("usage: mutants.py SOURCE.cpp CONTROLS_DIR WORKDIR [NAME...]", file=sys.stderr)
        return 2
    source, controls_dir, work = sys.argv[1:4]
    selected = set(sys.argv[4:])
    os.makedirs(work, exist_ok=True)
    text = open(source).read()
    escaped = 0
    for name, what, old, new in MUTANTS:
        if selected and name not in selected:
            continue
        if text.count(old) != 1:
            print(f"MUTANT {name}: pattern found {text.count(old)} times, cannot apply")
            escaped += 1
            continue
        mdir = os.path.join(work, name)
        os.makedirs(mdir, exist_ok=True)
        src = os.path.join(mdir, "sqcover.cpp")
        binary = os.path.join(mdir, "sqcover")
        with open(src, "w") as fh:
            fh.write(text.replace(old, new))
        build = subprocess.run(
            ["g++", "-O3", "-march=native", "-std=c++17", "-o", binary, src, "-lpthread"],
            capture_output=True, text=True)
        if build.returncode != 0:
            print(f"MUTANT {name}: does not compile")
            escaped += 1
            continue
        env = dict(os.environ, SQCOVER=binary, CONTROL_WORK=os.path.join(mdir, "work"), CONTROL_TIMEOUT="120")
        run = subprocess.run(["bash", os.path.join(controls_dir, "controls.sh"), "quick"],
                             capture_output=True, text=True, env=env)
        fails = [ln for ln in run.stdout.splitlines() if ln.startswith("FAIL")]
        with open(os.path.join(mdir, "controls.txt"), "w") as fh:
            fh.write(run.stdout)
        if run.returncode != 0 and fails:
            print(f"MUTANT {name}: CAUGHT ({what}); {len(fails)} failing controls, first: {fails[0]}", flush=True)
        else:
            print(f"MUTANT {name}: ESCAPED ({what})", flush=True)
            escaped += 1
    print("MUTANTS ALL CAUGHT" if escaped == 0 else f"MUTANTS ESCAPED {escaped}")
    return 0 if escaped == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
