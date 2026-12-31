import sys
from fractions import Fraction


def within_envelope(position, index, bound, strict):
    ratio = Fraction(position, index * index)
    return ratio < bound if strict else ratio <= bound


def enumerate_rulers(mark_count, bound, strict):
    marks = [0]
    differences = set()
    rulers = []

    def extend():
        index = len(marks)
        if index > mark_count:
            rulers.append(tuple(marks))
            return
        position = marks[-1] + 1
        while within_envelope(position, index, bound, strict):
            new_differences = [position - mark for mark in marks]
            if differences.isdisjoint(new_differences):
                marks.append(position)
                differences.update(new_differences)
                extend()
                differences.difference_update(new_differences)
                marks.pop()
            position += 1

    extend()
    return rulers


def is_golomb(ruler):
    seen = set()
    for later in range(len(ruler)):
        for earlier in range(later):
            difference = ruler[later] - ruler[earlier]
            if difference <= 0 or difference in seen:
                return False
            seen.add(difference)
    return True


def profile(ruler):
    return max(Fraction(ruler[k], k * k) for k in range(1, len(ruler)))


def greedy_ruler(mark_count):
    ruler = [0]
    differences = set()
    while len(ruler) <= mark_count:
        position = ruler[-1] + 1
        while not differences.isdisjoint(position - mark for mark in ruler):
            position += 1
        differences.update(position - mark for mark in ruler)
        ruler.append(position)
    return ruler


def minimal_profile(mark_count):
    incumbent = greedy_ruler(mark_count)
    best = [profile(incumbent), tuple(incumbent)]
    marks = [0]
    differences = set()

    def extend(current):
        index = len(marks)
        if index > mark_count:
            if current < best[0]:
                best[0] = current
                best[1] = tuple(marks)
            return
        position = marks[-1] + 1
        while Fraction(position, index * index) < best[0]:
            new_differences = [position - mark for mark in marks]
            if differences.isdisjoint(new_differences):
                marks.append(position)
                differences.update(new_differences)
                extend(max(current, Fraction(position, index * index)))
                differences.difference_update(new_differences)
                marks.pop()
            position += 1

    extend(Fraction(0))
    return best[0], best[1]


def parse_fraction(text):
    numerator, denominator = text.split("/")
    return Fraction(int(numerator), int(denominator))


def command_count(arguments):
    mark_count = int(arguments[0])
    bound = parse_fraction(arguments[1])
    strict = arguments[2] == "strict"
    rulers = enumerate_rulers(mark_count, bound, strict)
    for ruler in rulers:
        assert is_golomb(ruler)
        assert all(within_envelope(ruler[k], k, bound, strict) for k in range(1, mark_count + 1))
    first = " ".join(map(str, rulers[0])) if rulers else "-"
    print(f"BRUTE n={mark_count} V={arguments[1]} mode={arguments[2]} count={len(rulers)} first={first}")


def command_rho(arguments):
    mark_count = int(arguments[0])
    value, ruler = minimal_profile(mark_count)
    print(f"RHO n={mark_count} rho={value.numerator}/{value.denominator} ruler={' '.join(map(str, ruler))}")


def command_verify(arguments):
    mark_count = int(arguments[0])
    bound = parse_fraction(arguments[1])
    strict = arguments[2] == "strict"
    ruler = [int(value) for value in arguments[3:]]
    checks = {
        "length": len(ruler) == mark_count + 1,
        "starts_at_zero": ruler[0] == 0,
        "increasing": all(ruler[k] < ruler[k + 1] for k in range(len(ruler) - 1)),
        "golomb": is_golomb(ruler),
        "envelope": all(within_envelope(ruler[k], k, bound, strict) for k in range(1, len(ruler))),
    }
    value = profile(ruler)
    verdict = "OK" if all(checks.values()) else "FAIL"
    failed = ",".join(name for name, passed in checks.items() if not passed) or "none"
    print(f"VERIFY n={mark_count} V={arguments[1]} mode={arguments[2]} verdict={verdict} failed={failed} "
          f"max_ratio={value.numerator}/{value.denominator} equals_V={value == bound}")


def main():
    commands = {"count": command_count, "rho": command_rho, "verify": command_verify}
    commands[sys.argv[1]](sys.argv[2:])


if __name__ == "__main__":
    main()
