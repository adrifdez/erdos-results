import os
import random
import sys
from itertools import combinations

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import canon


def relabel(bits, rng):
    m, chi = canon.decode(bits)
    perm = list(range(m))
    rng.shuffle(perm)
    sign = rng.choice((1, -1))
    out = "".join(
        "1" if sign * chi[perm[i]][perm[j]][perm[k]] > 0 else "0" for i, j, k in combinations(range(m), 3)
    )
    return out, sign


def main():
    rng = random.Random(int(os.environ.get("SEED", "838")))
    limit = int(os.environ.get("LIMIT", "0"))
    failures = 0
    for path in sys.argv[1:]:
        with open(path) as handle:
            lines = [line.strip() for line in handle if line.strip()]
        sample = lines if not limit or len(lines) <= limit else rng.sample(lines, limit)
        fixed = sum(1 for bits in sample if canon.canonical(bits) == bits)
        moved_ok = 0
        reflected = 0
        for bits in sample:
            moved, sign = relabel(bits, rng)
            reflected += sign < 0
            moved_ok += canon.canonical(moved) == bits
        distinct = len(set(lines)) == len(lines)
        ok = fixed == len(sample) and moved_ok == len(sample) and distinct
        failures += 0 if ok else 1
        print(
            f"{path}: {len(lines)} lines, checked {len(sample)}, canon.py fixes {fixed}, "
            f"relabelled copies mapped back {moved_ok} ({reflected} reflected), all distinct {distinct} -> "
            f"{'OK' if ok else 'FAIL'}"
        )
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
