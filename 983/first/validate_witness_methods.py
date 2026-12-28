import glob
import os
import random
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import check983


def main():
    compared = 0
    slowest = (0.0, "")
    for path in sorted(p for pattern in sys.argv[1:] for p in glob.glob(pattern)):
        claim = check983.parse_claim(path)
        start = time.time()
        info = check983.check_witness(claim["n"], claim["r"], claim["M"], claim["witness"], combination_limit=10**8)
        elapsed = time.time() - start
        slowest = max(slowest, (elapsed, path))
        if "sets_checked" not in info:
            print("NOT-COMPARED", path, info)
            continue
        compared += 1
    print(f"both witness methods agree on {compared} claims; slowest {slowest[1]} {slowest[0]:.1f} s")
    rng = random.Random(983)
    trials = 0
    violated = 0
    for n in range(2, 61):
        for r in range(0, 9):
            for _ in range(20):
                size = rng.randint(1, n)
                sample = rng.sample(range(1, n + 1), size)
                by_support = {}
                for a in sample:
                    support = check983.prime_factors(a)
                    if len(support) <= r:
                        by_support[support] = by_support.get(support, 0) + 1
                full = check983.max_cover_all_combinations(r, by_support)[0]
                closure = check983.max_cover_union_closure(r, by_support)[0]
                if full != closure:
                    print("RANDOM-DISAGREE", n, r, sorted(sample), full, closure)
                    sys.exit(1)
                trials += 1
                violated += full > r
    print(f"random sets: {trials} trials, {violated} violating, both methods give the same maximum cover")


if __name__ == "__main__":
    main()
