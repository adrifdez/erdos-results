import re
import sys
from math import lcm


def parse_pairs(text):
    return [(int(m), int(a)) for m, a in re.findall(r"(\d+):(-?\d+)", text)]


def uncovered(pairs):
    L = lcm(*[m for m, _ in pairs])
    hit = bytearray(L)
    for m, a in pairs:
        for x in range(a % m, L, m):
            hit[x] = 1
    return L, [x for x in range(L) if not hit[x]]


def check_line(line, expected_moduli=None):
    match = re.search(r"residues=(\S+)", line)
    body = match.group(1) if match else line
    pairs = parse_pairs(body)
    if not pairs:
        return None
    moduli = sorted(m for m, _ in pairs)
    if len(set(moduli)) != len(moduli):
        return "duplicate moduli"
    if expected_moduli is not None and moduli != sorted(expected_moduli):
        return "moduli differ from the stated set"
    L, missing = uncovered(pairs)
    if missing:
        return f"lcm {L}: {len(missing)} residues uncovered, first {missing[:5]}"
    return "ok"


if __name__ == "__main__":
    failures = 0
    checked = 0
    for path in sys.argv[1:]:
        with open(path) as handle:
            for number, line in enumerate(handle, 1):
                if line.startswith("#") or not line.strip():
                    continue
                if "verdict=" in line and "verdict=COVERS" not in line:
                    continue
                expected = None
                stated = re.search(r"moduli=([\d,]+)", line)
                if stated:
                    expected = [int(v) for v in stated.group(1).split(",")]
                outcome = check_line(line, expected)
                if outcome is None:
                    continue
                checked += 1
                print(f"{path}:{number}: {outcome}")
                if outcome != "ok":
                    failures += 1
    print(f"checked {checked} coverings, {failures} failures")
    sys.exit(1 if failures else 0)
