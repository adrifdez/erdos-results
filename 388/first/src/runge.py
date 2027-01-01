import argparse
import math
import sys
from fractions import Fraction

UNIT_ROUNDOFF = Fraction(1, 2**53)
DD_EXPONENT_LIMIT = 120


def product_polynomial_in_z(k):
    m = k // 2
    coefficients = [1]
    for i in range(1, m + 1):
        odd_square = (2 * i - 1) ** 2
        shifted = [0] * (len(coefficients) + 1)
        for j, value in enumerate(coefficients):
            shifted[j] += value
            shifted[j + 1] -= odd_square * value
        coefficients = shifted
    coefficients[m] += 4**m
    return coefficients


def sqrt_series(z_coefficients, count):
    series = [Fraction(1)]
    for n in range(1, count):
        target = z_coefficients[n] if n < len(z_coefficients) else 0
        cross = sum((series[j] * series[n - j] for j in range(1, n)), Fraction(0))
        series.append((Fraction(target) - cross) / 2)
    return series


def poly_mul(a, b):
    result = [Fraction(0)] * (len(a) + len(b) - 1)
    for i, x in enumerate(a):
        if x == 0:
            continue
        for j, y in enumerate(b):
            result[i + j] += x * y
    return result


def poly_add(a, b):
    size = max(len(a), len(b))
    return [(a[i] if i < len(a) else 0) + (b[i] if i < len(b) else 0) for i in range(size)]


def poly_scale(a, s):
    return [s * x for x in a]


def poly_shift(a, n):
    return [Fraction(0)] * n + list(a)


def poly_trim(a):
    trimmed = list(a)
    while len(trimmed) > 1 and trimmed[-1] == 0:
        trimmed.pop()
    return trimmed


def poly_eval(a, u):
    value = 0
    for x in reversed(a):
        value = value * u + x
    return value


def runge_data(k):
    if k % 4 != 0 or k < 8:
        raise ValueError("the Runge part needs k divisible by 4 and k >= 8")
    m = k // 2
    half = m // 2
    z_coefficients = product_polynomial_in_z(k)
    series = sqrt_series(z_coefficients, half + 5)
    G = [Fraction(z_coefficients[m - j]) for j in range(m + 1)]
    q = [series[half - j] for j in range(half + 1)]
    denominator = 1
    for value in q:
        denominator = math.lcm(denominator, value.denominator)
    c, c1, c2 = series[half + 1], series[half + 2], series[half + 3]
    return {
        "k": k,
        "m": m,
        "half": half,
        "G": G,
        "q": q,
        "D": denominator,
        "c": c,
        "c1": c1,
        "c2": c2,
        "series": series,
    }


def dominance_holds(coefficients, u_value):
    n = len(coefficients) - 1
    lead = coefficients[n]
    if lead <= 0:
        return False
    rest = sum(abs(coefficients[i]) * u_value**i for i in range(n))
    return lead * u_value**n > rest


def smallest_dominance_power(coefficients):
    exponent = 0
    while not dominance_holds(coefficients, 2**exponent):
        exponent += 1
    return exponent


def log2_fraction(x):
    return math.log2(x.numerator) - math.log2(x.denominator)


def fujiwara_bound_log2(coefficients):
    n = len(coefficients) - 1
    lead = coefficients[n]
    exponents = []
    for i in range(1, n + 1):
        value = coefficients[n - i]
        if value == 0:
            continue
        ratio = abs(value / lead)
        if i == n:
            ratio /= 2
        exponents.append(log2_fraction(ratio) / i)
    return 1 + max(exponents)


def enclosure_polynomials(data):
    q, G, c, c1 = data["q"], data["G"], data["c"], data["c1"]
    u_q_plus_c = poly_add(poly_shift(q, 1), [c])
    H = poly_trim(poly_add(poly_mul(u_q_plus_c, u_q_plus_c), poly_scale(poly_shift(G, 2), -1)))
    r_lo = poly_add(poly_shift(q, 2), [2 * c1, c])
    Lo = poly_trim(poly_add(poly_shift(G, 4), poly_scale(poly_mul(r_lo, r_lo), -1)))
    return {"H": H, "Lo": Lo, "Rlo": poly_trim(r_lo)}


