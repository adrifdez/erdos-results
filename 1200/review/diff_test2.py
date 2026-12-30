import json
import random
import subprocess
import sys

from run_bnb import parse_found, primes_up_to, reciprocal_sum, verify_cover


def run(binary, flags, n_max, limit, allowed, extra):
    command = [binary, str(n_max), limit, "--allowed", ",".join(map(str, allowed)), *extra, *flags]
    out = subprocess.run(command, capture_output=True, text=True, check=True).stdout
    return [line for line in out.splitlines() if line.startswith("FOUND")]


def minimum(binary, flags, n_max, allowed):
    found = run(binary, flags, n_max, "100", allowed, ["--minimize", "--cap", "1000000"])
    best = None
    for line in found:
        residues = parse_found(line)
        assert verify_cover(n_max, residues)
        value = reciprocal_sum(residues)
        if best is None or value < best:
            best = value
    return best


def main():
    seed = int(sys.argv[1])
    trials = int(sys.argv[2])
    low_n = int(sys.argv[3]) if len(sys.argv) > 3 else 25
    high_n = int(sys.argv[4]) if len(sys.argv) > 4 else 85
    rng = random.Random(seed)
    failures = 0
    tested = 0
    for trial in range(trials):
        n_max = rng.randint(low_n, high_n)
        primes = primes_up_to(n_max)
        allowed = sorted(set(primes) - set(rng.sample(primes, rng.randint(0, 3))))
        old_min = minimum("./bnb2", [], n_max, allowed)
        new_min = minimum("./bnb5", ["--matching"], n_max, allowed)
        record = {"N": n_max, "allowed_omits": sorted(set(primes) - set(allowed)),
                  "bnb2_min": None if old_min is None else f"{float(old_min):.12f}",
                  "bnb5_min": None if new_min is None else f"{float(new_min):.12f}", "agree": old_min == new_min}
        if old_min is not None:
            above = run("./bnb5", ["--matching"], n_max, f"{float(old_min) + 1e-9:.15f}", allowed, ["--cap", "1"])
            below = run("./bnb5", ["--matching"], n_max, f"{float(old_min) - 1e-9:.15f}", allowed, ["--cap", "1"])
            record["finds_at_min_plus"] = bool(above)
            record["none_at_min_minus"] = not below
            ok = record["agree"] and bool(above) and not below
        else:
            ok = record["agree"]
        tested += 1
        record["ok"] = ok
        if not ok:
            failures += 1
        print(json.dumps(record), flush=True)
    print(json.dumps({"seed": seed, "trials": tested, "failures": failures}), flush=True)


if __name__ == "__main__":
    main()
