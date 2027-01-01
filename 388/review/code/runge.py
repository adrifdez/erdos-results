import sys
from fractions import Fraction
from math import lcm


def poly_mul(p, q):
    r = [0] * (len(p) + len(q) - 1)
    for i, a in enumerate(p):
        if a == 0:
            continue
        for j, b in enumerate(q):
            r[i + j] += a * b
    return r


def poly_add(p, q):
    n = max(len(p), len(q))
    return [(p[i] if i < len(p) else 0) + (q[i] if i < len(q) else 0) for i in range(n)]


def poly_scale(p, s):
    return [s * a for a in p]


def poly_shift_var(p, e):
    return [0] * e + list(p)


def poly_trim(p):
    r = list(p)
    while len(r) > 1 and r[-1] == 0:
        r.pop()
    return r


def poly_eval(p, x):
    acc = 0
    for a in reversed(p):
        acc = acc * x + a
    return acc


def build_A(k):
    m = k // 2
    A = [1]
    for i in range(1, m + 1):
        A = poly_mul(A, [-(2 * i - 1) ** 2, 1])
    A[0] += 4 ** m
    return A


def sqrt_series(A, nterms):
    n = len(A) - 1
    a = [A[n - j] if n - j >= 0 else 0 for j in range(nterms)]
    b = [Fraction(0)] * nterms
    b[0] = Fraction(1)
    for t in range(1, nterms):
        s = Fraction(a[t]) if t < len(a) else Fraction(0)
        for j in range(1, t):
            s -= b[j] * b[t - j]
        b[t] = s / 2
    return b


def runge_data(k, extra=4):
    if k % 4 != 0:
        raise ValueError("only k divisible by 4 handled")
    m = k // 2
    h = m // 2
    A = build_A(k)
    b = sqrt_series(A, h + 1 + extra)
    q = [b[h - i] for i in range(h + 1)]
    tail = b[h + 1:]
    D = 1
    for coef in q:
        D = lcm(D, coef.denominator)
    S = poly_trim(poly_add([Fraction(v) for v in A], poly_scale(poly_mul(q, q), -1)))
    return {"k": k, "m": m, "A": A, "q": q, "tail": tail, "D": D, "S": S}


def main():
    k = int(sys.argv[1])
    d = runge_data(k)
    q, tail, D, S = d["q"], d["tail"], d["D"], d["S"]
    print("k", k, "m", d["m"])
    print("deg_w A", len(d["A"]) - 1, "deg_w q", len(q) - 1, "deg_w S", len(S) - 1)
    print("D", D)
    print("q_integer", all(c.denominator == 1 for c in q))
    print("S_leading", S[-1], "2c", 2 * tail[0], "match", S[-1] == 2 * tail[0])
    for i, t in enumerate(tail):
        print("tail", i + 1, "denominator", t.denominator, "approx %.6e" % float(t))
    print("c", tail[0])
    print("c1", tail[1])


if __name__ == "__main__":
    main()
