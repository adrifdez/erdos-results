import re
import sys
from pathlib import Path


def load_claims(directory):
    claims = {}
    for k in (10, 11, 12, 13):
        for line in (Path(directory) / f"k{k}.txt").read_text().splitlines():
            values = [int(x) for x in line.split()]
            if values:
                claims[k, values[0]] = (values[1], values[-1])
    return claims


def main():
    claims = load_claims(sys.argv[1])
    best = {}
    count = {}
    for line in Path(sys.argv[2]).read_text().splitlines():
        match = re.match(r"sym k=(\d+) D=(\d+) sumset=(\d+) set=(\S+)", line)
        if match:
            k, d, size = (int(match.group(i)) for i in (1, 2, 3))
            best[k, d] = (size, match.group(4))
            continue
        match = re.match(r"symcount k=(\d+) D=(\d+) count=(\d+)", line)
        if match:
            count[int(match.group(1)), int(match.group(2))] = int(match.group(3))
    failures = 0
    checked = 0
    for (k, d), (g, claimed_count) in sorted(claims.items()):
        checked += 1
        symmetric_best = best.get((k, d), (-1, ""))[0]
        symmetric_maximizers = count.get((k, d), 0) if symmetric_best == g else 0
        if symmetric_best > g:
            failures += 1
            print(f"REFUTES k={k} D={d}: symmetric set {best[k, d][1]} has |A+A|={symmetric_best} > {g}")
        if symmetric_maximizers > claimed_count:
            failures += 1
            print(f"k={k} D={d}: {symmetric_maximizers} symmetric maximizers exceed the claimed count {claimed_count}")
        if (claimed_count - symmetric_maximizers) % 2:
            failures += 1
            print(f"k={k} D={d}: parity: claimed count {claimed_count}, symmetric maximizers {symmetric_maximizers}")
    print(f"checked {checked} cells against the exhaustive symmetric scan: {failures} problems")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
