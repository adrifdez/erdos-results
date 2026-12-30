#!/usr/bin/env python3
import argparse
import json
import sys
from fractions import Fraction


def primes_up_to(n):
    return [p for p in range(2, n + 1) if all(p % d for d in range(2, int(p**0.5) + 1))]


def decimal_12(value):
    scaled = value * 10**12
    rounded = (scaled.numerator * 2 + scaled.denominator) // (2 * scaled.denominator)
    text = str(rounded).rjust(13, "0")
    return f"{text[:-12]}.{text[-12:]}"


def check_covering(n, classes):
    problems = []
    available = set(primes_up_to(n))
    seen = set()
    for p, a in classes:
        if p not in available:
            problems.append(f"{p} is not a prime <= {n}")
        if p in seen:
            problems.append(f"prime {p} used twice")
        seen.add(p)
        if not 0 <= a < p:
            problems.append(f"residue {a} out of range for {p}")
    uncovered = [x for x in range(1, n + 1) if not any((x - a) % p == 0 for p, a in classes)]
    if uncovered:
        problems.append(f"uncovered: {uncovered[:10]}")
    total = sum((Fraction(1, p) for p, _ in classes), Fraction(0))
    return problems, total


def check_record(record):
    n = record["N"]
    if record.get("status") != "optimal":
        return [], None
    classes = [(int(p), int(a)) for p, a in record["residues"]]
    problems, total = check_covering(n, classes)
    if [p for p, _ in classes] != list(record["P"]):
        problems.append("P does not match residues")
    omitted = sorted(set(primes_up_to(n)) - {p for p, _ in classes})
    if omitted != list(record["omitted"]):
        problems.append("omitted list wrong")
    if Fraction(record["mu"]) != total:
        problems.append(f"sum {total} differs from mu {record['mu']}")
    if decimal_12(total) != record["mu_decimal"]:
        problems.append(f"decimal {decimal_12(total)} differs from {record['mu_decimal']}")
    return problems, total


def parse_classes(text):
    pairs = []
    for item in text.split(","):
        p, a = item.split(":")
        pairs.append((int(p), int(a)))
    return pairs


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("records", nargs="?")
    parser.add_argument("--N", type=int)
    parser.add_argument("--classes")
    parser.add_argument("--mu")
    args = parser.parse_args()
    failures = 0
    if args.classes is not None:
        classes = parse_classes(args.classes)
        problems, total = check_covering(args.N, classes)
        if args.mu is not None and Fraction(args.mu) != total:
            problems.append(f"sum {total} differs from {args.mu}")
        status = "FAIL " + "; ".join(problems) if problems else "OK"
        print(f"N={args.N} sum={total} ({decimal_12(total)}) {status}")
        sys.exit(1 if problems else 0)
    with open(args.records) as handle:
        for line in handle:
            line = line.strip()
            if not line:
                continue
            record = json.loads(line)
            if args.N is not None and record["N"] != args.N:
                continue
            problems, total = check_record(record)
            if total is None:
                print(f"N={record['N']} status={record.get('status')} (no witness)")
                continue
            if problems:
                failures += 1
                print(f"N={record['N']} FAIL " + "; ".join(problems))
            else:
                print(f"N={record['N']} OK mu={record['mu_decimal']} omitted={record['omitted']}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
