import sys
import json
import gmpy2
from gmpy2 import mpz


def pochhammer(x, k):
    v = mpz(1)
    for j in range(k):
        v *= x + j
    return v


def check_survivors(k, path):
    tested = 0
    squares = []
    with open(path) as fh:
        for line in fh:
            parts = line.split()
            if not parts or parts[0] != "S":
                continue
            x = int(parts[1])
            tested += 1
            if gmpy2.is_square(pochhammer(x, k) + 1):
                squares.append(x)
    print("survivors_tested", tested, "squares", len(squares), squares[:20])


def check_hits(params_path, path, restricted=True):
    with open(params_path) as fh:
        prm = json.load(fh)
    k = prm["k"]
    X1 = prm["X1"]
    q = [int(v) for v in prm["q"]]
    n_lo = int(prm["N_lo"])
    n_hi = int(prm["N_hi"])
    e = prm["e"]
    r0 = prm["r0"]
    rows = []
    with open(path) as fh:
        for line in fh:
            parts = line.split()
            if not parts or parts[0] != "H":
                continue
            rows.append((int(parts[1]), int(parts[2])))
    rows = sorted(set(rows))
    relevant = 0
    squares = []
    for l, X in rows:
        assert n_lo <= l * X * X <= n_hi
        if restricted:
            assert (l - r0) % (1 << e) == 0
        odd = X % 2 == 1
        big = X >= X1
        tag = []
        if odd and X >= k + 1:
            x = (X - k + 1) // 2
            value = pochhammer(x, k) + 1
            is_sq = gmpy2.is_square(value)
            F = value << k
            assert gmpy2.is_square(F) == is_sq
            Qx = 0
            for coef in reversed(q):
                Qx = Qx * X * X + coef
            real_l = Qx - gmpy2.isqrt(F)
            tag.append("x=%d square=%s floor_l(X)=%d" % (x, is_sq, real_l))
            if is_sq:
                squares.append(x)
            if big:
                relevant += 1
        print("HIT l=%d X=%d odd=%s X>=X1=%s %s" % (l, X, odd, big, " ".join(tag)))
    print("hits_total", len(rows), "odd_and_X>=X1", relevant, "squares", squares)


def main():
    if sys.argv[1] == "survivors":
        check_survivors(int(sys.argv[2]), sys.argv[3])
    elif sys.argv[1] == "hits":
        check_hits(sys.argv[2], sys.argv[3], len(sys.argv) < 5 or sys.argv[4] != "any")


if __name__ == "__main__":
    main()
