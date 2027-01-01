import re
import subprocess
import sys

logs = sys.argv[1]
published_h21 = [int(l.split()[1]) for l in open(f"{logs}/../../data/published_counts_H21_B65000000000000.txt")]
for b in range(0, 7):
    try:
        cmp = subprocess.run(["python3", f"{logs}/../code/compare_cases.py", f"{logs}/brute.log",
                              f"{logs}/cases_b{b}.log"], capture_output=True, text=True).stdout
    except FileNotFoundError:
        continue
    summary = cmp.strip().splitlines()[-1] if cmp.strip() else "no cases log"
    pub = open(f"{logs}/published_b{b}.log").read()
    npass = len(re.findall(r" PASS ", pub))
    nfail = len(re.findall(r" FAIL ", pub))
    failed_h = sorted({int(m) for m in re.findall(r"PUB h=(\d+) \S+ \S+ FAIL", pub)})
    h21 = "not run"
    try:
        line = open(f"{logs}/h21_b{b}.log").read()
        m = re.search(r"COUNTS ([\d ]+)", line)
        if m:
            counts = [int(x) for x in m.group(1).split()]
            h21 = "matches published" if counts[6:21] == published_h21 else "DIFFERS from published"
        if "FATAL" in line:
            h21 += " (FATAL abort)"
    except FileNotFoundError:
        pass
    print(f"b{b}: brute-force cases: {summary}; published M_h runs: pass={npass} fail={nfail} "
          f"failed h={failed_h}; H=21 counts: {h21}")
