import sys


def point_sets(path, mode):
    lines = [l.split() for l in open(path) if l.strip()]
    if mode == "xy":
        yield [(l[0], l[1]) for l in lines]
        return
    for vals in lines:
        n = int(vals[0])
        yield [(vals[1 + 2 * i], vals[2 + 2 * i]) for i in range(n)]


def main():
    for pts in point_sets(sys.argv[1], sys.argv[2]):
        for i in range(len(pts)):
            rest = [p for j, p in enumerate(pts) if j != i]
            print(len(rest), ' '.join(f"{x} {y}" for x, y in rest))


main()
