import os
import sys


def is_prime(p):
    return p >= 2 and all(p % d for d in range(2, int(p ** 0.5) + 1))


def main():
    rows_dir, step = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 10
    search, check, value = {}, {}, {}
    r = 1
    while os.path.exists(os.path.join(rows_dir, f"row_{r}.txt")):
        with open(os.path.join(rows_dir, f"row_{r}.txt")) as handle:
            for line in handle:
                head, tail = line.split("|")
                n = int(head.split()[0])
                fields = tail.split()
                value[(n, r)] = int(head.split()[2])
                search[(n, r)] = float(fields[0])
                check[(n, r)] = float(fields[4]) if len(fields) > 4 else 0.0
        r += 1
    rows_count = r - 1
    last_n = max(n for n, _ in value)
    print("n range | needed (n,r) | search s total | slowest (n,r) s | check s total | all rows 1..R search s")
    for low in range(1, last_n + 1, step):
        high = min(low + step - 1, last_n)
        needed_total = needed_check = slowest = 0.0
        slowest_at = None
        count = 0
        all_rows = 0.0
        for n in range(low, high + 1):
            pi_n = sum(1 for p in range(2, n + 1) if is_prime(p))
            for rr in range(1, rows_count + 1):
                if (n, rr) in search:
                    all_rows += search[(n, rr)]
            for rr in range(1, rows_count + 1):
                if (n, rr) not in value:
                    break
                count += 1
                needed_total += search[(n, rr)]
                needed_check += check[(n, rr)]
                if search[(n, rr)] > slowest:
                    slowest, slowest_at = search[(n, rr)], (n, rr)
                if value[(n, rr)] <= pi_n:
                    break
        print(f"{low}-{high} | {count} | {needed_total:.1f} | {slowest:.1f} at {slowest_at} | {needed_check:.1f} | {all_rows:.1f}")


if __name__ == "__main__":
    main()
