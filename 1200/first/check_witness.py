#!/usr/bin/env python3
import json
import sys
from fractions import Fraction


def is_prime(n):
    if n < 2:
        return False
    d = 2
    while d * d <= n:
        if n % d == 0:
            return False
        d += 1
    return True


def decimal12(value):
    scaled = (value.numerator * 10**12 * 2 + value.denominator) // (value.denominator * 2)
    integer_part, fractional_part = divmod(scaled, 10**12)
    return f"{integer_part}.{fractional_part:012d}"


def check_covering(n, residues):
    problems = []
    if not isinstance(n, int) or n < 1:
        return [f"bad N: {n!r}"], None
    seen = set()
    for pair in residues:
        p, a = pair
        if not isinstance(p, int) or not is_prime(p):
            problems.append(f"{p!r} is not a prime")
            continue
        if p > n:
            problems.append(f"prime {p} exceeds N = {n}")
        if p in seen:
            problems.append(f"prime {p} appears twice")
        seen.add(p)
        if not isinstance(a, int) or not 0 <= a < p:
            problems.append(f"residue {a!r} for prime {p} is not in [0, {p})")
    uncovered = [m for m in range(1, n + 1) if not any(m % p == a for p, a in residues)]
    if uncovered:
        problems.append(f"{len(uncovered)} integers in [1, {n}] are not covered, first {uncovered[:10]}")
    total = sum((Fraction(1, p) for p in seen), Fraction(0))
    return problems, total


def check_record(record):
    n = record["N"]
    if record.get("status") == "infinite":
        return [], None, "infinite"
    residues = [tuple(x) for x in record["residues"]]
    problems, total = check_covering(n, residues)
    if total is not None:
        if "P" in record and sorted(record["P"]) != sorted(p for p, _ in residues):
            problems.append("the primes of the residues differ from the field P")
        if "mu_num" in record:
            stated = Fraction(int(record["mu_num"]), int(record["mu_den"]))
            if stated != total:
                problems.append(f"stated mu {stated} differs from the exact sum {total}")
            if Fraction(int(record["mu_num"]), int(record["mu_den"])).denominator != int(record["mu_den"]):
                problems.append("stated fraction is not reduced")
        if "mu_decimal" in record and record["mu_decimal"] != decimal12(total):
            problems.append(f"stated decimal {record['mu_decimal']} differs from {decimal12(total)}")
        if "omitted" in record:
            expected = sorted(p for p in range(2, n + 1) if is_prime(p) and p not in {q for q, _ in residues})
            if sorted(record["omitted"]) != expected:
                problems.append("field omitted is not the complement of P among the primes <= N")
    return problems, total, "finite"


def records_from_file(path):
    with open(path) as handle:
        text = handle.read()
    text = text.strip()
    if not text:
        return []
    if text.startswith("["):
        return json.loads(text)
    out = []
    for line in text.splitlines():
        line = line.strip()
        if line:
            out.append(json.loads(line))
    return out


def main(argv):
    if len(argv) < 2:
        print("usage: check_witness.py FILE [FILE ...]  (JSON lines or a JSON list of records with N and residues)")
        return 2
    failures = 0
    count = 0
    for path in argv[1:]:
        for record in records_from_file(path):
            count += 1
            problems, total, status = check_record(record)
            if problems:
                failures += 1
                print(f"FAIL N={record.get('N')}: " + "; ".join(problems))
            elif status == "infinite":
                print(f"ok   N={record['N']}: no witness (status infinite)")
            else:
                print(f"ok   N={record['N']}: covers [1, {record['N']}] with {len(record['residues'])} primes, sum = {total} = {decimal12(total)}")
    print(f"{count} records, {failures} failures")
    return 1 if failures or count == 0 else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
