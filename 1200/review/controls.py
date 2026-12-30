import json
import os
import subprocess
import sys
import time
from decimal import Decimal
from fractions import Fraction

from run_bnb import (fraction_to_decimal_string, parse_found, primes_up_to, reciprocal_sum, sets_in_window,
                     verify_cover)

PUBLISHED_41_64 = {
    41: "1.364482528370", 42: "1.373635846448", 43: "1.140369921271", 44: "1.140369921271",
    45: "1.297512778414", 46: "1.387738342324", 47: "1.161646517016", 48: "1.161646517016",
    49: "1.161646517016", 50: "1.328313183682", 51: "1.328313183682", 52: "1.328313183682",
    53: "1.312698349590", 54: "1.347181108211", 55: "1.347181108211", 56: "1.412265449157",
    57: "1.412265449157", 58: "1.446031682923", 59: "1.364130260753", 60: "1.364130260753",
    61: "1.213857036709", 62: "1.213857036709", 63: "1.213857036709", 64: "1.213857036709",
}

BINARY = os.environ.get("REFEREE_BINARY", "./bnb2")
EXTRA_FLAGS = os.environ.get("REFEREE_FLAGS", "").split()
LOG_NAME = os.environ.get("REFEREE_LOG", "controls.log")


def exact_from_decimal(n_max, text):
    target = Fraction(Decimal(text))
    tolerance = Fraction(1, 10**12)
    matches = sets_in_window(primes_up_to(n_max), target - tolerance, target + tolerance)
    return matches


def run_binary(arguments):
    started = time.time()
    out = subprocess.run([BINARY, *map(str, arguments), *EXTRA_FLAGS], capture_output=True, text=True, check=True).stdout
    found = [line for line in out.splitlines() if line.startswith("FOUND")]
    done = [line for line in out.splitlines() if line.startswith("DONE") or line.startswith("CAP")]
    return found, done, round(time.time() - started, 3)


def best_cover(n_max, found_lines):
    best = None
    for line in found_lines:
        residues = parse_found(line)
        if not verify_cover(n_max, residues):
            raise RuntimeError(f"bad cover {line}")
        value = reciprocal_sum(residues)
        if best is None or value < best[0]:
            best = (value, residues)
    return best


def published_values():
    table = {}
    for n_max, text in PUBLISHED_41_64.items():
        matches = exact_from_decimal(n_max, text)
        if len(matches) != 1:
            raise RuntimeError(f"N={n_max}: {len(matches)} sets match {text}")
        table[n_max] = (reciprocal_sum(matches[0]), sorted(set(primes_up_to(n_max)) - set(matches[0])), "e7upng")
    for record in json.load(open("published_65_100.json")):
        table[record["N"]] = (Fraction(int(record["num"]), int(record["den"])), record["omit"], "rolottr")
    return table


def confirm(n_max, claim):
    delta = Fraction(1, 10**9)
    window = sets_in_window(primes_up_to(n_max), claim - delta, claim)
    limit = fraction_to_decimal_string(claim - delta / 2)
    found, done, seconds = run_binary([n_max, limit, "--cap", "100000"])
    below = [line for line in found if reciprocal_sum(parse_found(line)) < claim]
    window_feasible = []
    for chosen in window:
        wfound, _, _ = run_binary([n_max, "100", "--cap", "1", "--allowed", ",".join(map(str, chosen))])
        window_feasible.append(bool(wfound))
    return {"below": len(below), "window_sets": len(window), "window_feasible": window_feasible,
            "seconds": seconds, "done": done[-1] if done else None}


def main():
    log = open(LOG_NAME, "a")

    def emit(record):
        log.write(json.dumps(record) + "\n")
        log.flush()
        print(json.dumps(record), flush=True)

    table = published_values()
    emit({"event": "published_loaded", "count": len(table)})
    mode = sys.argv[1] if len(sys.argv) > 1 else "all"

    if mode in ("all", "confirm"):
        for n_max in sorted(table):
            claim, omitted, source = table[n_max]
            result = confirm(n_max, claim)
            ok = result["below"] == 0 and not any(result["window_feasible"])
            emit({"event": "confirm_published", "N": n_max, "source": source, "ok": ok} | result)

    if mode in ("all", "mustfail"):
        for n_max in sorted(table):
            claim, omitted, source = table[n_max]
            false_claim = claim + Fraction(1, 10**9)
            found, done, seconds = run_binary([n_max, fraction_to_decimal_string(false_claim), "--cap", "1"])
            best = best_cover(n_max, found)
            ok = best is not None and best[0] < false_claim
            emit({"event": "mustfail_false_claim", "N": n_max, "ok": ok, "found_value": None if best is None else f"{float(best[0]):.12f}",
                  "seconds": seconds})

    if mode in ("all", "scratch"):
        for n_max in range(2, 101):
            found, done, seconds = run_binary([n_max, "100", "--minimize", "--cap", "1000000"])
            best = best_cover(n_max, found)
            entry = {"event": "from_scratch", "N": n_max, "seconds": seconds,
                     "mu": None if best is None else str(best[0]),
                     "mu_decimal": None if best is None else f"{float(best[0]):.12f}",
                     "omitted": None if best is None else sorted(set(primes_up_to(n_max)) - set(best[1]))}
            if n_max in table:
                entry["matches_published"] = best is not None and best[0] == table[n_max][0]
                entry["published_omitted"] = table[n_max][1]
            emit(entry)

    if mode in ("all", "infeasible"):
        cases = [
            (4, None), (6, None), (10, None),
            (60, [3, 5, 7]),
            (100, [p for p in primes_up_to(100) if p not in (2, 3)]),
            (100, [p for p in primes_up_to(100) if p not in (2, 5)]),
            (64, [p for p in primes_up_to(64) if p not in (2, 3)]),
        ]
        for n_max, allowed in cases:
            arguments = [n_max, "100", "--cap", "1"]
            if allowed:
                arguments += ["--allowed", ",".join(map(str, allowed))]
            found, done, seconds = run_binary(arguments)
            emit({"event": "must_be_infeasible", "N": n_max, "allowed": allowed if allowed else "all primes <= N",
                  "found": len(found), "ok": not found, "seconds": seconds})

    if mode in ("all", "sat"):
        for n_max in range(2, 33):
            sat_out = subprocess.run(["python3", "referee.py", "./oracle", str(n_max), "--thresholds", "none"],
                                     capture_output=True, text=True, check=True).stdout
            sat_summary = json.loads(sat_out.strip().splitlines()[-1])
            found, done, seconds = run_binary([n_max, "100", "--minimize", "--cap", "1000000"])
            best = best_cover(n_max, found)
            bnb_mu = None if best is None else str(best[0])
            emit({"event": "sat_vs_bnb", "N": n_max, "sat_mu": sat_summary["mu"], "bnb_mu": bnb_mu,
                  "agree": sat_summary["mu"] == bnb_mu, "sat_seconds": sat_summary["seconds"]})


if __name__ == "__main__":
    main()
