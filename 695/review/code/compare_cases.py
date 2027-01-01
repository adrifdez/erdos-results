import re
import sys


def parse_brute(path):
    cases = {}
    for line in open(path):
        m = re.match(r"CASE (\d+) (\d+) COUNTS \[(.*?)\] TOP \[(.*)\]", line.strip())
        if not m:
            continue
        h, b = int(m.group(1)), int(m.group(2))
        counts = [int(x) for x in m.group(3).split(",") if x.strip()]
        top = [int(x) for x in m.group(4).split(",") if x.strip()]
        cases[(h, b)] = (counts, top)
    return cases


def parse_runs(path):
    runs = []
    for line in open(path):
        m = re.match(r"RUN (\d+) (\d+) jd=(\d+) seg=\[(.*?)\] COUNTS (.*?) TOP(.*)", line.strip())
        if not m:
            continue
        h, b, jd = int(m.group(1)), int(m.group(2)), int(m.group(3))
        counts = [int(x) for x in m.group(5).split()]
        rest = m.group(6)
        fatal = "FATAL" in rest
        top = [int(x) for x in rest.split() if x.isdigit()]
        runs.append((h, b, jd, m.group(4), counts, top, fatal))
    return runs


brute = parse_brute(sys.argv[1])
runs = parse_runs(sys.argv[2])
ok = bad = 0
for h, b, jd, seg, counts, top, fatal in runs:
    ref_counts, ref_top = brute[(h, b)]
    match = counts == ref_counts and top == ref_top and not fatal
    ok += match
    bad += not match
    if not match:
        diffs = [j + 1 for j in range(max(len(counts), len(ref_counts)))
                 if j >= len(counts) or j >= len(ref_counts) or counts[j] != ref_counts[j]]
        print(f"MISMATCH H={h} B={b} jd={jd} seg=[{seg}] levels differing={diffs} "
              f"top_equal={top == ref_top} fatal={fatal}")
print(f"runs={len(runs)} match={ok} mismatch={bad} brute_cases={len(brute)}")
