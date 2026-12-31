import sys
from fractions import Fraction


def ruler_report(marks, n):
    marks = sorted(marks)
    if len(set(marks)) != len(marks):
        return {"ok": False, "reason": "repeated mark"}
    if marks[0] != 0 or any(m < 0 for m in marks):
        return {"ok": False, "reason": "0 is not the least mark"}
    larger_mark_of = {}
    for i, small in enumerate(marks):
        for big in marks[i + 1:]:
            d = big - small
            if d in larger_mark_of:
                return {"ok": False, "reason": f"difference {d} repeated"}
            larger_mark_of[d] = big
    missing = [d for d in range(1, n + 1) if d not in larger_mark_of]
    if missing:
        return {"ok": False, "reason": f"distances not covered: {missing}"}
    ratios = {d: Fraction(larger_mark_of[d] + 1, d) for d in range(1, n + 1)}
    score = max(ratios.values())
    attained = [d for d in range(1, n + 1) if ratios[d] == score]
    return {
        "ok": True,
        "score": score,
        "attained_at": [(d, larger_mark_of[d]) for d in attained],
        "marks": len(marks),
        "length": marks[-1],
    }


def main():
    n = int(sys.argv[1])
    claimed = Fraction(sys.argv[2])
    marks = [int(x) for x in sys.argv[3:]]
    report = ruler_report(marks, n)
    if not report["ok"]:
        print(f"N={n} INVALID: {report['reason']}")
        sys.exit(1)
    verdict = "MATCH" if report["score"] == claimed else "MISMATCH"
    print(
        f"N={n} golomb=yes contains0=yes covers=yes marks={report['marks']} "
        f"length={report['length']} score={report['score']} claimed={claimed} "
        f"{verdict} attained_at(d,h)={report['attained_at']}"
    )
    sys.exit(0 if verdict == "MATCH" else 2)


if __name__ == "__main__":
    main()
