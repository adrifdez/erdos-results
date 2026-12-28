import argparse
import itertools
import math
import pathlib
import sys


def best_and_count(k, diameter):
    best = -1
    count = 0
    for interior in itertools.combinations(range(1, diameter), k - 2):
        elements = (0, *interior, diameter)
        size = len({a + b for a in elements for b in elements})
        if size > best:
            best, count = size, 1
        elif size == best:
            count += 1
    return best, count


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("out_directory")
    parser.add_argument("--kmin", type=int, default=3)
    parser.add_argument("--kmax", type=int, default=10)
    parser.add_argument("--budget", type=int, default=150000)
    arguments = parser.parse_args()
    failures = 0
    for k in range(arguments.kmin, arguments.kmax + 1):
        path = pathlib.Path(arguments.out_directory) / f"k{k}.txt"
        if not path.exists():
            print(f"FAIL k={k}: missing {path}")
            failures += 1
            continue
        rows = {}
        for line in path.read_text().splitlines():
            fields = line.split()
            rows[int(fields[0])] = (int(fields[1]), fields[-1])
        compared = []
        for diameter in sorted(rows):
            if math.comb(diameter - 1, k - 2) > arguments.budget:
                break
            best, count = best_and_count(k, diameter)
            claimed, claimed_count = rows[diameter]
            if best != claimed or str(count) != claimed_count:
                print(f"FAIL k={k} D={diameter}: brute force g={best} count={count}, file g={claimed} count={claimed_count}")
                failures += 1
            compared.append(diameter)
        if compared:
            print(f"brute force k={k}: D = {compared[0]}..{compared[-1]} agree" if not failures else f"brute force k={k} done")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
