import subprocess
import sys
import time


def prime_count(n):
    return sum(1 for p in range(2, n + 1) if all(p % d for d in range(2, int(p ** 0.5) + 1)))


def main():
    first, last, budget = int(sys.argv[1]), int(sys.argv[2]), float(sys.argv[3])
    deadline = time.time() + budget
    for n in range(first, last + 1):
        pi = prime_count(n)
        r = 0
        while True:
            left = deadline - time.time()
            if left < 1:
                print(f"STOP n={n} r={r} budget", flush=True)
                return
            try:
                result = subprocess.run(["./exact_dfs", str(n), str(r)], capture_output=True, text=True, timeout=left)
            except subprocess.TimeoutExpired:
                print(f"STOP n={n} r={r} timeout", flush=True)
                return
            print(result.stdout.strip(), flush=True)
            value = int(result.stdout.split()[2].split("=")[1])
            if value <= pi:
                break
            r += 1


if __name__ == "__main__":
    main()
