import sys
import json
import random
import subprocess
from gmpy2 import mpz, isqrt


def run(cmd):
    out = subprocess.run(cmd, capture_output=True, text=True, check=True).stdout
    hits = set()
    stat = None
    for line in out.splitlines():
        parts = line.split()
        if parts and parts[0] == "H":
            hits.add((int(parts[1]), int(parts[2])))
        elif parts and parts[0] == "STAT":
            stat = line
    if "DONE" not in out:
        raise RuntimeError("no DONE from " + " ".join(cmd))
    return hits, stat


def main():
    params = json.load(open(sys.argv[1]))
    lloop1 = sys.argv[2]
    lloop2 = sys.argv[3]
    span = int(sys.argv[4]) if len(sys.argv) > 4 else 2000
    rng = random.Random(388)
    e = params["e"]
    r0 = params["r0"]
    mod = 1 << e
    c_abs = -int(params["c"])
    width = int(params["W"])
    l_min = params["l_min"]
    l_max = params["l_max"]
    l_last = l_min + ((l_max - l_min) // mod) * mod
    picks = [l_min, l_last]
    for _ in range(3):
        picks.append(l_min + rng.randrange((l_max - l_min) // mod + 1) * mod)
    failures = 0
    cases = 0
    for lp in picks:
        Xp = int(isqrt(mpz(c_abs) // lp))
        if Xp % 2 == 0:
            Xp += 1
        value = lp * Xp * Xp
        for delta, expect in ((0, True), (width, True), (width // 3, True), (-1, False), (width + 1, False)):
            n_lo = value - delta
            n_hi = n_lo + width
            for la, lb in ((max(1, lp - span * mod), lp + span * mod), (lp, lp + span * mod), (max(1, lp - span * mod), lp)):
                for name, prog in (("lloop1", [lloop1, str(n_lo), str(n_hi), str(r0), str(e), str(la), str(lb), "2"]),
                                   ("lloop2", ["python3", lloop2, str(n_lo), str(n_hi), str(r0), str(e), str(la), str(lb)])):
                    hits, stat = run(prog)
                    found = (lp, Xp) in hits
                    ok = found == expect
                    cases += 1
                    if not ok:
                        failures += 1
                    print("%s l=%d X=%d delta=%d range=[%d,%d] expect=%s found=%s hits=%d %s" % (name, lp, Xp, delta, la, lb, expect, found, len(hits), "PASS" if ok else "FAIL"))
    print("planted cases", cases, "failures", failures)
    print("PLANTED_OVERALL", "PASS" if failures == 0 else "FAIL")


if __name__ == "__main__":
    main()
