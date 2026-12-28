#!/usr/bin/env python3
import sys
from collections import Counter


def read_proof(data):
    if any(byte not in b"0123456789 -d\n" for byte in data):
        position = 0
        while position < len(data):
            kind = chr(data[position])
            position += 1
            clause = []
            while True:
                value = shift = 0
                while True:
                    byte = data[position]
                    position += 1
                    value |= (byte & 127) << shift
                    shift += 7
                    if byte < 128:
                        break
                if value == 0:
                    break
                clause.append(-(value >> 1) if value & 1 else value >> 1)
            yield kind, tuple(sorted(clause))
        return
    for line in data.decode().splitlines():
        parts = line.split()
        kind = "d" if parts[0] == "d" else "a"
        yield kind, tuple(sorted(int(x) for x in parts if x not in ("d", "0")))


def follows(clauses, clause):
    false = {literal for literal in clause}
    changed = True
    while changed:
        changed = False
        for candidate in clauses:
            left = [x for x in candidate if x not in false]
            if any(-x in false for x in left):
                continue
            if not left:
                return True
            if len(left) == 1:
                false.add(-left[0])
                changed = True
    return False


formula = Counter()
for line in open(sys.argv[1]):
    if line[0] not in "pc":
        formula[tuple(sorted(int(x) for x in line.split()[:-1]))] += 1
verified = () in formula
for kind, clause in read_proof(open(sys.argv[2], "rb").read()):
    if verified:
        break
    if kind == "d":
        formula[clause] -= 1
        if formula[clause] <= 0:
            del formula[clause]
        continue
    if not follows(formula, clause):
        break
    formula[clause] += 1
    verified = clause == ()
print("s VERIFIED" if verified or follows(formula, ()) else "s NOT VERIFIED")
