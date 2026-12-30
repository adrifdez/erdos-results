import sys
import glob


def load_glob(pattern):
    xs = []
    files = sorted(glob.glob(pattern))
    for p in files:
        with open(p) as f:
            xs.extend(int(line) for line in f if line.strip())
    return files, xs


def main():
    period = int(sys.argv[1])
    sets = []
    for pattern in sys.argv[2:]:
        files, xs = load_glob(pattern)
        s = set(xs)
        print(f"{pattern}: files={len(files)} lines={len(xs)} distinct={len(s)}")
        sets.append(s)
    for i in range(1, len(sets)):
        print(f"set0 == set{i}: {sets[0] == sets[i]}  only0={len(sets[0] - sets[i])} only{i}={len(sets[i] - sets[0])}")
    d = sorted(sets[0])
    consecutive = [a for a in d if (a + 1) % period in sets[0]]
    print(f"consecutive_pairs_in_set0={len(consecutive)} sample={consecutive[:5]}")
    gaps = [b - a for a, b in zip(d, d[1:])]
    print(f"min_gap_in_set0={min(gaps) if gaps else None}")


if __name__ == "__main__":
    main()
