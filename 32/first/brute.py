import itertools
import sys


def primes_upto(m):
    return [p for p in range(2, m + 1) if all(p % d for d in range(2, int(p**0.5) + 1))]


def coverable(n_max, k):
    if n_max < 2:
        return True
    primes = primes_upto(n_max)
    full = 0
    for n in range(2, n_max + 1):
        full |= 1 << n
    masks = []
    for a in range(0, n_max - 1):
        m = 0
        for p in primes:
            if a + p <= n_max:
                m |= 1 << (a + p)
        masks.append(m)
    for size in range(1, k + 1):
        for combo in itertools.combinations(range(len(masks)), size):
            acc = 0
            for a in combo:
                acc |= masks[a]
            if acc & full == full:
                return True
    return False


def main():
    k_max = int(sys.argv[1])
    n_extra = int(sys.argv[2]) if len(sys.argv) > 2 else 3
    for k in range(1, k_max + 1):
        n = 2
        while coverable(n, k):
            n += 1
        top = n - 1
        print(f"M {k} {top}", flush=True)
        for m in range(2, top + n_extra + 1):
            print(f"T {k} {m} {int(coverable(m, k))}", flush=True)


if __name__ == "__main__":
    main()
