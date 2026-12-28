import subprocess
import sys
import time


def claimed_rows(path):
    rows = {}
    with open(path) as handle:
        for line in handle:
            parts = line.split()
            tag, n, r, M = parts[0], int(parts[1]), int(parts[2]), int(parts[3])
            rows[(n, r)] = M
    return rows


def main():
    claims, first, last, budget, per_run = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])
    program = sys.argv[6] if len(sys.argv) > 6 else "./cegar_plain"
    extra = sys.argv[7:]
    deadline = time.time() + budget
    rows = claimed_rows(claims)
    for n in range(first, last + 1):
        r = 0
        while (n, r) in rows:
            M = rows[(n, r)]
            left = deadline - time.time()
            if left < 1:
                print(f"STOP n={n} r={r} budget", flush=True)
                return
            if M + 1 > n:
                print(f"n={n} r={r} T={M + 1} TRIVIAL", flush=True)
            else:
                try:
                    result = subprocess.run([program, str(n), str(r), str(M + 1)] + extra, capture_output=True, text=True, timeout=min(left, per_run))
                    print(result.stdout.strip(), flush=True)
                except subprocess.TimeoutExpired:
                    print(f"n={n} r={r} T={M + 1} TIMEOUT {min(left, per_run):.0f}", flush=True)
            r += 1


if __name__ == "__main__":
    main()
