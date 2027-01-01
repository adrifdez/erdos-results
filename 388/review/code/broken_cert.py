import sys
from runge import runge_data, poly_mul, poly_add, poly_scale, poly_shift_var, poly_trim
from certify import positive_beyond, certificate_polys


def main():
    k = int(sys.argv[1])
    X1 = int(sys.argv[2])
    W1 = X1 * X1
    d = runge_data(k)
    q = [int(v) for v in d["q"]]
    A = d["A"]
    c, c1 = int(d["tail"][0]), int(d["tail"][1])
    good = certificate_polys(q, A, c, c1)
    for name, g in good.items():
        print("true claim", name, "certified", positive_beyond(g, W1))
    g3_bad = poly_trim(poly_add(poly_shift_var(q, 2), [c1, c]))
    g4_bad = poly_trim(poly_add(poly_shift_var(A, 4), poly_scale(poly_mul(g3_bad, g3_bad), -1)))
    wq_bad = poly_add(poly_shift_var(q, 1), [c - 1])
    g2_bad = poly_trim(poly_add(poly_mul(wq_bad, wq_bad), poly_scale(poly_shift_var(A, 2), -1)))
    for name, g in (("G4 with c1 in place of 2*c1 (false claim)", g4_bad), ("G2 with c-1 in place of c (false claim)", g2_bad)):
        ok = positive_beyond(g, W1)
        print(name, "certified", ok, "leading_sign", 1 if g[-1] > 0 else -1, "CAUGHT" if not ok else "MISSED")


if __name__ == "__main__":
    main()
