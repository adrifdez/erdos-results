# Claims to check (Erdős #461)

Definitions. For a prime p and an integer m, v_p(m) is the exponent of p in m. For t ≥ 2, s_t(m) = ∏_{p < t, p prime} p^{v_p(m)}, the t-smooth part of m. f(n,t) is the number of distinct values of s_t(m) for m ∈ [n+1, n+t]. m(t) = min over n ≥ 0 of f(n,t).

Published before (J. Beltran, erdosproblemaday.com submission 63ajqh): m(65..69) = 32, 32, 32, 33, 33.

Claims:

1. For every t ≥ 2 and every n, f(n,t+1) ≥ f(n,t). Hence m(t+1) ≥ m(t) for all t.
2. Each line of `witnesses.txt` gives t, a bound b, and residues of n modulo the listed moduli (moduli are p^{a_p} for the primes p < t, in increasing order, with a_p the least exponent such that p^{a_p} ≥ t). The n obtained by the Chinese remainder theorem satisfies f(n,t) ≤ b. Here b = m(t) of claim 4.
3. There is no n ≥ 0 with f(n,t) ≤ b for these pairs (t, b): (70,33), (73,34), (76,35), (77,36), (80,37), (83,38), (85,39), (88,40), (90,41).
4. Hence m(70), …, m(90) = 34, 34, 34, 35, 35, 35, 36, 37, 37, 37, 38, 38, 38, 39, 39, 40, 40, 40, 41, 41, 42.

You may also use, if you prove it yourself: f(n,t) depends only on n modulo ∏_{p<t} p^{a_p}.
