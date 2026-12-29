import itertools
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent
LAST = int(sys.argv[1]) if len(sys.argv) > 1 else 66
PUBLISHED_EXACT = [1, 4, 4, 7, 9, 10, 12, 14, 16, 18, 21, 23, 24, 26, 28, 32, 32, 34, 38, 39, 41, 44, 45, 48, 52, 52]
KITAMURA_LOWER = dict(zip(range(27, 41), [54, 56, 60, 61, 63, 65, 69, 69, 72, 74, 76, 78, 80, 82]))


def avoiding(points, n):
    for p, q, r in itertools.combinations_with_replacement(points, 3):
        twice_area = abs((q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0]))
        sides = [(a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2 for a, b in ((p, q), (p, r), (q, r))]
        if (twice_area - 2 * n) ** 2 <= 4 * max(sides):
            return False
    return True


def first_program(n):
    rows = {}
    for line in (ROOT / f"logs/first/results/N{n}/result.txt").read_text().splitlines():
        key, _, rest = line.partition(" ")
        rows[key] = rest
    numbers = list(map(int, rows["witness"].split()))
    points = list(zip(numbers[1::2], numbers[2::2]))
    verdict = (ROOT / f"logs/first/results/N{n}/check.txt").read_text().split("\n", 1)[0]
    return int(rows["f"]), points, verdict


def second_program(n):
    fields = (ROOT / f"data/second/{n}.txt").read_text().split()
    points = [tuple(map(int, field.split(","))) for field in fields[2:]]
    return int(fields[0]), int(fields[1]), points


def main():
    problems = []
    print("N  first  second  known")
    for n in range(1, LAST + 1):
        f1, points1, verdict = first_program(n)
        n2, f2, points2 = second_program(n)
        known = PUBLISHED_EXACT[n - 1] if n <= len(PUBLISHED_EXACT) else None
        lower = KITAMURA_LOWER.get(n)
        note = f"exact {known}" if known else (f">= {lower}" if lower else "-")
        print(f"{n:2d} {f1:5d} {f2:6d}  {note}")
        if n2 != n or f1 != f2:
            problems.append(f"N={n}: first {f1}, second {f2}")
        if verdict != f"VERIFIED N={n} f={f1}" and not verdict.startswith(f"VERIFIED N={n} f={f1} "):
            problems.append(f"N={n}: checker verdict is {verdict!r}")
        if known is not None and f1 != known:
            problems.append(f"N={n}: differs from the published exact value {known}")
        if lower is not None and f1 < lower:
            problems.append(f"N={n}: below the published lower bound {lower}")
        for name, points, size in (("first", points1, f1), ("second", points2, f2)):
            if len(set(points)) != size or len(points) != size or not avoiding(points, n):
                problems.append(f"N={n}: {name} witness fails")
    for line in problems:
        print("PROBLEM", line)
    print("RESULT", "EQUAL" if not problems else "DIFFERENT")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
