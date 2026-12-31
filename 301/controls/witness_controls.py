import json
import subprocess
import sys

CHECKER = sys.argv[1]
STATE = sys.argv[2]
SCRATCH = sys.argv[3]
PROGRAM_ONE = sys.argv[4] if len(sys.argv) > 4 else None
ONLY = {int(x) for x in sys.argv[5].split(",")} if len(sys.argv) > 5 and sys.argv[5] else None


def verdict(n, members):
    with open(SCRATCH, "w") as handle:
        handle.write(" ".join(map(str, members)))
    result = subprocess.run([sys.executable, CHECKER, str(n), SCRATCH], capture_output=True, text=True)
    second = "FREE" if "verdict FREE" in result.stdout else "NOT_FREE" if "NOT_FREE" in result.stdout else "ERROR"
    if not PROGRAM_ONE:
        return second
    result = subprocess.run([PROGRAM_ONE, "check", str(n), SCRATCH], capture_output=True, text=True)
    first = "FREE" if "relations NONE" in result.stdout else "NOT_FREE" if "relations FOUND" in result.stdout else "ERROR"
    return second if first == second else f"DISAGREE({first},{second})"


def main():
    failures = 0
    with open(STATE) as handle:
        records = [json.loads(line) for line in handle if line.strip()]
    for record in records:
        n = record["N"]
        if "witness" not in record or (ONLY and n not in ONLY):
            continue
        witness = record["witness"]
        base = verdict(n, witness)
        extended = [verdict(n, sorted(witness + [x])) for x in range(1, n + 1) if x not in witness]
        bad = base != "FREE" or any(v != "NOT_FREE" for v in extended)
        failures += bad
        print(f"N={n} size {len(witness)} witness {base} plus_one_not_free {sum(v == 'NOT_FREE' for v in extended)}/{len(extended)} {'FAIL' if bad else 'PASS'}", flush=True)
    print(f"witness controls failures {failures}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
