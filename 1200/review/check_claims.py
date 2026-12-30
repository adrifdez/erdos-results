import json
import sys
from fractions import Fraction
from math import gcd


def primes_up_to(n):
    return [q for q in range(2, n + 1) if all(q % d for d in range(2, int(q**0.5) + 1))]


def check(record):
    problems = []
    n_max = record["N"]
    primes = primes_up_to(n_max)
    claimed_set = record["P"]
    residues = {}
    for p, a in record["residues"]:
        if p in residues:
            problems.append(f"prime {p} has two residues")
        residues[p] = a
    if sorted(residues) != sorted(claimed_set):
        problems.append("residue primes differ from P")
    if len(set(claimed_set)) != len(claimed_set):
        problems.append("P has repeats")
    if not set(claimed_set) <= set(primes):
        problems.append("P has a non-prime or a prime above N")
    if sorted(set(primes) - set(claimed_set)) != sorted(record["omitted"]):
        problems.append("omitted list is not the complement of P")
    uncovered = [n for n in range(1, n_max + 1) if not any((n - a) % p == 0 for p, a in residues.items())]
    if uncovered:
        problems.append(f"uncovered: {uncovered}")
    total = sum((Fraction(1, p) for p in claimed_set), Fraction(0))
    numerator, denominator = int(record["mu_num"]), int(record["mu_den"])
    if gcd(numerator, denominator) != 1:
        problems.append("fraction not reduced")
    if Fraction(numerator, denominator) != total:
        problems.append(f"sum mismatch: {total} vs {numerator}/{denominator}")
    if f"{float(total):.12f}" != record["mu_decimal"]:
        problems.append(f"decimal mismatch: {float(total):.12f} vs {record['mu_decimal']}")
    redundant = [p for p in claimed_set
                 if all(any((n - a) % q == 0 for q, a in residues.items() if q != p) for n in range(1, n_max + 1))]
    return total, problems, redundant


def main():
    path = sys.argv[1]
    previous = None
    for line in open(path):
        record = json.loads(line)
        total, problems, redundant = check(record)
        note = ""
        if previous is not None and record["N"] == previous[0] + 1:
            n_is_prime = record["N"] in primes_up_to(record["N"])
            if not n_is_prime and total < previous[1]:
                note = "NON-MONOTONE at composite N"
        print(record["N"], "OK" if not problems else "FAIL", f"{float(total):.12f}", problems, "redundant:", redundant, note)
        previous = (record["N"], total)


if __name__ == "__main__":
    main()
