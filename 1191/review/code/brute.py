import sys
from fractions import Fraction


def ratio_ok(x, k, bound, strict):
    r = Fraction(x, k * k)
    return r < bound if strict else r <= bound


def count_rulers(n, bound, strict):
    marks = [0]
    used = set()
    total = 0
    found = []

    def extend():
        nonlocal total
        k = len(marks)
        if k == n + 1:
            total += 1
            if len(found) < 3:
                found.append(list(marks))
            return
        x = marks[-1] + 1
        while ratio_ok(x, k, bound, strict):
            new = [x - m for m in marks]
            if all(d not in used for d in new):
                marks.append(x)
                used.update(new)
                extend()
                used.difference_update(new)
                marks.pop()
            x += 1

    extend()
    return total, found


def greedy_ruler(n):
    marks = [0]
    used = set()
    x = 0
    while len(marks) < n + 1:
        x += 1
        new = [x - m for m in marks]
        if len(set(new)) == len(new) and all(d not in used for d in new):
            marks.append(x)
            used.update(new)
    return marks


def max_ratio(marks):
    return max(Fraction(marks[k], k * k) for k in range(1, len(marks)))


def rho(n):
    best_marks = greedy_ruler(n)
    best = max_ratio(best_marks)
    marks = [0]
    used = set()

    def extend(current):
        nonlocal best, best_marks
        if current >= best:
            return
        k = len(marks)
        if k == n + 1:
            best = current
            best_marks = list(marks)
            return
        x = marks[-1] + 1
        while Fraction(x, k * k) < best:
            new = [x - m for m in marks]
            if all(d not in used for d in new):
                marks.append(x)
                used.update(new)
                extend(max(current, Fraction(x, k * k)))
                used.difference_update(new)
                marks.pop()
            x += 1

    extend(Fraction(0))
    return best, best_marks


if __name__ == "__main__":
    command = sys.argv[1]
    if command == "rho":
        first_n = int(sys.argv[3]) if len(sys.argv) > 3 else 1
        for n in range(first_n, int(sys.argv[2]) + 1):
            value, witness = rho(n)
            print("RHO", n, value, " ".join(map(str, witness)), flush=True)
    elif command == "count":
        n = int(sys.argv[2])
        bound = Fraction(int(sys.argv[3]), int(sys.argv[4]))
        strict = int(sys.argv[5]) == 1
        total, found = count_rulers(n, bound, strict)
        print("COUNT", n, bound, int(strict), total, flush=True)
