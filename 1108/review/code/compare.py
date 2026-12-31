import re
import sys
from collections import defaultdict


def parse_brute(paths):
    counts = defaultdict(int)
    chunks = defaultdict(set)
    complete = {}
    powerful = defaultdict(set)
    for path in paths:
        for line in open(path):
            if line.startswith("BF "):
                d = dict(kv.split("=") for kv in line.split()[1:])
                n = int(d["N"])
                counts[n] += int(d["C"])
                complete[n] = True
            elif line.startswith("BFCHUNK "):
                d = dict(kv.split("=", 1) for kv in line.split()[1:])
                n = int(d["N"])
                counts[n] += int(d["C"])
                chunks[n].add((int(d["K"]), int(d["KOF"])))
            elif line.startswith("BFPOW "):
                parts = line.split()
                n = int(parts[1])
                idx = int(parts[2].split("=")[1])
                val = int(parts[3].split("=")[1])
                powerful[n].add((idx, val))
    for n, ks in chunks.items():
        kof = {k[1] for k in ks}
        complete[n] = len(kof) == 1 and len(ks) == next(iter(kof))
    return counts, complete, powerful


def parse_search(path):
    runs = []
    current_found = []
    for line in open(path):
        if line.startswith("FOUND "):
            m = re.match(r"FOUND N=(\d+) idx=(\d+) value=(\d+)", line)
            current_found.append((int(m.group(1)), int(m.group(2)), int(m.group(3))))
        elif line.startswith("SUMMARY "):
            d = dict(kv.split("=", 1) for kv in line.split()[1:])
            n = int(d["N"])
            found = {(i, v) for (nn, i, v) in current_found if nn == n}
            runs.append((d, found))
            current_found = []
    return runs


def main():
    search_log = sys.argv[1]
    brute_logs = sys.argv[2:]
    counts, complete, powerful = parse_brute(brute_logs)
    runs = parse_search(search_log)
    ok_all = True
    compared = 0
    for d, found in runs:
        n = int(d["N"])
        tag = " ".join(f"{k}={d[k]}" for k in ("N", "break", "a", "ps", "W", "lonly", "small", "large"))
        if n not in complete or not complete[n]:
            print(f"SKIP {tag} (no complete brute force)")
            continue
        compared += 1
        problems = []
        if int(d["C"]) != counts[n]:
            problems.append(f"C search={d['C']} brute={counts[n]}")
        if found != powerful[n]:
            problems.append(f"powerful search={sorted(found)} brute={sorted(powerful[n])}")
        if int(d["bugs"]) != 0:
            problems.append(f"bugs={d['bugs']}")
        status = "MATCH" if not problems else "MISMATCH " + "; ".join(problems)
        if problems:
            ok_all = False
        print(f"{status} :: {tag} C={d['C']} powerful={len(found)}")
    print(f"COMPARED {compared} runs; ALL_MATCH={int(ok_all)}")


main()
