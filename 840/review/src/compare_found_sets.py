import re
import sys
from pathlib import Path


def load_claims(directory):
    claims = {}
    for k in (10, 11, 12, 13):
        for line in (Path(directory) / f"k{k}.txt").read_text().splitlines():
            values = [int(x) for x in line.split()]
            if values:
                claims[k, values[0]] = values[1]
    return claims


def main():
    claims = load_claims(sys.argv[1])
    pattern = re.compile(r"^(\S+) k=(\d+) D=(\d+) sumset=(\d+) set=(\S+)")
    compared = 0
    equal = 0
    beats = 0
    for path in sys.argv[2:]:
        for line in Path(path).read_text().splitlines():
            match = pattern.match(line)
            if not match:
                continue
            k, d, size = int(match.group(2)), int(match.group(3)), int(match.group(4))
            elements = [int(x) for x in match.group(5).split(",")]
            recomputed = len({a + b for a in elements for b in elements})
            if recomputed != size or min(elements) != 0 or max(elements) != d or len(set(elements)) != k:
                print(f"inconsistent line in {path}: {line}")
                continue
            if (k, d) not in claims:
                continue
            compared += 1
            if size > claims[k, d]:
                beats += 1
                print(f"REFUTES k={k} D={d}: {elements} has |A+A|={size} > claimed {claims[k, d]}")
            elif size == claims[k, d]:
                equal += 1
    print(f"compared {compared} sets with the claims: {beats} beat a claim, {equal} equal the claimed value")
    return 1 if beats else 0


if __name__ == "__main__":
    sys.exit(main())
