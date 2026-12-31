import re
import sys
from fractions import Fraction


def ruler_score(n, marks):
    marks = sorted(marks)
    if not marks or marks[0] != 0:
        raise ValueError("ruler must contain 0")
    if len(set(marks)) != len(marks):
        raise ValueError("repeated mark")
    top_of = {}
    for i, low in enumerate(marks):
        for high in marks[i + 1:]:
            gap = high - low
            if gap in top_of:
                raise ValueError(f"difference {gap} repeated")
            top_of[gap] = high
    missing = [d for d in range(1, n + 1) if d not in top_of]
    if missing:
        raise ValueError(f"differences not covered: {missing[:10]}")
    return max(Fraction(top_of[d] + 1, d) for d in range(1, n + 1))


def parse_line(line):
    n_match = re.search(r"\bN=(\d+)", line)
    marks_match = re.search(r"marks=\[([0-9, ]*)\]", line)
    if not n_match or not marks_match:
        return None
    marks = [int(x) for x in marks_match.group(1).replace(" ", "").split(",") if x]
    return int(n_match.group(1)), marks


def main():
    expected = None
    if len(sys.argv) > 1:
        num, den = sys.argv[1].split("/")
        expected = Fraction(int(num), int(den))
    failures = 0
    checked = 0
    for line in sys.stdin:
        parsed = parse_line(line)
        if not parsed:
            continue
        n, marks = parsed
        checked += 1
        try:
            score = ruler_score(n, marks)
        except ValueError as error:
            print(f"FAIL N={n} {error}")
            failures += 1
            continue
        claimed = re.search(r"\b(?:score|min)=(\d+)/(\d+)", line)
        verdict = "OK"
        if claimed and Fraction(int(claimed.group(1)), int(claimed.group(2))) != score:
            verdict = "FAIL claimed score differs"
        if expected is not None and score > expected:
            verdict = f"FAIL score above {expected}"
        if verdict != "OK":
            failures += 1
        print(f"{verdict} N={n} marks={len(marks)} score={score.numerator}/{score.denominator}")
    print(f"CHECKED {checked} FAILURES {failures}")
    sys.exit(1 if failures or not checked else 0)


if __name__ == "__main__":
    main()
