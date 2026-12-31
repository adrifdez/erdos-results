import re
import sys


def primes_below(t):
    return [p for p in range(2, t) if all(p % d for d in range(2, int(p ** 0.5) + 1))]


def crt(residues, moduli):
    n, m = 0, 1
    for r, q in zip(residues, moduli):
        k = ((r - n) * pow(m, -1, q)) % q
        n += m * k
        m *= q
    return n % m


def smooth_part(x, primes):
    s = 1
    for p in primes:
        while x % p == 0:
            x //= p
            s *= p
    return s


def f(n, t):
    primes = primes_below(t)
    return len({smooth_part(n + i, primes) for i in range(1, t + 1)})


def parse(line):
    t = int(re.search(r"t=(\d+)", line).group(1))
    residues = [int(x) for x in re.search(r"residues=\[([^\]]*)\]", line).group(1).split(",")]
    moduli = [int(x) for x in re.search(r"moduli=\[([^\]]*)\]", line).group(1).split(",")]
    return t, residues, moduli


def expected_moduli(t):
    result = []
    for p in primes_below(t):
        m = p
        while m < t:
            m *= p
        result.append(m)
    return result


def main():
    failures = 0
    for line in open(sys.argv[1]):
        if "residues=" not in line:
            continue
        t, residues, moduli = parse(line)
        claimed = int(re.search(r"\b(?:ub|bound|m)=(\d+)", line).group(1))
        if moduli != expected_moduli(t):
            print(f"t={t} moduli mismatch")
            failures += 1
            continue
        n = crt(residues, moduli)
        given = re.search(r"\bn=(\d+)", line)
        if given and int(given.group(1)) != n:
            print(f"t={t} n differs from the CRT value")
            failures += 1
            continue
        value = f(n, t)
        status = "ok" if value <= claimed else "FAIL"
        failures += status != "ok"
        print(f"t={t} claimed<={claimed} f(n,t)={value} digits={len(str(n))} {status} n={n}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