def check_runge_identities(data):
    q, G, c, c1, half = data["q"], data["G"], data["c"], data["c1"], data["half"]
    S = poly_trim(poly_add(G, poly_scale(poly_mul(q, q), -1)))
    report = []
    report.append(("q is monic", q[-1] == 1))
    report.append(("deg_u S <= half - 1 (deg_X S <= m - 2)", len(S) - 1 <= half - 1))
    report.append(("leading coefficient of S equals 2c", S[half - 1] == 2 * c))
    report.append(("c < 0", c < 0))
    report.append(("c' < 0", c1 < 0))
    return S, report


def prefilter_error_constants():
    u = UNIT_ROUNDOFF
    eps_l = u * u
    A1 = 2 * u + u * u
    B1 = A1 * (1 + u) ** 2 + u * (1 + u)
    B2 = (1 + A1) * (1 + u) * B1
    G1 = A1 * (1 + u) * B1 + u * B1 + u * A1 * (1 + u) + eps_l
    G2 = G1 + B2
    B3 = (2 * u + u * u) * (1 + G2)
    B4 = (1 + u) * B3 + B2
    K1 = (1 + u) ** 7 - 1
    S_lo = (1 - G2) * (1 - u)
    E1 = (u * B4 + u * B3 + (1 + u) * B4 * ((1 + K1) * (1 + u) - 1)) / (2 * S_lo)
    E2 = u * (1 + G2 / 2) + B2 / (2 - G1 - G2)
    E3 = E2 * E2 / (2 * S_lo)
    E4 = G1 / (2 - G1)
    E_total = E1 + E3 + E4
    E5 = (1 + u) * B4 * (1 + K1) * (1 + u) / (2 * S_lo)
    return {
        "A1": A1,
        "B1": B1,
        "B2": B2,
        "G1": G1,
        "G2": G2,
        "B3": B3,
        "B4": B4,
        "K1": K1,
        "E1": E1,
        "E2": E2,
        "E3": E3,
        "E4": E4,
        "E_total": E_total,
        "E5": E5,
        "K_eta": math.ceil(E_total / (u * u)),
        "K_sl": math.ceil(E5 / u),
    }


