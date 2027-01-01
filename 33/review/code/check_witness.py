import sys

def covers(n, elements):
    squares = [m * m for m in range(0, int(n ** 0.5) + 2) if m * m <= n]
    if any(d < 0 or d > n for d in elements):
        return False, "element outside [0, N]"
    reached = set()
    for d in elements:
        for s in squares:
            if d + s <= n:
                reached.add(d + s)
    missing = [x for x in range(n + 1) if x not in reached]
    if missing:
        return False, "uncovered " + ",".join(map(str, missing[:10]))
    return True, "ok"

def main(path):
    bad = 0
    for line in open(path):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        k_text, n_text, set_text = line.split()
        k, n = int(k_text), int(n_text)
        elements = [int(v) for v in set_text.split(",")]
        distinct = len(set(elements)) == len(elements)
        ok, why = covers(n, elements)
        size_ok = len(set(elements)) <= k
        verdict = ok and size_ok and distinct
        bad += not verdict
        print(f"k={k} N={n} size={len(set(elements))} distinct={distinct} size<=k={size_ok} covers={ok} ({why}) -> {'VALID' if verdict else 'INVALID'}")
    return bad

if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1]) else 0)
