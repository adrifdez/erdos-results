import sys
from pathlib import Path


def load_claims(path, k):
    rows = {}
    for line in Path(path).read_text().splitlines():
        values = [int(x) for x in line.split()]
        if values:
            rows[values[0]] = (values[1], values[-1], tuple(values[2:2 + k]))
    return rows


def load_mine(path, k):
    rows = {}
    for line in Path(path).read_text().splitlines():
        fields = line.split()
        if len(fields) < 4 + k or not fields[0].isdigit():
            continue
        r, d, g, count = (int(x) for x in fields[:4])
        if r == k:
            rows[d] = (g, count, tuple(int(x) for x in fields[4:4 + k]))
    return rows


def main():
    k = int(sys.argv[1])
    claims = load_claims(sys.argv[2], k)
    status = 0
    for mine_path in sys.argv[3:]:
        mine = load_mine(mine_path, k)
        compared = 0
        mismatches = 0
        for d, (g, count, _) in sorted(mine.items()):
            if d not in claims:
                print(f"{mine_path}: D={d} not in claims")
                mismatches += 1
                continue
            compared += 1
            claimed_g, claimed_count, _ = claims[d]
            if (g, count) != (claimed_g, claimed_count):
                mismatches += 1
                print(f"{mine_path}: k={k} D={d} mine g={g} count={count} claimed g={claimed_g} count={claimed_count}")
        missing = sorted(set(claims) - set(mine))
        print(f"{mine_path}: k={k} compared {compared} cells, mismatches {mismatches}, claimed cells not computed: "
              f"{len(missing)}{' ' + str(missing[:5]) + '...' if missing else ''}")
        if mismatches:
            status = 1
    return status


if __name__ == "__main__":
    sys.exit(main())
