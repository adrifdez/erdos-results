import sys
from math import lcm


def class_masks(moduli):
    L = lcm(*moduli)
    masks = []
    for m in moduli:
        base = 0
        for x in range(0, L, m):
            base |= 1 << x
        masks.append([base << a for a in range(m)])
    return L, masks


def covers(moduli):
    L, masks = class_masks(moduli)
    full = (1 << L) - 1

    def rec(i, covered):
        if i == len(moduli):
            return covered == full
        return any(rec(i + 1, covered | mask) for mask in masks[i])

    return rec(0, 0)


def count_coverings(moduli):
    L, masks = class_masks(moduli)
    full = (1 << L) - 1

    def rec(i, covered):
        if i == len(moduli):
            return 1 if covered == full else 0
        return sum(rec(i + 1, covered | mask) for mask in masks[i])

    return rec(0, 0)


def irreducibility(moduli):
    moduli = sorted(moduli)
    if not covers(moduli):
        return "NOT_COVERING"
    for m in moduli:
        if covers([x for x in moduli if x != m]):
            return "REDUCIBLE"
    return "IRREDUCIBLE"


if __name__ == "__main__":
    print(irreducibility([int(a) for a in sys.argv[1:]]))
