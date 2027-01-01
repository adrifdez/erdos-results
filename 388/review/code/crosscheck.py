import sys
import subprocess


def run(cmd):
    out = subprocess.run(cmd, capture_output=True, text=True, check=True).stdout
    if "DONE" not in out:
        raise RuntimeError("no DONE")
    hits = set()
    for line in out.splitlines():
        parts = line.split()
        if parts and parts[0] == "H":
            hits.add((int(parts[1]), int(parts[2])))
    return hits


def main():
    lloop1, lloop2, xloop = sys.argv[1], sys.argv[2], sys.argv[3]
    k52_lo = 893551562749223343345132652559085889781761
    k52_w = 2832310399150842933
    xcases = [
        (10 ** 30 + 12345, 10 ** 17, 0, 0, 10 ** 10, 10 ** 10 + 10 ** 6),
        (10 ** 30 + 12345, 10 ** 17, 5, 3, 10 ** 10, 10 ** 10 + 10 ** 6),
        (3 ** 70 + 7, 4 * 10 ** 18, 1, 1, 3 * 10 ** 11, 3 * 10 ** 11 + 10 ** 6),
    ]
    lcases = [
        (2 ** 130 + 99, 4 * 10 ** 18, 1, 1, 10 ** 6, 3 * 10 ** 6),
        (k52_lo, k52_w, 65536, 17, 65536, 65536 + (1 << 17) * 2 * 10 ** 6),
        (10 ** 36 + 1, 4 * 10 ** 18, 65536, 17, 65536 + (1 << 17) * 7600, 65536 + (1 << 17) * 1007600),
    ]
    all_ok = True
    total_hits = 0
    for n_lo, width, r0, e, xa, xb in xcases:
        n_hi = n_lo + width
        la = max(1, -(-n_lo // (xb * xb)))
        lb = n_hi // (xa * xa)
        h1 = {h for h in run([lloop1, str(n_lo), str(n_hi), str(r0), str(e), str(la), str(lb), "2"]) if xa <= h[1] <= xb}
        h2 = {h for h in run(["python3", lloop2, str(n_lo), str(n_hi), str(r0), str(e), str(la), str(lb)]) if xa <= h[1] <= xb}
        h3 = run(["python3", xloop, str(n_lo), str(n_hi), str(r0), str(e), str(xa), str(xb)])
        ok = h1 == h2 == h3
        all_ok &= ok
        total_hits += len(h1)
        print("N_lo=%d W=%d r0=%d e=%d X=[%d,%d] l=[%d,%d] lloop1=%d lloop2=%d xloop=%d %s" % (
            n_lo, width, r0, e, xa, xb, la, lb, len(h1), len(h2), len(h3), "AGREE" if ok else "DISAGREE"))
    for n_lo, width, r0, e, la, lb in lcases:
        n_hi = n_lo + width
        h1 = run([lloop1, str(n_lo), str(n_hi), str(r0), str(e), str(la), str(lb), "2"])
        h2 = run(["python3", lloop2, str(n_lo), str(n_hi), str(r0), str(e), str(la), str(lb)])
        ok = h1 == h2
        all_ok &= ok
        total_hits += len(h1)
        print("N_lo=%d W=%d r0=%d e=%d l=[%d,%d] lloop1=%d lloop2=%d %s" % (
            n_lo, width, r0, e, la, lb, len(h1), len(h2), "AGREE" if ok else "DISAGREE"))
    print("total hits compared", total_hits)
    print("CROSSCHECK_OVERALL", "PASS" if all_ok else "FAIL")


if __name__ == "__main__":
    main()
