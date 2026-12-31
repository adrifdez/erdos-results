import re
import sys
from fractions import Fraction
from pathlib import Path

PUBLISHED = {
    **{n: Fraction(1) for n in range(1, 13)},
    21: Fraction(147, 128), 22: Fraction(147, 128), 23: Fraction(94, 81), 24: Fraction(341, 288),
    25: Fraction(695, 576), 26: Fraction(206, 169), 27: Fraction(149, 121), 28: Fraction(61, 49),
    29: Fraction(495, 392), 30: Fraction(185, 144), 31: Fraction(1013, 784), 32: Fraction(885, 676),
    33: Fraction(1112, 841), 34: Fraction(1201, 900), 35: Fraction(1290, 961),
}
SECOND_PROGRAM = {
    13: Fraction(145, 144), 14: Fraction(65, 64), 15: Fraction(51, 49), 16: Fraction(53, 50),
    17: Fraction(52, 49), 18: Fraction(119, 108), 19: Fraction(10, 9), 20: Fraction(451, 400),
}
PUBLISHED_NODES = {21: 350809, 28: 85415930, 30: 1478610157}
SECOND_PROGRAM_NODES = {
    28: 85415930, 29: 341376155, 30: 1478610157, 31: 2390773375, 32: 7506935350,
    33: 19082533372, 34: 49671234462, 35: 80605501967,
}


def profile(marks):
    return max(Fraction(marks[k], k * k) for k in range(1, len(marks)))


def is_golomb(marks):
    if marks[0] != 0 or any(a >= b for a, b in zip(marks, marks[1:])):
        return False
    differences = [b - a for i, a in enumerate(marks) for b in marks[i + 1:]]
    return len(differences) == len(set(differences))


def parse(path):
    if not path.exists():
        return None
    text = path.read_text()
    result = re.search(r"^RESULT .*$", text, re.M)
    if not result:
        return None
    nodes = int(re.search(r"nodes (\d+)", result.group(0)).group(1))
    verdict = re.search(r"verdict (\w+)", result.group(0))
    best = re.search(r"best (\d+)/(\d+)", result.group(0))
    found = [list(map(int, line.split(" marks ")[1].split())) for line in text.splitlines() if line.startswith("FOUND")]
    return {
        "nodes": nodes,
        "verdict": verdict.group(1) if verdict else None,
        "best": Fraction(int(best.group(1)), int(best.group(2))) if best else None,
        "found": found,
    }


def main(directory):
    out = Path(directory)
    expected = {**PUBLISHED, **SECOND_PROGRAM}
    passed = failed = 0

    def report(ok, line):
        nonlocal passed, failed
        passed += ok
        failed += not ok
        print(("PASS " if ok else "FAIL ") + line)

    for n in range(21, 33):
        strict = parse(out / f"lt_{n}.txt")
        ok = strict is not None and strict["verdict"] == "NONE" and not strict["found"]
        notes = []
        for name, table in (("published", PUBLISHED_NODES), ("program 2", SECOND_PROGRAM_NODES)):
            if ok and n in table:
                same = strict["nodes"] == table[n]
                ok = ok and same
                notes.append(f"nodes equal to {name}: {same}")
        report(ok, f"n={n} lt {expected[n]}: NONE, nodes {strict and strict['nodes']} {'; '.join(notes)}")
        loose = parse(out / f"le_{n}.txt")
        ruler = loose["found"][-1] if loose and loose["found"] else None
        ok = bool(loose and loose["verdict"] == "FOUND" and ruler and len(ruler) == n + 1
                  and is_golomb(ruler) and profile(ruler) == expected[n])
        report(ok, f"n={n} le {expected[n]}: FOUND, witness checked: {ruler}")
    for n, parts in ((33, 16), (34, 32), (35, 32)):
        results = [parse(out / f"lt_{n}_piece_{p}.txt") for p in range(parts + 1)]
        ok = all(r is not None for r in results)
        if ok:
            pieces_none = all(r["verdict"] == "NONE" and not r["found"] for r in results[:parts])
            prefix_nodes = results[parts]["nodes"]
            total = sum(r["nodes"] for r in results[:parts]) - (parts - 1) * prefix_nodes
            same = total == SECOND_PROGRAM_NODES[n]
            ok = pieces_none and same
            report(ok, f"n={n} lt {expected[n]}: {parts} pieces NONE: {pieces_none}; unsplit nodes {total}, equal to program 2: {same}")
        else:
            report(False, f"n={n} lt: missing pieces")
    for n in range(1, 28):
        result = parse(out / f"min_{n}.txt")
        ruler = result["found"][-1] if result and result["found"] else None
        ok = bool(result and result["best"] == expected[n] and ruler and len(ruler) == n + 1
                  and is_golomb(ruler) and profile(ruler) == expected[n])
        report(ok, f"n={n} min: best {result and result['best']}, expected {expected[n]}, witness checked")
    envelope = parse(out / "mutant_envelope_le_24.txt")
    report(bool(envelope and envelope["verdict"] == "NONE"),
           f"mutant with the non-strict envelope made strict: le at rho_24 says {envelope and envelope['verdict']} (must not be FOUND)")
    comp = parse(out / "mutant_comp_le_24.txt")
    ruler = comp["found"][-1] if comp and comp["found"] else None
    report(bool(comp and ruler and not is_golomb(ruler)),
           f"mutant without the difference test: le at rho_24 gives {ruler}, Golomb: {bool(ruler) and is_golomb(ruler)} (must not be Golomb)")
    gap = parse(out / "mutant_gap_le_24.txt")
    report(bool(gap and gap["verdict"] == "NONE"),
           f"mutant with a gap rule one too strong: le at rho_24 says {gap and gap['verdict']} (must not be FOUND)")
    print(f"SUMMARY passed={passed} failed={failed}")
    return failed == 0


if __name__ == "__main__":
    sys.exit(0 if main(sys.argv[1] if len(sys.argv) > 1 else "out") else 1)
