import re
import sys


def claimed(path):
    rows = {}
    with open(path) as handle:
        for line in handle:
            parts = line.split()
            rows[(int(parts[1]), int(parts[2]))] = int(parts[3])
    return rows


def main():
    rows = claimed(sys.argv[1])
    for path in sys.argv[2:]:
        agree, disagree, other = 0, [], []
        with open(path) as handle:
            for line in handle:
                dfs = re.match(r"n=(\d+) r=(\d+) M=(\d+) ", line)
                sat = re.match(r"n=(\d+) r=(\d+) T=(\d+) (UNSAT|SAT|TRIVIAL)", line)
                if dfs:
                    n, r, value = map(int, dfs.groups())
                    if rows.get((n, r)) == value:
                        agree += 1
                    else:
                        disagree.append((n, r, value, rows.get((n, r))))
                elif sat:
                    n, r, target, verdict = int(sat.group(1)), int(sat.group(2)), int(sat.group(3)), sat.group(4)
                    expected = rows.get((n, r))
                    if target == expected + 1 and verdict in ("UNSAT", "TRIVIAL"):
                        agree += 1
                    else:
                        disagree.append((n, r, target, verdict, expected))
                else:
                    other.append(line.strip()[:80])
        print(f"{path}: agree={agree} disagree={disagree} other={other}")


if __name__ == "__main__":
    main()