def ceil_div(a, b):
    return -((-a) // b)


def ceil_fraction(x):
    return -((-x.numerator) // x.denominator)


def floor_fraction(x):
    return x.numerator // x.denominator


def ceil_isqrt(n):
    root = math.isqrt(n)
    return root if root * root == n else root + 1


def window_parameters(M, eps):
    L = floor_fraction(M) + 1
    U = ceil_fraction(M + eps) - 1
    return L, U


def dd_split(L):
    high = float(L)
    low = float(L - int(high))
    error = Fraction(L) - Fraction(high) - Fraction(low)
    return high, low, error


def build_parameters(args):
    data = runge_data(args.k)
    m, D = data["m"], data["D"]
    x1 = args.x1
    X1 = 2 * x1 + args.k - 1
    c, c1 = data["c"], data["c1"]
    eps = Fraction(2) * abs(c1) / (X1 * X1) * args.eps_scale
    if args.planted:
        ell0, X0, delta = args.planted
        M = Fraction(ell0 * X0 * X0 - delta)
    else:
        M = D * abs(c)
    window_eps = D * eps
    L, U = window_parameters(M, window_eps)
    W = U - L
    ell_max = U // (X1 * X1)
    ell_dd_min = max(1, ceil_div(L, 2**DD_EXPONENT_LIMIT))
    ell_lo = args.ell_lo if args.ell_lo is not None else 1
    ell_hi = args.ell_hi if args.ell_hi is not None else ell_max
    full_range = args.ell_lo is None and args.ell_hi is None and not args.planted and args.eps_scale == 1
    full_range = full_range and args.sieve_lo is None and args.sieve_hi is None
    sieve_lo = args.sieve_lo if args.sieve_lo is not None else 1
    sieve_hi = args.sieve_hi if args.sieve_hi is not None else x1
    high, low, split_error = dd_split(L)
    constants = prefilter_error_constants()
    return data, {
        "k": args.k,
        "m": m,
        "D": D,
        "x1": x1,
        "X1": X1,
        "c": c,
        "c1": c1,
        "eps": eps,
        "M": M,
        "window_eps": window_eps,
        "L": L,
        "U": U,
        "W": W,
        "ell_max": ell_max,
        "ell_torres": floor_fraction((M + window_eps) / (X1 * X1)) + 1,
        "ell_dd_min": ell_dd_min,
        "ell_lo": ell_lo,
        "ell_hi": ell_hi,
        "sieve_lo": sieve_lo,
        "sieve_hi": sieve_hi,
        "full_range": 1 if full_range else 0,
        "Lh": high,
        "Ll": low,
        "split_error": split_error,
        "K_eta": constants["K_eta"],
        "K_sl": constants["K_sl"],
        "constants": constants,
        "sieve_chunk": args.sieve_chunk,
        "ell_chunk": args.ell_chunk,
        "planted": args.planted,
    }


def write_parameter_file(path, p):
    lines = [
        ("k", p["k"]),
        ("ell_enabled", 1),
        ("m", p["m"]),
        ("D", p["D"]),
        ("x1", p["x1"]),
        ("X1", p["X1"]),
        ("abs_c", abs(p["c"]) if p["c"].denominator == 1 else p["c"]),
        ("abs_c1", abs(p["c1"]) if p["c1"].denominator == 1 else p["c1"]),
        ("eps_num", p["eps"].numerator),
        ("eps_den", p["eps"].denominator),
        ("M_num", p["M"].numerator),
        ("M_den", p["M"].denominator),
        ("L", p["L"]),
        ("U", p["U"]),
        ("ell_lo", p["ell_lo"]),
        ("ell_hi", p["ell_hi"]),
        ("ell_max", p["ell_max"]),
        ("ell_dd_min", p["ell_dd_min"]),
        ("sieve_lo", p["sieve_lo"]),
        ("sieve_hi", p["sieve_hi"]),
        ("full_range", p["full_range"]),
        ("Lh", p["Lh"].hex()),
        ("Ll", p["Ll"].hex()),
        ("K_eta", p["K_eta"]),
        ("K_sl", p["K_sl"]),
        ("sieve_chunk", p["sieve_chunk"]),
        ("ell_chunk", p["ell_chunk"]),
    ]
    with open(path, "w") as handle:
        for key, value in lines:
            handle.write(f"{key} {value}\n")


def fmt_fraction(x):
    return str(x.numerator) if x.denominator == 1 else f"{x.numerator}/{x.denominator}"


def sci(x):
    if x == 0:
        return "0"
    sign = "-" if x < 0 else ""
    x = abs(Fraction(x))
    exponent = len(str(x.numerator)) - len(str(x.denominator))
    mantissa = x / Fraction(10) ** exponent
    while mantissa >= 10:
        mantissa /= 10
        exponent += 1
    while mantissa < 1:
        mantissa *= 10
        exponent -= 1
    return f"{sign}{float(mantissa):.6f}e{exponent:+d}"


def write_proof_log(path, data, p):
    lines = []
    out = lines.append
    k, m, half = data["k"], data["m"], data["half"]
    out(f"Runge data and enclosure proof for k = {k} (m = {m}), exact rational arithmetic")
    out("")
    out("F(X) = prod_{i=1}^{m} (X^2 - (2i-1)^2) + 4^m = G(u) with u = X^2")
    out("G(u) coefficients, u^0 .. u^m:")
    for j, value in enumerate(data["G"]):
        out(f"  G[{j}] = {fmt_fraction(value)}")
    out("")
    out("sqrt(F) = Q(X) + c/X^2 + c'/X^4 + c''/X^6 + ...,  Q(X) = q(u)")
    out("q(u) coefficients, u^0 .. u^half:")
    for j, value in enumerate(data["q"]):
        out(f"  q[{j}] = {fmt_fraction(value)}")
    out(f"D (lcm of denominators of q) = {data['D']}")
    out(f"c   = {fmt_fraction(data['c'])}  ~ {sci(data['c'])}")
    out(f"c'  = {fmt_fraction(data['c1'])}  ~ {sci(data['c1'])}")
    out(f"c'' = {fmt_fraction(data['c2'])}  ~ {sci(data['c2'])}")
    S, report = check_runge_identities(data)
    out("S = F - Q^2 as a polynomial in u:")
    for j, value in enumerate(S):
        out(f"  S[{j}] = {fmt_fraction(value)}")
    for label, ok in report:
        out(f"check: {label}: {'OK' if ok else 'FAILED'}")
    out(f"check: D == 1: {'OK' if data['D'] == 1 else 'NO (general D is handled by scaling)'}")
    out("")
    polys = enclosure_polynomials(data)
    X1 = p["X1"]
    U1 = X1 * X1
    out(f"x1 = {p['x1']},  X1 = 2 x1 + k - 1 = {X1},  U1 = X1^2 = {U1}")
    out("Enclosure lemma: for real X >= X1, R_lo(X) < sqrt(F(X)) < R_hi(X) and R_lo(X) > 0, where")
    out("  R_hi = Q + c/X^2,  R_lo = Q + c/X^2 + 2c'/X^4.")
    out("Cleared polynomials in u = X^2:")
    out("  H(u)   = (u q(u) + c)^2 - u^2 G(u)             = X^4 (R_hi^2 - F)")
    out("  Lo(u)  = u^4 G(u) - (u^2 q(u) + c u + 2c')^2    = X^8 (F - R_lo^2)")
    out("  Rlo(u) = u^2 q(u) + c u + 2c'                    = X^4 R_lo")
    out("Criterion: if b_n > 0 and b_n T^n > sum_{i<n} |b_i| T^i for some T > 0, then for every u >= T")
    out("  p(u)/u^n >= b_n - sum_{i<n} |b_i| u^(i-n) >= b_n - sum_{i<n} |b_i| T^(i-n) > 0,")
    out("  so p has no real root u >= T (a root bound), and p(u) > 0 for all u >= T.")
    all_ok = True
    for name in ("H", "Lo", "Rlo"):
        poly = polys[name]
        n = len(poly) - 1
        lead = poly[n]
        holds = dominance_holds(poly, Fraction(U1))
        exponent = smallest_dominance_power(poly)
        all_ok = all_ok and holds
        out(f"  {name}: degree in u = {n} (degree in X = {2 * n}), leading coefficient = {fmt_fraction(lead)} (~ {sci(lead)}), positive: {lead > 0}")
        if name == "H":
            out(f"      leading coefficient equals -2c': {lead == -2 * data['c1']}")
        if name == "Lo":
            out(f"      leading coefficient equals -2c': {lead == -2 * data['c1']}")
        out(f"      dominance holds at T = 2^{exponent} (root bound in X: 2^{exponent / 2:.1f}); Fujiwara bound in u ~ 2^{fujiwara_bound_log2(poly):.2f}")
        out(f"      dominance at T = U1 = X1^2 (exact integers): {'OK' if holds else 'FAILED'}")
        out(f"      2^{exponent} <= U1: {2**exponent <= U1}")
    out(f"Enclosure lemma for X >= X1: {'PROVED' if all_ok else 'NOT PROVED'}")
    out("Spot checks of the enclosure at single points (exact rationals, independent of the lemma):")
    spot_ok = True
    for X in (X1, X1 + 1, 10**20 + 1, 3 * 10**21 + 7):
        F = poly_eval(data["G"], X * X)
        Q = poly_eval(data["q"], X * X)
        r_hi = Q + data["c"] / (X * X)
        r_lo = r_hi + 2 * data["c1"] / X**4
        ok = r_lo > 0 and r_lo * r_lo < F < r_hi * r_hi
        spot_ok = spot_ok and ok
        gap = Fraction(math.isqrt(int(F))) - Q
        out(f"  X = {X}: R_lo^2 < F < R_hi^2 and R_lo > 0: {'OK' if ok else 'FAILED'};  isqrt(F) - Q(X) = {fmt_fraction(gap)},  c/X^2 ~ {sci(data['c'] / (X * X))}")
    all_ok = all_ok and spot_ok
    out("")
    out("Consequence: if F(X) = Y^2 with integers X >= X1, Y >= 0, then R_lo < Y < R_hi, so")
    out("  ell = D (Q(X) - Y) is an integer and D|c| < ell X^2 < D|c| + D 2|c'|/X^2 <= D|c| + D eps,")
    out("  eps = 2|c'|/X1^2.")
    out(f"eps = {fmt_fraction(p['eps'])} ~ {sci(p['eps'])}")
    out(f"M = D|c| (or the planted value) = {fmt_fraction(p['M'])}")
    out(f"window: L = floor(M) + 1 = {p['L']},  U = ceil(M + D eps) - 1 = {p['U']},  W = U - L = {p['W']}")
    unique = 4 * p["L"] > p["W"] * p["W"]
    out("One X per ell: if ell X^2 >= L then ell (2X+1) > 2 sqrt(ell * ell X^2) >= 2 sqrt(L), and 4L > W^2 gives")
    out(f"  ell (X+1)^2 > L + W = U.  Check 4L > W^2: {'OK' if unique else 'FAILED'}")
    out(f"ell range: ell X^2 <= U with X >= X1 forces ell <= floor(U / X1^2) = {p['ell_max']}")
    out(f"  (Torres-style bound floor((M + D eps)/X1^2) + 1 = {p['ell_torres']})")
    out(f"ell range used: [{p['ell_lo']}, {p['ell_hi']}]  full_range = {p['full_range']}")
    out(f"ell_dd_min = max(1, ceil(L / 2^{DD_EXPONENT_LIMIT})) = {p['ell_dd_min']}: for ell >= ell_dd_min, sqrt(L/ell) <= 2^{DD_EXPONENT_LIMIT // 2}")
    out("")
    out("Double-double split of L:")
    out(f"  Lh = {p['Lh'].hex()} = {int(p['Lh'])}")
    out(f"  Ll = {p['Ll'].hex()} = {fmt_fraction(Fraction(p['Ll']))}")
    split_ok = abs(p["split_error"]) * 2**106 <= p["L"]
    out(f"  |L - Lh - Ll| = {fmt_fraction(abs(p['split_error']))},  <= 2^-106 L: {'OK' if split_ok else 'FAILED'}")
    constants = p["constants"]
    u2 = UNIT_ROUNDOFF * UNIT_ROUNDOFF
    out("Prefilter error chain (README, section 'Prefilter error bound'), evaluated exactly with u = 2^-53:")
    for name in ("A1", "B1", "B2", "G2", "B3", "B4", "K1", "E2", "E5"):
        value = constants[name]
        out(f"  {name:8s} = {float(value / UNIT_ROUNDOFF):.9f} u")
    for name in ("G1", "E1", "E3", "E4", "E_total"):
        value = constants[name]
        out(f"  {name:8s} = {float(value / u2):.9f} u^2")
    out(f"  K_eta = ceil(E_total / u^2) = {constants['K_eta']},  K_sl = ceil(E5 / u) = {constants['K_sl']}")
    out("")
    verdict = all(ok for _, ok in report) and all_ok and unique and split_ok
    out(f"ALL CHECKS: {'OK' if verdict else 'FAILED'}")
    with open(path, "w") as handle:
        handle.write("\n".join(lines) + "\n")
    return verdict


def write_sieve_only_file(args):
    sieve_lo = args.sieve_lo if args.sieve_lo is not None else 1
    sieve_hi = args.sieve_hi if args.sieve_hi is not None else args.x1
    with open(args.out, "w") as handle:
        for key, value in (
            ("k", args.k),
            ("x1", args.x1),
            ("ell_enabled", 0),
            ("sieve_lo", sieve_lo),
            ("sieve_hi", sieve_hi),
            ("full_range", 0),
            ("sieve_chunk", args.sieve_chunk),
        ):
            handle.write(f"{key} {value}\n")
    with open(args.proof, "w") as handle:
        handle.write(f"k = {args.k}: sieve-only parameters, no Runge data\n")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--k", type=int, required=True)
    parser.add_argument("--x1", type=int, required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--proof", required=True)
    parser.add_argument("--planted", type=int, nargs=3, metavar=("ELL0", "X0", "DELTA"))
    parser.add_argument("--eps-scale", type=int, default=1)
    parser.add_argument("--ell-lo", type=int)
    parser.add_argument("--ell-hi", type=int)
    parser.add_argument("--sieve-lo", type=int)
    parser.add_argument("--sieve-hi", type=int)
    parser.add_argument("--sieve-chunk", type=int, default=1 << 34)
    parser.add_argument("--ell-chunk", type=int, default=1 << 30)
    parser.add_argument("--sieve-only", action="store_true")
    args = parser.parse_args()
    if args.sieve_only:
        write_sieve_only_file(args)
        return
    data, p = build_parameters(args)
    ok = write_proof_log(args.proof, data, p)
    write_parameter_file(args.out, p)
    print(f"k={p['k']} D={p['D']} X1={p['X1']} |c|~{sci(abs(p['c']))} c'~{sci(p['c1'])} eps~{sci(p['eps'])} ell_max={p['ell_max']} ell_dd_min={p['ell_dd_min']} checks={'OK' if ok else 'FAILED'}")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
