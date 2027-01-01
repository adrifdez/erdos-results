# Claims to check: Erdős problem 695, the least prime ending a chain of 23 primes

## Definitions

A *chain* of length h is a sequence of primes p_1 < p_2 < … < p_h with p_{i+1} ≡ 1 (mod p_i) for every i.

M_h is the least prime p at which some chain of length h ends.

H is defined by H(2) = 1 and H(p) = 1 + max{H(q) : q prime, q | p − 1} for odd primes p. A chain of length h ends at p if and only if H(p) ≥ h. So M_h = min{p prime : H(p) ≥ h}.

## Published values (for controls)

`data/published_values.txt` lists h and M_h for h = 2, …, 22, with M₂₂ = 866284735109723 (verified on erdosproblemaday.com as submission qpz92x).

`data/published_counts_H21_B65000000000000.txt` lists counts from a public search with H = 21 and B = 65000000000000. Each line gives j and the number of primes p ≤ ⌊B / 2^{21−j}⌋ with H(p) ≥ j, for j = 7, …, 21.

OEIS A082449 builds chains by taking the largest prime factor of p − 1 at each step. Its term a(22) = 2957807053316399 is known to end a chain of length 23. So M₂₃ ≤ 2957807053316399.

## Claim

(a) M₂₃ = 2957807053316399. Equivalently:

- 2957807053316399 is a prime with H ≥ 23;
- no prime p < 2957807053316399 has H(p) ≥ 23.

A witness chain of length 23:

2 5 11 89 179 359 719 1439 2879 414577 1658309 3316619 26532953 53065907 4457536189 106980868537 641885211223 3851311267339 92431470416137 369725881664549 739451763329099 1478903526658199 2957807053316399

(b) Optional cross-check numbers. Let B = 2957807053316399 and Y_j = ⌊B / 2^{23−j}⌋. Each line of `data/claimed_counts_H23.txt` gives j, Y_j and the number of primes p ≤ Y_j with H(p) ≥ j, for j = 1, …, 23. For example, the count is 1 for j = 23, 5 for j = 22 and 52 for j = 21.

Claim (a) is the one that matters. (b) is offered so that an independent search can be compared number by number.
