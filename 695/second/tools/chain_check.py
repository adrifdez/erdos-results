#!/usr/bin/env python3
import argparse
import math
import random
import sys

FIRST_PRIMES = (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37)


def miller_rabin_base_count(n):
    if n < 341550071728321:
        return 7
    if n < 3825123056546413051:
        return 9
    if n < 318665857834031151167461:
        return 12
    raise ValueError("number too large for the deterministic base table")


def strong_probable_prime(n, base):
    odd_part = n - 1
    twos = 0
    while odd_part % 2 == 0:
        odd_part //= 2
        twos += 1
    x = pow(base, odd_part, n)
    if x in (1, n - 1):
        return True
    for _ in range(twos - 1):
        x = x * x % n
        if x == n - 1:
            return True
    return False


def is_prime_miller_rabin(n):
    if n < 2:
        return False
    for prime in FIRST_PRIMES:
        if n == prime:
            return True
        if n % prime == 0:
            return False
    return all(strong_probable_prime(n, base) for base in FIRST_PRIMES[: miller_rabin_base_count(n)])


def pollard_rho(n):
    if n % 2 == 0:
        return 2
    generator = random.Random(n)
    while True:
        shift = generator.randrange(1, n)
        x = y = generator.randrange(2, n)
        divisor = 1
        while divisor == 1:
            x = (x * x + shift) % n
            y = (y * y + shift) % n
            y = (y * y + shift) % n
            divisor = math.gcd(abs(x - y), n)
        if divisor != n:
            return divisor


def prime_factorization(n):
    factors = {}
    for trial in range(2, 1000):
        while n % trial == 0:
            factors[trial] = factors.get(trial, 0) + 1
            n //= trial
    pending = [n] if n > 1 else []
    while pending:
        value = pending.pop()
        if is_prime_miller_rabin(value):
            factors[value] = factors.get(value, 0) + 1
        else:
            divisor = pollard_rho(value)
            pending.extend([divisor, value // divisor])
    return dict(sorted(factors.items()))


def build_pratt_certificate(n, certificate):
    if n == 2 or n in certificate:
        return
    factors = prime_factorization(n - 1)
    for prime in factors:
        build_pratt_certificate(prime, certificate)
    for witness in range(2, n):
        if pow(witness, n - 1, n) == 1 and all(pow(witness, (n - 1) // prime, n) != 1 for prime in factors):
            certificate[n] = (witness, factors)
            return
    raise ValueError(f"{n} has no primitive root: not prime")


def verify_pratt_certificate(n, certificate, verified):
    if n == 2 or n in verified:
        return True
    if n not in certificate:
        return False
    witness, factors = certificate[n]
    product = 1
    for prime, exponent in factors.items():
        product *= prime**exponent
    if product != n - 1:
        return False
    if pow(witness, n - 1, n) != 1:
        return False
    for prime in factors:
        if pow(witness, (n - 1) // prime, n) == 1:
            return False
        if not verify_pratt_certificate(prime, certificate, verified):
            return False
    verified.add(n)
    return True


def check_chain(chain):
    problems = []
    for index in range(len(chain) - 1):
        if not chain[index] < chain[index + 1]:
            problems.append(f"not increasing at position {index + 1}")
        if chain[index + 1] % chain[index] != 1:
            problems.append(f"{chain[index + 1]} is not 1 mod {chain[index]}")
    certificate = {}
    verified = set()
    for prime in chain:
        if not is_prime_miller_rabin(prime):
            problems.append(f"{prime} fails deterministic Miller-Rabin")
            continue
        build_pratt_certificate(prime, certificate)
        if not verify_pratt_certificate(prime, certificate, verified):
            problems.append(f"{prime} has no valid Pratt certificate")
    return problems, certificate


def main():
    parser = argparse.ArgumentParser(description="Check a chain p_1 < ... < p_h with p_(i+1) = 1 mod p_i, all primes")
    parser.add_argument("numbers", nargs="*", type=int)
    parser.add_argument("--from-summary")
    parser.add_argument("--expect-length", type=int)
    parser.add_argument("--certificate-out")
    parser.add_argument("--label", default="chain")
    arguments = parser.parse_args()
    chain = list(arguments.numbers)
    if arguments.from_summary:
        with open(arguments.from_summary) as handle:
            for line in handle:
                if line.startswith("chain "):
                    chain = [int(word) for word in line.split(":", 1)[1].split()]
    if not chain:
        print(f"FAIL {arguments.label}: empty chain")
        sys.exit(1)
    problems, certificate = check_chain(chain)
    if arguments.expect_length is not None and len(chain) != arguments.expect_length:
        problems.append(f"length {len(chain)} differs from expected {arguments.expect_length}")
    if arguments.certificate_out:
        with open(arguments.certificate_out, "w") as handle:
            handle.write("pratt certificate lines: p witness q1^e1 q2^e2 ... (p - 1 = product, witness^(p-1) = 1,"
                         " witness^((p-1)/q) != 1 mod p)\n")
            for prime in sorted(certificate):
                witness, factors = certificate[prime]
                handle.write(f"{prime} {witness} " + " ".join(f"{q}^{e}" for q, e in factors.items()) + "\n")
    if problems:
        print(f"FAIL {arguments.label}")
        for problem in problems:
            print(f"  {problem}")
        sys.exit(1)
    print(f"PASS {arguments.label}: {len(chain)} primes from {chain[0]} to {chain[-1]}, "
          f"Pratt certificates for {len(certificate)} primes verified")


if __name__ == "__main__":
    main()
