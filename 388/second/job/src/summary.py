import argparse
import math
import os
import sys
from fractions import Fraction

import gmpy2
from gmpy2 import mpz


def read_params(path):
    values = {}
    with open(path) as fh:
        for line in fh:
            parts = line.split()
            if parts and parts[0] != "DQ":
                values[parts[0]] = parts[1]
    return values


def read_dq(path):
    coeffs = {}
    with open(path) as fh:
        for line in fh:
            parts = line.split()
            if parts and parts[0] == "DQ":
                coeffs[int(parts[1])] = int(parts[2])
    return coeffs


def poly_mul(a, b):
    out = [0] * (len(a) + len(b) - 1)
    for i, x in enumerate(a):
        if x:
            for j, y in enumerate(b):
                out[i + j] += x * y
    return out


def runge_recheck(k, d, dq, c, cp):
    m = k // 2
    f = [1]
    for i in range(1, m + 1):
        f = poly_mul(f, [-(2 * i - 1) ** 2, 0, 1])
    f[0] += 4 ** m
    q = [Fraction(dq.get(e, 0), d) for e in range(m + 1)]
    if sorted(dq) != list(range(m + 1)) or q[m] != 1:
        return False
    s = [Fraction(x) for x in f]
    for e, v in enumerate(poly_mul(q, q)):
        s[e] -= v
    if any(s[e] != 0 for e in range(m - 1, 2 * m + 1)):
        return False
    if any(x != 0 for e, x in enumerate(s) if e % 2 == 1) or any(x != 0 for e, x in enumerate(q) if e % 2 == 1):
        return False
    denominators = math.lcm(*[x.denominator for x in q])
    return denominators == d and s[m - 2] == 2 * c and cp == s[m - 4] / 2 - c * q[m - 2]


def read_records(path):
    with open(path) as fh:
        lines = [line.rstrip("\n") for line in fh if line.strip()]
    return lines


def plan_tag(path):
    lines = read_records(path)
    tags = [line.split()[1] for line in lines if line.startswith("tag ")]
    if len(tags) != 1 or lines[-1] != "end":
        sys.exit(f"bad plan file {path}")
    return tags[0], lines


def key_value(lines, key):
    for line in lines:
        parts = line.split()
        if parts and parts[0] == key:
            return parts[1]
    sys.exit(f"missing {key}")


def pk_plus_one(k, x):
    value = mpz(1)
    for j in range(k):
        value *= x + j
    return value + 1


def f_of(k, big_x):
    m = k // 2
    value = mpz(1)
    square = big_x * big_x
    for i in range(1, m + 1):
        value *= square - (2 * i - 1) ** 2
    return value + mpz(4) ** m


