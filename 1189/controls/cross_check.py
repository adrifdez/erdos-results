import glob
import json
import os
import sys
from math import gcd


def lcm_of(values):
    result = 1
    for value in values:
        result = result * value // gcd(result, value)
    return result


def covers(system):
    period = lcm_of(m for m, _ in system)
    hit = bytearray(period)
    for m, a in system:
        start = a % m
        hit[start::m] = b"\x01" * len(range(start, period, m))
    return hit.count(0) == 0


def program1_decisions(ledger_path):
    decisions = {}
    with open(ledger_path) as handle:
        for line in handle:
            record = json.loads(line)
            verdict = {"COVERS": "COVERS", "NO_COVER": "NOT_COVERING"}[record["verdict"]]
            system = [(m, record["residues"][str(m)]) for m in record["moduli"]] if verdict == "COVERS" else None
            decisions[frozenset(record["moduli"])] = (verdict, system)
    return decisions


def program2_decisions(out_dir):
    decisions = {}
    for path in sorted(glob.glob(os.path.join(out_dir, "*_full.txt")) + glob.glob(os.path.join(out_dir, "*_minus_*.txt"))):
        with open(path) as handle:
            fields = dict(token.split("=", 1) for token in handle.readline().split() if "=" in token)
        moduli = [int(x) for x in fields["moduli"].split(",")]
        system = None
        if fields["verdict"] == "COVERS":
            system = [tuple(int(x) for x in pair.split(":")) for pair in fields["residues"].split(",")]
        decisions[frozenset(moduli)] = (fields["verdict"], system)
    return decisions


def main(ledger_path, out_dir):
    first = program1_decisions(ledger_path)
    second = program2_decisions(out_dir)
    failures = 0
    for label, decisions in (("program 1", first), ("program 2", second)):
        for moduli, (verdict, system) in decisions.items():
            if verdict == "COVERS" and not (covers(system) and {m for m, _ in system} == set(moduli)):
                print(f"FAIL {label} witness for {sorted(moduli)}")
                failures += 1
    common = sorted(set(first) & set(second), key=lambda s: (len(s), sorted(s)))
    for moduli in common:
        agree = first[moduli][0] == second[moduli][0]
        failures += not agree
        print(f"{'agree' if agree else 'DISAGREE'} size={len(moduli)} {first[moduli][0]} {second[moduli][0]} {sorted(moduli)}")
    print(f"program 1 decisions={len(first)} program 2 decisions={len(second)} common={len(common)}")
    print("PASS" if failures == 0 else f"FAIL {failures}")
    return failures


sys.exit(main(sys.argv[1], sys.argv[2]))
