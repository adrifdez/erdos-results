import sys
from pathlib import Path


def find_configuration(kept, terms):
    top = max(kept, default=0)

    def grow(members, candidates):
        if len(members) == terms:
            return members
        for index, integer in enumerate(candidates):
            compatible = [other for other in candidates[index + 1:] if integer + other in kept]
            if len(members) + 1 + len(compatible) < terms:
                continue
            found = grow([*members, integer], compatible)
            if found:
                return found
        return None

    return grow([], list(range(-2 * top, 2 * top + 1)))


def main():
    if len(sys.argv) < 2:
        sys.exit("usage: witnesses.py TABLE...")
    failures = 0
    for name in sys.argv[1:]:
        lines = Path(name).read_text().splitlines()
        if not lines or [int(line.split()[1]) for line in lines] != list(range(1, len(lines) + 1)):
            failures += 1
            print(f"BAD {name} is empty or skips a value of N")
        print(f"{name}: {len(lines)} values of N")
        for line in lines:
            fields = line.split()
            terms, blocks, size, value, mask = map(int, fields[:5])
            kept = {position for position in range(64) if mask >> position & 1}
            legal = len(kept) == size == blocks + value - 1 and min(kept) >= 1 and max(kept) <= 2 * blocks
            found = find_configuration(kept, terms)
            if not legal or found:
                failures += 1
                print(f"BAD k={terms} N={blocks} legal={legal} configuration={found}")
            else:
                print(f"OK g_{terms}({blocks}) >= {value} set={sorted(kept)}")
    print(f"failures {failures}")
    sys.exit(failures > 0)


main()
