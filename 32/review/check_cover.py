import sys


def prime_flags(limit):
    flags = bytearray([1]) * (limit + 1)
    flags[0] = 0
    if limit >= 1:
        flags[1] = 0
    for i in range(2, int(limit ** 0.5) + 1):
        if flags[i]:
            flags[i * i::i] = bytearray(len(range(i * i, limit + 1, i)))
    return flags


def is_prime_trial(n):
    if n < 2:
        return False
    d = 2
    while d * d <= n:
        if n % d == 0:
            return False
        d += 1
    return True


def first_uncovered(shifts, upper):
    flags = prime_flags(upper)
    for n in range(2, upper + 1):
        if not any(0 <= n - a and flags[n - a] for a in shifts):
            return n
    return None


def first_uncovered_trial(shifts, upper):
    for n in range(2, upper + 1):
        if not any(n - a >= 0 and is_prime_trial(n - a) for a in shifts):
            return n
    return None


def main():
    shifts = [int(x) for x in sys.argv[1].split(",")]
    upper = int(sys.argv[2])
    assert all(a >= 0 for a in shifts)
    sieve_hole = first_uncovered(shifts, upper)
    trial_hole = first_uncovered_trial(shifts, upper)
    print(f"size={len(set(shifts))} N={upper} first_uncovered_sieve={sieve_hole} first_uncovered_trial={trial_hole}")


if __name__ == "__main__":
    main()
