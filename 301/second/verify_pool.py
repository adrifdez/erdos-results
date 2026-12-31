import sys
from fractions import Fraction


def check_line(line, n):
    numbers = [int(x) for x in line.split()]
    if len(numbers) < 3:
        return "fewer than three elements"
    if len(set(numbers)) != len(numbers):
        return "repeated element"
    if min(numbers) < 1 or max(numbers) > n:
        return "element outside 1..N"
    smallest = min(numbers)
    total = sum(Fraction(1, b) for b in numbers if b != smallest)
    if total != Fraction(1, smallest):
        return "reciprocals do not add up"
    return None


def main():
    n = int(sys.argv[1])
    checked = failures = 0
    with open(sys.argv[2]) as handle:
        for number, line in enumerate(handle, 1):
            if not line.strip():
                continue
            checked += 1
            problem = check_line(line, n)
            if problem:
                failures += 1
                print(f"line {number}: {problem}: {line.strip()}")
    print(f"POOL N={n} relations {checked} failures {failures}")
    sys.exit(1 if failures or not checked else 0)


if __name__ == "__main__":
    main()
