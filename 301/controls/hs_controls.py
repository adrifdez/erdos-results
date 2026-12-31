import json
import os
import random
import subprocess
import sys

HS = sys.argv[1]
VERIFY = sys.argv[2]
OUT = sys.argv[3]


def main():
    failures = 0
    with open(os.path.join(OUT, "state.jsonl")) as handle:
        records = [json.loads(line) for line in handle if line.strip()]
    rng = random.Random(301)
    for record in records:
        if record["verdict"] != "NONE":
            continue
        n, k = record["N"], record["K"]
        pool = os.path.join(OUT, "pools", f"pool_{n}.txt")
        result = subprocess.run([HS, str(n), str(n - k + 1), pool], capture_output=True, text=True)
        found = "verdict FOUND" in result.stdout
        with open(pool) as handle:
            lines = [line.split() for line in handle if line.strip()]
        broken = [list(line) for line in lines]
        victim = rng.randrange(len(broken))
        position = rng.randrange(len(broken[victim]))
        value = int(broken[victim][position])
        broken[victim][position] = str(value + 1 if value < n else value - 1)
        broken_path = os.path.join(OUT, "check_broken_pool.txt")
        with open(broken_path, "w") as handle:
            handle.write("\n".join(" ".join(line) for line in broken) + "\n")
        rejected = subprocess.run([sys.executable, VERIFY, str(n), broken_path], capture_output=True, text=True).returncode != 0
        bad = not found or not rejected
        failures += bad
        print(f"N={n} budget+1={n - k + 1} hitting_set {'FOUND' if found else 'MISSING'} broken_pool {'REJECTED' if rejected else 'ACCEPTED'} {'FAIL' if bad else 'PASS'}", flush=True)
    print(f"hitting set controls failures {failures}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
