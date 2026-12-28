import itertools
import sys


def sumset_size(elements):
    mask = 0
    for a in elements:
        for b in elements:
            mask |= 1 << (a + b)
    return bin(mask).count("1")


def cell(k, diameter):
    best = -1
    count = 0
    smallest = None
    for middle in itertools.combinations(range(1, diameter), k - 2):
        chosen = (0, *middle, diameter)
        size = sumset_size(chosen)
        if size > best:
            best, count, smallest = size, 1, chosen
        elif size == best:
            count += 1
    return best, count, smallest


def main():
    for spec in sys.argv[1:]:
        k_text, range_text = spec.split(":")
        k = int(k_text)
        first, last = (int(x) for x in range_text.split("-"))
        for diameter in range(max(first, k - 1), last + 1):
            best, count, smallest = cell(k, diameter)
            print(k, diameter, best, count, " ".join(map(str, smallest)), flush=True)


if __name__ == "__main__":
    main()
