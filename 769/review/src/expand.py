import heapq
import sys


def load(path):
    with open(path) as handle:
        lines = handle.read().split("\n")
    dim, box, size = (int(v) for v in lines[0].split())
    cubes = [tuple(int(v) for v in line.split()) for line in lines[1:] if line.strip()]
    if len(cubes) != size:
        raise ValueError("count mismatch")
    return dim, box, cubes


def expand(dim, box, cubes, target):
    modulus = 2**dim - 1
    if target < len(cubes) or (target - len(cubes)) % modulus:
        raise ValueError("target not reachable by splitting")
    splits_needed = (target - len(cubes)) // modulus
    while True:
        heap = [(-c[dim], c) for c in cubes if c[dim] % 2 == 0]
        heapq.heapify(heap)
        settled = [c for c in cubes if c[dim] % 2 == 1]
        while splits_needed and heap:
            _, cube = heapq.heappop(heap)
            half = cube[dim] // 2
            for mask in range(2**dim):
                child = tuple(cube[k] + half * ((mask >> k) & 1) for k in range(dim)) + (half,)
                if half % 2 == 0:
                    heapq.heappush(heap, (-half, child))
                else:
                    settled.append(child)
            splits_needed -= 1
        cubes = settled + [c for _, c in heap]
        if splits_needed == 0:
            return box, cubes
        box *= 2
        cubes = [tuple(2 * v for v in c) for c in cubes]


def main():
    source, target, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    dim, box, cubes = load(source)
    box, cubes = expand(dim, box, cubes, target)
    with open(out, "w") as handle:
        handle.write(f"{dim} {box} {len(cubes)}\n")
        for cube in cubes:
            handle.write(" ".join(map(str, cube)) + "\n")


if __name__ == "__main__":
    main()
