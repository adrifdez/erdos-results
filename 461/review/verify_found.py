import re
import sys

from witness_check import crt, least_exponent_reaching, literal_f, primes_below


def reconstruct(line):
    t = int(re.search(r"t=(\d+)", line).group(1))
    bound = int(re.search(r"b=(\d+)", line).group(1))
    claimed_f = int(re.search(r" f=(\d+)", line).group(1))
    base_part = re.search(r"base:(.*?) large:", line).group(1)
    large_part = re.search(r"large:(.*)$", line).group(1)
    residues = {}
    for p, exponent, x in re.findall(r"(\d+)\^(\d+):(\d+)", base_part):
        p, exponent, x = int(p), int(exponent), int(x)
        residues[p] = (p ** exponent, (x - 1) % (p ** exponent))
    for q, offset in re.findall(r"(\d+):(-?\d+)", large_part):
        q, offset = int(q), int(offset)
        if offset < 0:
            raise ValueError("unassigned large prime")
        low = (-1 - offset) % q
        chosen = None
        for lift in range(q):
            candidate = low + q * lift
            if all((candidate + 1 + j) % (q * q) for j in range(t)):
                chosen = candidate
                break
        if chosen is None:
            raise ValueError("no lift avoiding square")
        residues[q] = (q * q, chosen)
    primes = primes_below(t)
    if sorted(residues) != primes:
        raise ValueError("prime set mismatch")
    moduli = [residues[p][0] for p in primes]
    expected = [p ** least_exponent_reaching(p, t) for p in primes]
    if moduli != expected:
        raise ValueError("moduli mismatch")
    n, period = crt([residues[p][1] for p in primes], moduli)
    return t, bound, claimed_f, n, period, [residues[p][1] for p in primes], moduli


def main(path):
    all_ok = True
    for line in open(path):
        if not line.startswith("FOUND"):
            continue
        t, bound, claimed_f, n, period, residues, moduli = reconstruct(line)
        value = literal_f(n, t)
        ok = value <= bound and value == claimed_f
        all_ok &= ok
        print(f"t={t} b={bound} search_f={claimed_f} literal_f={value} ok={ok} n={n}")
        print(f"  residues={residues} moduli={moduli}")
    print("VERIFY_ALL_OK" if all_ok else "VERIFY_FAILED")


if __name__ == "__main__":
    main(sys.argv[1])
