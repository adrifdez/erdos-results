import sys
import json
from math import comb
from runge import runge_data, poly_mul, poly_add, poly_scale, poly_shift_var, poly_trim, poly_eval


def taylor_shift(g, a):
    c = list(g)
    n = len(c)
    for i in range(n - 1):
        for j in range(n - 2, i - 1, -1):
            c[j] += a * c[j + 1]
    return c


def positive_beyond(g, a):
    s = taylor_shift(g, a)
    return s[0] > 0 and all(v >= 0 for v in s[1:]) and s[-1] > 0


def smallest_power_of_ten(g, limit=200):
    for j in range(limit):
        if positive_beyond(g, 10 ** j):
            return j
    return None


def v2(n):
    if n == 0:
        return 10 ** 9
    return (n & -n).bit_length() - 1


def certificate_polys(q, A, c, c1):
    wq_c = poly_add(poly_shift_var(q, 1), [c])
    g1 = poly_trim(wq_c)
    g2 = poly_trim(poly_add(poly_mul(wq_c, wq_c), poly_scale(poly_shift_var(A, 2), -1)))
    g3 = poly_trim(poly_add(poly_shift_var(q, 2), [2 * c1, c]))
    g4 = poly_trim(poly_add(poly_shift_var(A, 4), poly_scale(poly_mul(g3, g3), -1)))
    return {"G1": g1, "G2": g2, "G3": g3, "G4": g4}


def two_adic(q, m):
    dj = [sum(q[i] * comb(i, j) for i in range(j, len(q))) for j in range(len(q))]
    e0 = min(v2(dj[j]) + 3 * j for j in range(1, len(q)))
    e = min(e0, m)
    return e0, e, dj[0] % (1 << e)


def build(k, x1):
    d = runge_data(k)
    m = d["m"]
    assert d["D"] == 1
    q = [int(v) for v in d["q"]]
    A = d["A"]
    tail = d["tail"]
    assert all(t.denominator == 1 for t in tail[:2])
    c, c1 = int(tail[0]), int(tail[1])
    assert c < 0 and c1 < 0
    X1 = 2 * x1 + k - 1
    W1 = X1 * X1
    polys = certificate_polys(q, A, c, c1)
    cert = {}
    for name, g in polys.items():
        cert[name] = {
            "degree": len(g) - 1,
            "leading": str(g[-1]),
            "positive_on_[W1,inf)": positive_beyond(g, W1),
            "smallest_j_with_10^j": smallest_power_of_ten(g),
        }
    e0, e, r0 = two_adic(q, m)
    width = (2 * (-c1)) // W1
    n_lo = -c + 1
    n_hi = -c + width
    l_max = n_hi // W1
    mod = 1 << e
    l_min = r0 if r0 > 0 else mod
    return {
        "k": k,
        "m": m,
        "x1": x1,
        "X1": X1,
        "c": str(c),
        "c1": str(c1),
        "N_lo": str(n_lo),
        "N_hi": str(n_hi),
        "W": str(width),
        "e0": e0,
        "e": e,
        "r0": r0,
        "l_min": l_min,
        "l_max": l_max,
        "l_count_restricted": (l_max - l_min) // mod + 1 if l_max >= l_min else 0,
        "l_count_unrestricted": l_max,
        "certificates": cert,
        "all_certified": all(v["positive_on_[W1,inf)"] for v in cert.values()),
        "q": [str(v) for v in q],
    }


def self_test():
    g = [3, -2, 0, 5]
    for a in (0, 1, 7, -3, 10 ** 20):
        s = taylor_shift(g, a)
        for y in range(-3, 4):
            assert poly_eval(s, y) == poly_eval(g, a + y)
    print("taylor_shift self-test ok")


def main():
    if sys.argv[1] == "selftest":
        self_test()
        return
    k = int(sys.argv[1])
    x1 = int(sys.argv[2])
    out = build(k, x1)
    if len(sys.argv) > 3:
        with open(sys.argv[3], "w") as fh:
            json.dump(out, fh, indent=1)
    shown = {key: v for key, v in out.items() if key != "q"}
    print(json.dumps(shown, indent=1))


if __name__ == "__main__":
    main()
