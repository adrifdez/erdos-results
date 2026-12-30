#!/usr/bin/env python3
import argparse
import itertools
import json
import os
import subprocess
import sys
from fractions import Fraction

from check_witness import check_record, primes_up_to

HERE = os.path.dirname(os.path.abspath(__file__))
PUBLISHED = os.path.join(HERE, "published")
OUT = os.path.join(HERE, "controls_out")
BINARY = os.path.join(HERE, "mu1200")

failures = []


def report(name, ok, detail=""):
    print(f"[{'PASS' if ok else 'FAIL'}] {name}{': ' + detail if detail else ''}", flush=True)
    if not ok:
        failures.append(name)


def read_records(path):
    records = {}
    with open(path) as handle:
        for line in handle:
            line = line.strip()
            if line:
                record = json.loads(line)
                records[record["N"]] = record
    return records


def run_driver(first, last, name, threads, extra_flags=()):
    out = os.path.join(OUT, f"{name}.jsonl")
    state = os.path.join(OUT, f"{name}_state")
    command = [sys.executable, os.path.join(HERE, "driver.py"), "--from", str(first), "--to", str(last), "--out", out,
               "--state", state, "--threads", str(threads), *extra_flags]
    subprocess.run(command, check=True, stdout=subprocess.DEVNULL)
    return read_records(out)


def class_masks(n, p):
    masks = [0] * p
    for x in range(1, n + 1):
        masks[x % p] |= 1 << x
    return masks


def brute_force_mu(n, literal):
    primes = primes_up_to(n)
    full = sum(1 << x for x in range(1, n + 1))
    masks = {p: class_masks(n, p) for p in primes}
    best = None
    for size in range(1, len(primes) + 1):
        for subset in itertools.combinations(primes, size):
            cost = sum((Fraction(1, p) for p in subset), Fraction(0))
            if best is not None and cost >= best:
                continue
            if literal:
                coverable = any(
                    (sum_or(combo) & full) == full for combo in itertools.product(*(masks[p] for p in subset))
                )
            else:
                *head, last = subset
                coverable = False
                for combo in itertools.product(*(masks[p] for p in head)):
                    rest = full & ~sum_or(combo)
                    if rest == 0:
                        coverable = True
                        break
                    lowest = (rest & -rest).bit_length() - 1
                    if rest & ~masks[last][lowest % last] == 0:
                        coverable = True
                        break
            if coverable:
                best = cost
    return best


def sum_or(values):
    total = 0
    for v in values:
        total |= v
    return total


def published_values():
    table = {}
    sets = {}
    with open(os.path.join(PUBLISHED, "moreno_mu_table.json")) as handle:
        for row in json.load(handle):
            table.setdefault(row["N"], []).append(("Moreno", row["mu"], row.get("dec")))
            if "P" in row:
                sets.setdefault(row["N"], []).append(("Moreno", sorted(row["P"])))
    with open(os.path.join(PUBLISHED, "backlands_mu_table_3_78.json")) as handle:
        for row in json.load(handle):
            table.setdefault(row["N"], []).append(("backlands420", row["mu"], row.get("dec")))
            if "P" in row:
                sets.setdefault(row["N"], []).append(("backlands420", sorted(row["P"])))
    with open(os.path.join(PUBLISHED, "backlands_mu_table_79_89.json")) as handle:
        for key, row in json.load(handle).items():
            n = int(key)
            table.setdefault(n, []).append(("backlands420", row["mu"], None))
            sets.setdefault(n, []).append(("backlands420", sorted(row["P"])))
    with open(os.path.join(PUBLISHED, "martini_exact_65_100.json")) as handle:
        for row in json.load(handle):
            n = row["N"]
            table.setdefault(n, []).append(("Martini", f"{row['num']}/{row['den']}", row["decimal"]))
            omitted = set(row["omit"])
            sets.setdefault(n, []).append(("Martini", sorted(p for p in primes_up_to(n) if p not in omitted)))
    return table, sets


def same_value(mine, theirs):
    if theirs in ("infinite", None):
        return mine == "infinite"
    if mine == "infinite":
        return False
    return Fraction(mine) == Fraction(theirs)


def significant_digits_agree(mine_fraction, published_decimal, digits=10):
    value = Fraction(mine_fraction)
    published = Fraction(published_decimal)
    scale = Fraction(10) ** (digits - 1)
    return abs(value - published) * scale < Fraction(1, 2) * max(value, Fraction(1))


