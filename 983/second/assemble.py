import os
import sys


def is_prime(p):
    return p >= 2 and all(p % d for d in range(2, int(p ** 0.5) + 1))


def prime_count(n):
    return sum(1 for p in range(2, n + 1) if is_prime(p))


def read_row(path):
    entries = {}
    with open(path) as handle:
        for line in handle:
            head = line.split("|")[0].split()
            if len(head) < 3:
                continue
            entries[int(head[0])] = (int(head[2]), head[3:])
    return entries


def main():
    rows_dir, out_dir, max_n = sys.argv[1], sys.argv[2], int(sys.argv[3])
    os.makedirs(out_dir, exist_ok=True)
    rows = {}
    r = 1
    while os.path.exists(os.path.join(rows_dir, f"row_{r}.txt")):
        rows[r] = read_row(os.path.join(rows_dir, f"row_{r}.txt"))
        r += 1
    complete_up_to = 0
    for n in range(2, max_n + 1):
        pi_n = prime_count(n)
        lines = []
        r = 1
        done = False
        while r in rows and n in rows[r]:
            value, witness = rows[r][n]
            lines.append(f"{n} {r} {value} " + " ".join(witness))
            if value <= pi_n:
                done = True
                break
            r += 1
        if not done:
            print(f"n={n}: incomplete, rows stop at r={r}")
            break
        with open(os.path.join(out_dir, f"n{n:03d}.txt"), "w") as handle:
            handle.write("\n".join(lines) + "\n")
        complete_up_to = n
    print(f"complete for n = 2..{complete_up_to}")


if __name__ == "__main__":
    main()
