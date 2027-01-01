import math
import os
import re
import sys
from fractions import Fraction


def read_parameters(path):
    values = {}
    with open(path) as handle:
        for line in handle:
            fields = line.split()
            if len(fields) >= 2:
                values[fields[0]] = fields[1]
    return values


def ceil_isqrt(n):
    root = math.isqrt(n)
    return root if root * root == n else root + 1


def is_square(n):
    return n >= 0 and math.isqrt(n) ** 2 == n


def F_value(m, X):
    product = 1
    for i in range(1, m + 1):
        product *= X * X - (2 * i - 1) ** 2
    return product + 4**m


def P_plus_one(k, x):
    product = 1
    for i in range(k):
        product *= x + i
    return product + 1


def parse_fields(text):
    return {key: value for key, value in re.findall(r"(\w+)=(\S+)", text)}


def read_chunks(chunk_dir):
    chunks = {"l": [], "s": []}
    for name in sorted(os.listdir(chunk_dir)):
        if not name.endswith(".txt") or name.startswith("."):
            continue
        with open(os.path.join(chunk_dir, name)) as handle:
            lines = [line.rstrip("\n") for line in handle if line.strip()]
        header = lines[0].split()
        if header[0] != "chunk" or lines[-1] != "END":
            raise SystemExit(f"malformed chunk file {name}")
        kind, index, lo, hi = header[1], int(header[2]), int(header[3]), int(header[4])
        records = [line for line in lines[1:-1] if not line.startswith("stats ")]
        stats_lines = [line for line in lines[1:-1] if line.startswith("stats ")]
        if len(stats_lines) != 1:
            raise SystemExit(f"chunk file {name} lacks a single stats line")
        chunks[kind].append({"index": index, "lo": lo, "hi": hi, "records": records, "stats": parse_fields(stats_lines[0])})
    return chunks


def check_tiling(parts, lo, hi, label, problems):
    parts = sorted(parts, key=lambda c: c["lo"])
    expected = lo
    for part in parts:
        if part["lo"] != expected:
            problems.append(f"{label}: gap or overlap at {expected} (chunk starts at {part['lo']})")
            return
        expected = part["hi"] + 1
    if expected != hi + 1:
        problems.append(f"{label}: coverage ends at {expected - 1}, expected {hi}")


def sci(value):
    value = Fraction(value)
    if value == 0:
        return "0"
    sign = "-" if value < 0 else ""
    value = abs(value)
    exponent = math.floor(math.log10(value.numerator) - math.log10(value.denominator))
    mantissa = value / Fraction(10) ** exponent
    while mantissa >= 10:
        mantissa /= 10
        exponent += 1
    while mantissa < 1:
        mantissa *= 10
        exponent -= 1
    return f"{sign}{float(mantissa):.6f}e{exponent:+d}"


