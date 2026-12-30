import json
import random
import subprocess
import sys

from run_bnb import primes_up_to


def exists(binary, flags, n_max, limit, allowed):
    command = [binary, str(n_max), f"{limit:.15f}", "--cap", "1", "--allowed", ",".join(map(str, allowed)), *flags]
    out = subprocess.run(command, capture_output=True, text=True, check=True).stdout
    return any(line.startswith("FOUND") for line in out.splitlines())


def main():
    seed = int(sys.argv[1])
    trials = int(sys.argv[2])
    rng = random.Random(seed)
    disagreements = 0
    counts = {"both_found": 0, "both_none": 0}
    for trial in range(trials):
        n_max = rng.randint(20, 75)
        primes = primes_up_to(n_max)
        drop = rng.randint(0, 4)
        allowed = sorted(set(primes) - set(rng.sample(primes, drop)))
        limit = rng.uniform(0.95, 1.6)
        old = exists("./bnb2", [], n_max, limit, allowed)
        new = exists("./bnb5", ["--matching"], n_max, limit, allowed)
        if old != new:
            disagreements += 1
            print(json.dumps({"disagree": True, "N": n_max, "limit": limit, "allowed": allowed, "bnb2": old, "bnb5": new}), flush=True)
        counts["both_found" if old and new else "both_none" if not old and not new else "mixed"] = counts.get("both_found" if old and new else "both_none" if not old and not new else "mixed", 0) + 1
    print(json.dumps({"seed": seed, "trials": trials, "disagreements": disagreements, "counts": counts}), flush=True)


if __name__ == "__main__":
    main()
