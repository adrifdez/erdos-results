import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

BB = "./bb"
TABLE = "../data/known_values.txt"


def load_known(path):
    values = {}
    for line in open(path):
        if line.startswith("#") or not line.strip():
            continue
        k, a = map(int, line.split()[:2])
        values[k] = a
    return values


def load_brute(path):
    q = {}
    for line in open(path):
        parts = line.split()
        if len(parts) >= 2:
            q[int(parts[0])] = int(parts[1])
    return q


def covers(n, elements):
    reached = set()
    for d in elements:
        if d < 0 or d > n:
            return False
        m = 0
        while d + m * m <= n:
            reached.add(d + m * m)
            m += 1
    return all(x in reached for x in range(n + 1))


def run_case(n, k, flags):
    started = time.time()
    out = subprocess.run([BB, str(n), str(k), "1", "0", TABLE, flags], capture_output=True, text=True).stdout.strip()
    elapsed = time.time() - started
    if " FOUND " in out:
        set_text = out.split("set=")[1].split()[0]
        elements = [int(v) for v in set_text.split(",")]
        ok = covers(n, elements) and len(set(elements)) <= k
        return ("FOUND" if ok else "FOUND_INVALID"), out, elapsed
    if " NONE " in out:
        return "NONE", out, elapsed
    return "ERROR", out, elapsed


def q_from_known(known, n):
    for k in sorted(known):
        if known[k] >= n:
            return k
    return None


def build_cases(mode, known, brute):
    cases = []
    if mode in ("brute", "all", "broken"):
        for n, q in sorted(brute.items()):
            cases.append((n, q, "FOUND", "brute"))
            if q - 1 >= 1:
                cases.append((n, q - 1, "NONE", "brute"))
    if mode in ("known", "all", "broken"):
        top = max(known) if mode != "broken" else int(sys.argv[4]) if len(sys.argv) > 4 else 22
        for k in sorted(known):
            if k > top:
                continue
            cases.append((known[k], k, "FOUND", "known"))
            cases.append((known[k] + 1, k, "NONE", "known"))
    if mode in ("table", "all"):
        for n in range(1, known[max(known)] + 1):
            q = q_from_known(known, n)
            cases.append((n, q, "FOUND", "table"))
            if q - 1 >= 1:
                cases.append((n, q - 1, "NONE", "table"))
    seen = set()
    unique = []
    for case in cases:
        key = case[:3]
        if key not in seen:
            seen.add(key)
            unique.append(case)
    unique.sort(key=lambda c: -c[0] * c[1])
    return unique


def main():
    mode = sys.argv[1]
    flags = sys.argv[2] if len(sys.argv) > 2 else "x"
    workers = int(sys.argv[3]) if len(sys.argv) > 3 else 8
    known = load_known(TABLE)
    brute = load_brute("../logs/brute.txt")
    cases = build_cases(mode, known, brute)
    failures = 0
    started = time.time()
    with ThreadPoolExecutor(max_workers=workers) as pool:
        futures = [(case, pool.submit(run_case, case[0], case[1], flags)) for case in cases]
        results = []
        for case, future in futures:
            verdict, out, elapsed = future.result()
            results.append((case, verdict, out, elapsed))
    results.sort(key=lambda r: (r[0][3], r[0][1], r[0][0]))
    for (n, k, expected, source), verdict, out, elapsed in results:
        status = "PASS" if verdict == expected else "FAIL"
        failures += status == "FAIL"
        print(f"{status} source={source} N={n} K={k} expected={expected} got={verdict} t={elapsed:.2f}s | {out}")
    print(f"SUMMARY mode={mode} flags={flags} cases={len(results)} failures={failures} wall={time.time() - started:.1f}s")


if __name__ == "__main__":
    main()