def run_binary(arguments):
    result = subprocess.run([BINARY, *arguments], capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(result.stderr)
    return json.loads(result.stdout.strip().splitlines()[-1])


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--threads", type=int, default=int(os.environ.get("THREADS", "8")))
    parser.add_argument("--brute-max", type=int, default=28)
    parser.add_argument("--literal-max", type=int, default=20)
    args = parser.parse_args()
    os.makedirs(OUT, exist_ok=True)

    records = run_driver(2, 100, "main_2_100", args.threads)
    bad = [n for n in range(2, 101) if n not in records or check_record(records[n])[0]]
    report("main program N=2..100 ran and every witness checks", not bad, f"bad N: {bad}" if bad else "99 records")

    for n in range(2, args.brute_max + 1):
        brute = brute_force_mu(n, literal=False)
        mine = records[n]["mu"]
        ok = (brute is None and mine == "infinite") or (brute is not None and mine != "infinite" and Fraction(mine) == brute)
        report(f"brute force N={n}", ok, f"brute={brute} main={mine}")
    for n in range(2, args.literal_max + 1):
        literal = brute_force_mu(n, literal=True)
        shortcut = brute_force_mu(n, literal=False)
        report(f"literal brute force equals shortcut brute force N={n}", literal == shortcut, f"{literal}")

    table, sets = published_values()
    for n in range(2, 101):
        mine = records[n]
        for source, value, decimal in table.get(n, []):
            report(f"published {source} N={n}", same_value(mine["mu"], value), f"published={value} main={mine['mu']}")
            if decimal and mine["mu"] != "infinite":
                report(f"published decimal {source} N={n}", significant_digits_agree(mine["mu"], decimal),
                       f"{decimal} vs {mine['mu_decimal']}")
        for source, prime_set in sets.get(n, []):
            report(f"published optimal set {source} N={n}", sorted(mine["P"]) == prime_set,
                   f"published omits {sorted(set(primes_up_to(n)) - set(prime_set))}, main omits {mine['omitted']}")

    fresh = run_driver(90, 100, "fresh_90_100", args.threads, ("--no-reuse", "--no-seed", "--no-probe"))
    for n in range(90, 101):
        report(f"no reuse and no seed gives the same mu N={n}", fresh[n]["mu"] == records[n]["mu"],
               f"{fresh[n]['mu_decimal']} vs {records[n]['mu_decimal']}")

    witness = records[100]
    classes = [(p, a) for p, a in witness["residues"]]
    changed = None
    for k, (p, a) in enumerate(classes):
        candidate = classes[:k] + [(p, (a + 1) % p)] + classes[k + 1:]
        uncovered = [x for x in range(1, 101) if not any((x - b) % q == 0 for q, b in candidate)]
        if uncovered:
            changed = candidate
            break
    text = ",".join(f"{p}:{a}" for p, a in changed)
    result = subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), "--N", "100", "--classes", text],
                            capture_output=True, text=True)
    report("must fail: N=100 witness with one residue changed", result.returncode != 0, result.stdout.strip())
    removed = classes[1:]
    text = ",".join(f"{p}:{a}" for p, a in removed)
    result = subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), "--N", "100", "--classes", text],
                            capture_output=True, text=True)
    report(f"must fail: N=100 witness with prime {classes[0][0]} removed", result.returncode != 0, result.stdout.strip())
    text = ",".join(f"{p}:{a}" for p, a in classes)
    result = subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), "--N", "100", "--classes", text,
                             "--mu", witness["mu"]], capture_output=True, text=True)
    report("must pass: N=100 witness unchanged", result.returncode == 0, result.stdout.strip())

    for n in (20, 60, 83, 100):
        mu = Fraction(records[n]["mu"])
        below = mu - Fraction(1, 10**15)
        record = run_binary(["--N", str(n), "--threads", str(args.threads), "--upper", f"{below.numerator}/{below.denominator}"])
        report(f"must fail: N={n} with U = mu - 1e-15", record["status"] == "none_at_or_below_upper", record["status"])
        record = run_binary(["--N", str(n), "--threads", str(args.threads), "--upper", f"{mu.numerator}/{mu.denominator}"])
        report(f"must pass: N={n} with U = mu", record.get("mu") == records[n]["mu"], record.get("mu_decimal", record["status"]))

    print()
    if failures:
        print(f"{len(failures)} control(s) FAILED")
        sys.exit(1)
    print("all controls passed")


if __name__ == "__main__":
    main()
