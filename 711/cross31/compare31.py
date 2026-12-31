import glob
import hashlib
import os
import sys

PERIOD = 72201776446800


def first_program_starts(folder):
    starts = []
    pieces = 0
    for path in sorted(glob.glob(os.path.join(folder, "p*.txt"))):
        with open(path) as handle:
            lines = handle.read().split("\n")
        header = lines[0].split()
        if header[0] != "piece" or "end" not in lines:
            raise SystemExit(f"incomplete piece {path}")
        count = int(header[header.index("count") + 1])
        body = [int(x) for x in lines[1:lines.index("end")] if x]
        if len(body) != count:
            raise SystemExit(f"count mismatch in {path}")
        starts.extend(body)
        pieces += 1
    return starts, pieces


def second_program_starts(folder):
    starts = []
    obstacles = {}
    for path in sorted(glob.glob(os.path.join(folder, "p*.txt"))):
        with open(path) as handle:
            for line in handle:
                if line.startswith("D "):
                    fields = line.split()
                    starts.append(int(fields[1]))
                    obstacle = fields[2]
                    obstacles[obstacle] = obstacles.get(obstacle, 0) + 1
    return starts, obstacles


def describe(name, starts):
    ordered = sorted(starts)
    eighth = PERIOD // 8
    ranges = [0] * 8
    for a in ordered:
        ranges[min(a // eighth, 7)] += 1
    digest = hashlib.sha256("\n".join(map(str, ordered)).encode()).hexdigest()
    print(f"{name}: {len(ordered)} starts, distinct {len(set(ordered))}, first {ordered[0]}, last {ordered[-1]}, "
          f"eighths {ranges}, sha256 {digest[:16]}")
    return ordered


def main():
    first_dir, second_dir = sys.argv[1], sys.argv[2]
    first, pieces = first_program_starts(first_dir)
    second, obstacles = second_program_starts(second_dir)
    print(f"program 1 pieces: {pieces}")
    a = describe("program 1", first)
    b = describe("program 2", second)
    print(f"program 2 obstacles: {obstacles}")
    reflected = sorted((1 - 74 - x) % PERIOD for x in a)
    print(f"program 1 list closed under a -> -73 - a: {reflected == a}")
    same = a == b
    print(f"identical lists: {same}")
    if not same:
        only_first = sorted(set(a) - set(b))[:10]
        only_second = sorted(set(b) - set(a))[:10]
        print(f"only in program 1: {only_first}")
        print(f"only in program 2: {only_second}")
    sys.exit(0 if same and pieces == 1080 else 1)


if __name__ == "__main__":
    main()