def x_of_l(lo, l):
    quotient = -((-lo) // l)
    root, rem = gmpy2.isqrt_rem(quotient)
    return root + 1 if rem else root


def sieve_part(xdir, k, problems, report):
    tag, plan = plan_tag(os.path.join(xdir, "plan.txt"))
    nres = int(key_value(plan, "wheel_residues_total"))
    nchunks = int(key_value(plan, "chunks"))
    xa = int(key_value(plan, "xa"))
    xb = int(key_value(plan, "xb"))
    covered = []
    totals = {"class_candidates": 0, "stage2_survivors": 0, "final_survivors": 0, "seconds": 0.0}
    survivors = []
    for c in range(nchunks):
        path = os.path.join(xdir, f"chunk_{c:06d}.txt")
        if not os.path.exists(path):
            problems.append(f"missing sieve chunk {c}")
            continue
        lines = read_records(path)
        if lines[0] != f"tag {tag}" or lines[-1] != "end":
            problems.append(f"bad sieve chunk {c}")
            continue
        for line in lines:
            parts = line.split()
            if parts[0] == "chunk":
                covered.append((int(parts[3]), int(parts[5])))
            elif parts[0] in ("class_candidates", "stage2_survivors", "final_survivors"):
                totals[parts[0]] += int(parts[1])
            elif parts[0] == "seconds":
                totals["seconds"] += float(parts[1])
            elif parts[0] == "survivor":
                survivors.append((int(parts[2]), int(parts[4])))
    covered.sort()
    position = 0
    for begin, end in covered:
        if begin != position:
            problems.append(f"sieve residue indices not tiled at {position}")
        position = end
    if position != nres:
        problems.append(f"sieve residue indices end at {position}, expected {nres}")
    if len(survivors) != totals["final_survivors"]:
        problems.append("survivor list length differs from count")
    checked = []
    for x, flag in survivors:
        exact = 1 if gmpy2.is_square(pk_plus_one(k, x)) else 0
        if exact != flag:
            problems.append(f"survivor {x}: program says square={flag}, gmpy2 says {exact}")
        checked.append((x, flag, exact))
    report.append(f"sieve x range: {xa} <= x <= {xb}")
    for line in plan:
        if line.split()[0] in ("W", "wheel", "stage2", "stage3", "wheel_residues_total", "chunks"):
            report.append(f"sieve {line}")
    report.append(f"sieve class candidates (x in allowed wheel classes): {totals['class_candidates']}")
    report.append(f"sieve survivors after wheel and stage 2: {totals['stage2_survivors']}")
    report.append(f"sieve survivors after all primes: {totals['final_survivors']}")
    for x, flag, exact in checked:
        report.append(f"sieve survivor x {x} P_k(x)+1 square (program) {flag} (gmpy2) {exact}")
    report.append(f"sieve CPU seconds: {totals['seconds']:.1f}")
    return xa, xb, [x for x, flag, exact in checked if exact == 1]


def loop_part(ldir, k, lo, hi, x1_big, problems, report):
    tag, plan = plan_tag(os.path.join(ldir, "lplan.txt"))
    l_begin = int(key_value(plan, "l_begin"))
    l_end = int(key_value(plan, "l_end"))
    nblocks = int(key_value(plan, "blocks"))
    if mpz(key_value(plan, "Lo")) != lo or mpz(key_value(plan, "Hi")) != hi:
        problems.append("l loop ran with a different window")
    covered = []
    tested = 0
    seconds = 0.0
    hits = []
    counters = {"gmp_steps": 0, "fast_steps": 0, "fallbacks": 0, "corrections": 0}
    for b in range(nblocks):
        path = os.path.join(ldir, f"block_{b:06d}.txt")
        if not os.path.exists(path):
            problems.append(f"missing l block {b}")
            continue
        lines = read_records(path)
        if lines[0] != f"tag {tag}" or lines[-1] != "end":
            problems.append(f"bad l block {b}")
            continue
        for line in lines:
            parts = line.split()
            if parts[0] == "block":
                covered.append((int(parts[3]), int(parts[5])))
            elif parts[0] == "tested":
                tested += int(parts[1])
            elif parts[0] == "gmp_steps":
                for i in range(0, len(parts), 2):
                    counters[parts[i]] += int(parts[i + 1])
            elif parts[0] == "seconds":
                seconds += float(parts[1])
            elif parts[0] == "hit":
                fields = dict(zip(parts[1::2], parts[2::2]))
                hits.append(fields)
    covered.sort()
    position = l_begin
    for begin, end in covered:
        if begin != position:
            problems.append(f"l blocks not tiled at {position}")
        position = end + 1
    if position != l_end + 1:
        problems.append(f"l blocks end at {position - 1}, expected {l_end}")
    if tested != l_end - l_begin + 1:
        problems.append(f"tested {tested} values of l, expected {l_end - l_begin + 1}")
    report.append(f"l range: {l_begin} <= l <= {l_end} ({l_end - l_begin + 1} values)")
    report.append(f"l values tested: {tested}")
    report.append(
        "l loop steps: gmp {gmp_steps}, fast {fast_steps}, fallbacks {fallbacks}, corrections {corrections}".format(
            **counters))
    report.append(f"l loop CPU seconds: {seconds:.1f}")
    report.append(f"window hits: {len(hits)}")
    found = []
    for h in hits:
        l = int(h["l"])
        big_x = mpz(h["X"])
        t = l * big_x * big_x
        recomputed = x_of_l(lo, l)
        in_window = lo <= t <= hi
        square = 1 if gmpy2.is_square(f_of(k, big_x)) else 0
        odd = int(big_x % 2)
        consistent = recomputed == big_x and in_window and square == int(h["F_square"]) and odd == int(h["odd"])
        if not consistent:
            problems.append(f"window hit l={l} failed re-verification")
        report.append(
            f"hit l {l} X {big_x} offset {t - lo} X_odd {odd} X_ge_X1 {int(big_x >= x1_big)} "
            f"F_square (program) {h['F_square']} (gmpy2) {square} reverified {int(consistent)}")
        if square and odd:
            found.append(int((big_x - (k - 1)) // 2))
    return l_begin, l_end, found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--params", required=True)
    ap.add_argument("--proof-log", required=True)
    ap.add_argument("--xdir", required=True)
    ap.add_argument("--ldir", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--partial", action="store_true")
    args = ap.parse_args()
    params = read_params(args.params)
    k = int(params["k"])
    x1 = int(params["x1"])
    x1_big = int(params["X1"])
    c = Fraction(int(params["c_num"]), int(params["c_den"]))
    cp = Fraction(int(params["cp_num"]), int(params["cp_den"]))
    eps = Fraction(int(params["eps_num"]), int(params["eps_den"]))
    lo = mpz(params["Lo"])
    hi = mpz(params["Hi"])
    big_l = int(params["L"])
    problems = []
    report = []
    with open(args.proof_log) as fh:
        proof = fh.read()
    if params.get("proof_ok") != "1" or "ENCLOSURE_AND_DATA_OK 1" not in proof:
        problems.append("enclosure proof or Runge data check failed")
    d = int(params["D"])
    if eps != 2 * abs(cp) / Fraction(x1_big) ** 2:
        problems.append("eps does not match 2|c'|/X1^2")
    if lo != math.floor(d * abs(c)) + 1 or hi != math.ceil(d * (abs(c) + eps)) - 1:
        problems.append("window bounds do not match c and eps")
    if big_l != hi // (x1_big * x1_big):
        problems.append("L does not match floor(Hi/X1^2)")
    if x1_big != 2 * x1 + k - 1:
        problems.append("X1 != 2 x1 + k - 1")
    runge_ok = runge_recheck(k, d, read_dq(args.params), c, cp)
    if not runge_ok:
        problems.append("independent recheck of Q, D, c, c' failed")
    if not (c < 0 and cp < 0):
        problems.append("sign assumption c < 0, c' < 0 fails")
    header = [
        f"k {k}",
        f"x1 {x1}",
        f"X1 {x1_big}",
        f"D {d}",
        f"c {c}",
        f"|c| {abs(c)}",
        f"c' {cp}",
        f"eps = 2|c'|/X1^2 = {eps} (about {float(eps):.6e})",
        f"window for l*X^2: Lo {lo} <= l*X^2 <= Hi {hi}",
        f"L = floor(Hi/X1^2) = {big_l}",
        f"enclosure proof log: {os.path.basename(args.proof_log)} (ENCLOSURE_AND_DATA_OK 1: {int('ENCLOSURE_AND_DATA_OK 1' in proof)})",
        f"Python recheck of Q (deg(F - Q^2) = m - 2, D), c = lc(F - Q^2)/2, c' = s_(m-4)/2 - c q_(m-2): {int(runge_ok)}",
    ]
    xa, xb, sieve_solutions = sieve_part(args.xdir, k, problems, report)
    l_begin, l_end, loop_solutions = loop_part(args.ldir, k, lo, hi, x1_big, problems, report)
    if not args.partial:
        if xa != 1 or xb != x1:
            problems.append(f"sieve range [{xa}, {xb}] is not [1, {x1}]")
        if l_begin != 1 or l_end != big_l:
            problems.append(f"l range [{l_begin}, {l_end}] is not [1, {big_l}]")
    solutions = sorted(set(sieve_solutions) | set(x for x in loop_solutions if x >= 1))
    lines = header + report
    lines.append(f"solutions with x >= 1: {solutions}")
    if problems:
        lines.append("PROBLEMS:")
        lines += ["  " + p for p in problems]
        lines.append(f"INCOMPLETE k={k}")
    else:
        lines.append(f"RESULT k={k} solutions={len(solutions)}")
    text = "\n".join(lines) + "\n"
    tmp = args.out + ".tmp"
    with open(tmp, "w") as fh:
        fh.write(text)
    os.replace(tmp, args.out)
    print(text, end="")


main()