def main():
    parameter_path, outdir = sys.argv[1], sys.argv[2]
    summary_path = sys.argv[3] if len(sys.argv) > 3 else os.path.join(outdir, "summary.txt")
    p = read_parameters(parameter_path)
    k = int(p["k"])
    x1 = int(p["x1"])
    ell_enabled = int(p["ell_enabled"]) == 1
    full_range = int(p["full_range"]) == 1
    sieve_lo, sieve_hi = int(p["sieve_lo"]), int(p["sieve_hi"])
    with open(os.path.join(outdir, "config.txt")) as handle:
        config_text = handle.read()
    with open(parameter_path) as handle:
        if not config_text.startswith(handle.read()):
            raise SystemExit("config.txt was produced from a different parameter file")
    broken = re.search(r"^broken (\d+)$", config_text, re.M).group(1)
    force_exact = re.search(r"^force_exact (\d+)$", config_text, re.M).group(1)
    primes_line = re.search(r"^sieve_primes (.*)$", config_text, re.M).group(1)
    chunks = read_chunks(os.path.join(outdir, "chunks"))
    problems = []
    lines = []
    out = lines.append
    out(f"k {k}")
    out(f"x1 {x1}")
    out(f"broken_variant {broken}  force_exact {force_exact}  full_range {int(full_range)}")
    solutions = set()
    exact_failures = 0
    if ell_enabled:
        m = int(p["m"])
        X1 = int(p["X1"])
        L, U = int(p["L"]), int(p["U"])
        ell_lo, ell_hi = int(p["ell_lo"]), int(p["ell_hi"])
        eps = Fraction(int(p["eps_num"]), int(p["eps_den"]))
        M = Fraction(int(p["M_num"]), int(p["M_den"]))
        out(f"X1 {X1}")
        out(f"abs_c {p['abs_c']}  (~ {sci(int(p['abs_c']))})")
        out(f"c' -{p['abs_c1']}  (~ {sci(-int(p['abs_c1']))})")
        out(f"D {p['D']}")
        out(f"eps = 2|c'|/X1^2 = {eps.numerator}/{eps.denominator}  (~ {sci(eps)})")
        out(f"M {M}")
        out(f"window L = {L}  U = {U}  W = U - L = {U - L}")
        out(f"ell range [{ell_lo}, {ell_hi}]  (floor(U/X1^2) = {int(p['ell_max'])}, exact below ell_dd_min = {p['ell_dd_min']})")
        check_tiling(chunks["l"], ell_lo, ell_hi, "ell chunks", problems)
        tested = sum(int(c["stats"]["tested"]) for c in chunks["l"])
        exact = sum(int(c["stats"]["exact"]) for c in chunks["l"])
        prefiltered = sum(int(c["stats"]["prefiltered"]) for c in chunks["l"])
        passes = sum(int(c["stats"]["passes"]) for c in chunks["l"])
        ell_seconds = sum(float(c["stats"]["seconds"]) for c in chunks["l"])
        if tested != ell_hi - ell_lo + 1:
            problems.append(f"ell tested {tested} != range size {ell_hi - ell_lo + 1}")
        out(f"ell tested {tested}  (exact {exact}, double-double prefilter {prefiltered}, prefilter passes {passes})")
        out(f"ell cpu_seconds {ell_seconds:.1f}")
        hits = []
        for c in chunks["l"]:
            for record in c["records"]:
                if not record.startswith("hit "):
                    problems.append(f"unexpected record {record}")
                    continue
                hits.append(parse_fields(record))
        hits.sort(key=lambda h: int(h["ell"]))
        abs_c = int(p["abs_c"])
        abs_c1 = int(p["abs_c1"])
        D = int(p["D"])
        odd_count = sum(1 for h in hits if int(h["X"]) % 2 == 1)
        sharp = [h for h in hits if Fraction(int(h["ell"]) * int(h["X"]) ** 2) < D * (M / D + Fraction(2 * abs_c1, int(h["X"]) ** 2))]
        sharp_odd = sum(1 for h in sharp if int(h["X"]) % 2 == 1)
        below_X1 = sum(1 for h in hits if int(h["X"]) < X1)
        out(f"window hits {len(hits)}  (X odd: {odd_count}; X < X1: {below_X1}; inside the sharper window M < ell X^2 < M + 2D|c'|/X^2: {len(sharp)}, of which X odd: {sharp_odd})")
        for h in hits:
            ell, X = int(h["ell"]), int(h["X"])
            X_check = ceil_isqrt(-((-L) // ell))
            in_window = L <= ell * X * X <= U
            F_square = is_square(F_value(m, X))
            odd = X % 2 == 1
            agree = X_check == X and in_window and F_square == (h["Fsquare"] == "1") and odd == (h["odd"] == "1")
            if not agree:
                exact_failures += 1
                problems.append(f"hit ell={ell} X={X} does not re-verify")
            x = (X - (k - 1)) // 2 if odd else None
            if F_square and odd and x is not None and x >= 1 and is_square(P_plus_one(k, x)):
                solutions.add(x)
            out(
                f"  hit ell={ell} X={X} X_odd={int(odd)} X>=X1={int(X >= X1)} F(X)_square={int(F_square)}"
                f"  recheck={'OK' if agree else 'MISMATCH'}"
            )
    check_tiling(chunks["s"], sieve_lo, sieve_hi, "sieve chunks", problems)
    numbers = sum(int(c["stats"]["numbers"]) for c in chunks["s"])
    sieve_seconds = sum(float(c["stats"]["seconds"]) for c in chunks["s"])
    if numbers != sieve_hi - sieve_lo + 1:
        problems.append(f"sieved {numbers} numbers, range has {sieve_hi - sieve_lo + 1}")
    out(f"sieve range [{sieve_lo}, {sieve_hi}]  numbers sieved {numbers}")
    out(f"sieve cpu_seconds {sieve_seconds:.1f}")
    out(f"sieve primes {primes_line}")
    survivors = []
    for c in chunks["s"]:
        for record in c["records"]:
            if not record.startswith("survivor "):
                problems.append(f"unexpected record {record}")
                continue
            survivors.append(parse_fields(record))
    survivors.sort(key=lambda s: int(s["x"]))
    square_survivors = 0
    listed = 0
    survivor_limit = int(os.environ.get("SUMMARY_SURVIVOR_LIMIT", "200"))
    for s in survivors:
        x = int(s["x"])
        square = is_square(P_plus_one(k, x))
        if square != (s["square"] == "1"):
            exact_failures += 1
            problems.append(f"survivor x={x} square flag does not re-verify")
        if square:
            square_survivors += 1
            solutions.add(x)
    out(f"sieve survivors {len(survivors)}  (P_k(x)+1 a perfect square for {square_survivors})")
    for s in survivors:
        if listed >= survivor_limit:
            out(f"  ... {len(survivors) - listed} more survivors not listed")
            break
        x = int(s["x"])
        out(f"  survivor x={x} P_k(x)+1_square={int(is_square(P_plus_one(k, x)))}")
        listed += 1
    out(f"independent re-verification failures {exact_failures}")
    out(f"solutions x: {sorted(solutions)[:50]}{' ...' if len(solutions) > 50 else ''}")
    for problem in problems:
        out(f"PROBLEM {problem}")
    if problems:
        out(f"RESULT k={k} INCOMPLETE problems={len(problems)}")
    elif full_range and ell_enabled:
        out(f"RESULT k={k} solutions={len(solutions)}")
    else:
        out(f"RESULT k={k} partial-range solutions={len(solutions)}")
    with open(summary_path + ".tmp", "w") as handle:
        handle.write("\n".join(lines) + "\n")
    os.replace(summary_path + ".tmp", summary_path)
    print(lines[-1])
    return 0 if not problems else 1


if __name__ == "__main__":
    sys.exit(main())
