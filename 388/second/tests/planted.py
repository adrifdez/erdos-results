import os
import shutil
import subprocess
import sys

import gmpy2
from gmpy2 import mpz

BIN = os.environ.get("BIN", "build/s388")
OUT = os.environ.get("OUT", "tests/out/planted")
PARAMS = os.environ.get("P", "tests/out/runge/params_k52.txt")


def read_params(path):
    values = {}
    for line in open(path):
        parts = line.split()
        if parts and parts[0] != "DQ":
            values[parts[0]] = parts[1]
    return values


def run_loop(tag, lo, hi, a, b, block):
    d = os.path.join(OUT, tag)
    shutil.rmtree(d, ignore_errors=True)
    env = dict(os.environ, THREADS=os.environ.get("THREADS", "4"))
    subprocess.run([BIN, "lloop", "--params", PARAMS, "--out", d, "--l-begin", str(a), "--l-end", str(b),
                    "--block", str(block), "--lo", str(lo), "--hi", str(hi)],
                   check=True, env=env, stderr=subprocess.DEVNULL)
    hits = []
    tested = 0
    nblocks = (b - a) // block + 1
    for i in range(nblocks):
        for line in open(os.path.join(d, f"block_{i:06d}.txt")):
            p = line.split()
            if p and p[0] == "hit":
                hits.append((int(p[2]), mpz(p[4]), mpz(p[6])))
            if p and p[0] == "tested":
                tested += int(p[1])
    shutil.rmtree(d, ignore_errors=True)
    return hits, tested


def main():
    os.makedirs(OUT, exist_ok=True)
    params = read_params(PARAMS)
    c_abs = abs(mpz(params["c_num"]))
    width = mpz(params["Hi"]) - mpz(params["Lo"]) + 1
    big_l = int(params["L"])
    cases = [
        ("small_l_3", 3, 1, 2000, 500),
        ("small_l_12345", 12345, 10000, 15000, 1000),
        ("l_at_lfast", 1 << 28, (1 << 28) - 1000, (1 << 28) + 1000, 700),
        ("mid_987654321", 987654321, 987654321 - 3000, 987654321 + 3000, 1000),
        ("large_123456789012", 123456789012, 123456789012 - 3000, 123456789012 + 3000, 1000),
        ("block_first", 200000000000, 199999999000, 200000001999, 1000),
        ("block_last", 200000000999, 199999999000, 200000001999, 1000),
        ("end_L", big_l, big_l - 5000, big_l, 1000),
    ]
    results = []
    for name, l0, a, b, block in cases:
        x0 = gmpy2.isqrt(c_abs // l0)
        base = l0 * x0 * x0
        for label, delta in (("delta=1", 1), ("delta=E", width), ("delta=E/2", width // 2),
                             ("delta=0", 0), ("delta=E+1", width + 1)):
            m_prime = base - delta
            lo = m_prime + 1
            hi = m_prime + width
            assert delta <= l0 * (2 * x0 - 1)
            hits, tested = run_loop(f"{name}_{label}", lo, hi, a, b, block)
            planted = [h for h in hits if h[0] == l0]
            expect = 1 <= delta <= width
            if expect:
                ok = len(planted) == 1 and planted[0][1] == x0 and planted[0][2] == delta - 1
            else:
                ok = len(planted) == 0
            others = len(hits) - len(planted)
            results.append(f"{'PASS' if ok else 'FAIL'} {name} {label} l0={l0} X0={x0} "
                           f"X0>2^64={int(x0 >= 2**64)} expected_hit={int(expect)} "
                           f"reported={[(h[0], int(h[1]), int(h[2])) for h in planted]} "
                           f"other_hits_in_range={others} tested={tested}")
            print(results[-1], flush=True)
    with open(os.path.join(OUT, "RESULTS.txt"), "w") as fh:
        fh.write("\n".join(results) + "\n")
    sys.exit(0 if all(r.startswith("PASS") for r in results) else 1)


main()
