import itertools
import json
import math
import random
import subprocess
import sys
from functools import reduce


def lcm_all(moduli):
    return reduce(lambda a, b: a * b // math.gcd(a, b), moduli, 1)


def brute_covers(moduli):
    period = lcm_all(moduli)
    rest = sorted(moduli)[:-1]
    anchor = max(moduli)
    anchor_class = {t for t in range(period) if t % anchor == 0}
    targets = [t for t in range(period) if t not in anchor_class]
    for choice in itertools.product(*[range(m) for m in rest]):
        if all(any(t % m == a for m, a in zip(rest, choice)) for t in targets):
            return True
    return False


def program_verdict(binary, moduli, flags):
    out = subprocess.run([binary] + flags + [str(m) for m in moduli], capture_output=True, text=True).stdout
    for line in out.splitlines():
        if line.startswith("verdict "):
            return line.split()[1]
    return "MISSING"


def main(binary, trials, seed, flags):
    rng = random.Random(seed)
    pool = [d for d in range(2, 121) if 360 % d == 0 or 240 % d == 0]
    checked = mismatches = covering = 0
    for _ in range(trials):
        size = rng.randint(4, 7)
        small = [d for d in pool if d <= 36]
        if rng.random() < 0.4:
            base = set(rng.choice([[2, 3, 4, 6, 12], [2, 4, 3, 6, 8, 12, 24], [2, 3, 4, 8, 12, 24], [2, 3, 5, 6, 10, 15, 30]]))
            base.discard(rng.choice(sorted(base))) if rng.random() < 0.5 else None
            while len(base) < size:
                base.add(rng.choice(small))
            moduli = sorted(base)
            if lcm_all(moduli) <= 720 and math.prod(moduli[:-1]) <= 3 * 10**5:
                expected = "COVERS" if brute_covers(moduli) else "NO_COVER"
                got = program_verdict(binary, moduli, flags)
                checked += 1
                covering += expected == "COVERS"
                if got != expected:
                    mismatches += 1
                    print("MISMATCH", json.dumps({"moduli": moduli, "brute": expected, "program": got}), flush=True)
            continue
        moduli = sorted(rng.sample(small if rng.random() < 0.7 else pool, size))
        if rng.random() < 0.7 and sum(1 / m for m in moduli) < 1:
            continue
        if lcm_all(moduli) > 720 or math.prod(sorted(moduli)[:-1]) > 3 * 10**5:
            continue
        expected = "COVERS" if brute_covers(moduli) else "NO_COVER"
        got = program_verdict(binary, moduli, flags)
        checked += 1
        covering += expected == "COVERS"
        if got != expected:
            mismatches += 1
            print("MISMATCH", json.dumps({"moduli": moduli, "brute": expected, "program": got}), flush=True)
    print(f"BRUTE checked={checked} covering={covering} mismatches={mismatches} flags={' '.join(flags) or 'none'}")
    return mismatches == 0


if __name__ == "__main__":
    ok = main(sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4:])
    sys.exit(0 if ok else 1)
