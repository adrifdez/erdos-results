import ast
import re
import sys


def primes_below(limit):
    return [p for p in range(2, limit) if all(p % d for d in range(2, int(p ** 0.5) + 1))]


def least_exponent_reaching(p, t):
    exponent = 1
    while p ** exponent < t:
        exponent += 1
    return exponent


def smooth_part(m, primes):
    part = 1
    for p in primes:
        while m % p == 0:
            m //= p
            part *= p
    return part


def literal_f(n, t):
    primes = primes_below(t)
    return len({smooth_part(m, primes) for m in range(n + 1, n + t + 1)})


def crt(residues, moduli):
    value, modulus = 0, 1
    for r, q in zip(residues, moduli):
        step = ((r - value) * pow(modulus, -1, q)) % q
        value += modulus * step
        modulus *= q
    return value % modulus, modulus


def check_line(line):
    t = int(re.search(r"t=(\d+)", line).group(1))
    bound = int(re.search(r"ub=(\d+)", line).group(1))
    classes = int(re.search(r"classes=(\d+)", line).group(1))
    residues = ast.literal_eval(re.search(r"residues=(\[[^\]]*\])", line).group(1))
    moduli = ast.literal_eval(re.search(r"moduli=(\[[^\]]*\])", line).group(1))
    primes = primes_below(t)
    expected_moduli = [p ** least_exponent_reaching(p, t) for p in primes]
    moduli_ok = moduli == expected_moduli
    residues_ok = len(residues) == len(moduli) and all(0 <= r < q for r, q in zip(residues, moduli))
    n, period = crt(residues, moduli)
    congruences_ok = all(n % q == r for r, q in zip(residues, moduli))
    f_value = literal_f(n, t)
    f_shifted = literal_f(n + period, t)
    f_shifted_twice = literal_f(n + 7 * period, t)
    verdict = moduli_ok and residues_ok and congruences_ok and f_value <= bound and f_value == f_shifted == f_shifted_twice
    return {
        "t": t,
        "bound": bound,
        "classes_field": classes,
        "moduli_ok": moduli_ok,
        "residues_ok": residues_ok,
        "n_digits": len(str(n)),
        "n": n,
        "f": f_value,
        "f_n_plus_M": f_shifted,
        "f_n_plus_7M": f_shifted_twice,
        "ok": verdict,
    }


def main(path):
    all_ok = True
    for line in open(path):
        if not line.strip():
            continue
        result = check_line(line)
        all_ok &= result["ok"]
        print(
            f"t={result['t']} b={result['bound']} classes_field={result['classes_field']} "
            f"moduli_ok={result['moduli_ok']} residues_ok={result['residues_ok']} "
            f"digits(n)={result['n_digits']} f(n)={result['f']} f(n+M)={result['f_n_plus_M']} "
            f"f(n+7M)={result['f_n_plus_7M']} ok={result['ok']}"
        )
        print(f"  n={result['n']}")
    print("ALL_OK" if all_ok else "SOME_FAILED")


if __name__ == "__main__":
    main(sys.argv[1])
