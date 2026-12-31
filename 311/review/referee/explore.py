import math
import sys
from fractions import Fraction


def primes_up_to(limit):
    sieve = bytearray([1]) * (limit + 1)
    sieve[0:2] = b"\x00\x00"
    for i in range(2, int(limit ** 0.5) + 1):
        if sieve[i]:
            sieve[i * i :: i] = bytearray(len(sieve[i * i :: i]))
    return [i for i in range(limit + 1) if sieve[i]]


def top_exponent(p, n_value):
    k = 0
    power = 1
    while power * p <= n_value:
        power *= p
        k += 1
    return k, power


def lcm_upto(n_value):
    result = 1
    for p in primes_up_to(n_value):
        result *= top_exponent(p, n_value)[1]
    return result


def top_layer_residues(p, n_value, scale):
    k, power = top_exponent(p, n_value)
    multipliers = [m for m in range(1, n_value // power + 1) if m % p != 0]
    base = (scale // power) % p
    reachable = {0}
    for m in multipliers:
        step = base * pow(m, -1, p) % p
        reachable |= {(r + step) % p for r in reachable}
    return reachable, len(multipliers)


def main():
    n_value = int(sys.argv[1])
    claimed = Fraction(sys.argv[2])
    scale = lcm_upto(n_value)
    window = claimed * scale
    print("L digits", len(str(scale)), "W =", float(window), "log10 W", math.log10(window))
    log_count = 0.0
    log_density = 0.0
    log_modulus = 0.0
    for p in primes_up_to(n_value):
        reachable, layer_size = top_layer_residues(p, n_value, scale)
        if len(reachable) < p:
            print(p, "layer", layer_size, "residues", len(reachable), "of", p, "bits", round(math.log2(len(reachable)), 2), "filter bits", round(math.log2(p / len(reachable)), 2))
            log_count += math.log2(len(reachable))
            log_density += math.log2(len(reachable) / p)
            log_modulus += math.log2(p)
    print("total enumeration bits", round(log_count, 2), "modulus bits", round(log_modulus, 1))
    print("expected candidates log2", round(math.log2(2 * window) + log_density, 2))


main()
