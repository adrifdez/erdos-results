import math
import random
import sys

BASES = [12, 24, 36, 48, 72, 144, 60, 90, 120, 180, 240, 360, 30, 42, 84, 210, 420, 168, 252, 280, 100, 150, 300, 108, 216]
PRODUCT_LIMIT = 4_000_000


def divisors(n):
    return [d for d in range(2, n + 1) if n % d == 0]


def main():
    seed = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 1000
    rng = random.Random(seed)
    produced = set()
    lines = []
    attempts = 0
    while len(lines) < count and attempts < count * 2000:
        attempts += 1
        base = rng.choice(BASES)
        divs = divisors(base)
        k = rng.randint(2, min(10, len(divs)))
        subset = sorted(rng.sample(divs, k))
        if math.prod(subset) > PRODUCT_LIMIT:
            continue
        density = sum(1 / m for m in subset)
        if density < 0.95 and rng.random() < 0.8:
            continue
        key = tuple(subset)
        if key in produced:
            continue
        produced.add(key)
        lines.append(" ".join(map(str, subset)))
    print("\n".join(lines))


if __name__ == "__main__":
    main()
