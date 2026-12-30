import sys


def is_prime(m):
    if m < 2:
        return False
    d = 2
    while d * d <= m:
        if m % d == 0:
            return False
        d += 1
    return True


def parse_shifts(text):
    parts = text.replace(",", " ").split()
    return [int(x) for x in parts]


def first_uncovered(shifts, n_max):
    for n in range(2, n_max + 1):
        if not is_covered(shifts, n):
            return n
    return None


def is_covered(shifts, n):
    return any(a >= 0 and n - a >= 2 and is_prime(n - a) for a in shifts)


def largest_covered(shifts):
    n = 2
    while is_covered(shifts, n):
        n += 1
    return n - 1


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--largest":
        print(largest_covered(parse_shifts(sys.argv[2])))
        return 0
    if len(sys.argv) < 3:
        print("usage: check_witness.py N 'a1,a2,...' [k] | check_witness.py --largest 'a1,a2,...'", file=sys.stderr)
        return 2
    n_max = int(sys.argv[1])
    shifts = parse_shifts(sys.argv[2])
    limit = int(sys.argv[3]) if len(sys.argv) > 3 else None
    if any(a < 0 for a in shifts):
        print("REJECT negative shift")
        return 1
    if len(set(shifts)) != len(shifts):
        print("REJECT repeated shift")
        return 1
    if limit is not None and len(shifts) > limit:
        print(f"REJECT {len(shifts)} shifts > {limit}")
        return 1
    missing = first_uncovered(shifts, n_max)
    if missing is not None:
        print(f"REJECT {missing} is not p + a")
        return 1
    print(f"OK {len(shifts)} shifts cover [2, {n_max}]")
    return 0


if __name__ == "__main__":
    sys.exit(main())
