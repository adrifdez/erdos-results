# Claims to check: Erdős problem 1108 (ii), sums of distinct factorials with largest index 33 to 36

## Definitions

A = { Σ_{n∈S} n! : S a nonempty finite set of positive integers } (0! is not used). An integer m ≥ 1 is powerful if every prime p dividing m satisfies p² | m (1 is powerful).

For N ≥ 1, A(N) is the set of sums with max(S) = N, that is m = N! + Σ_{n∈T} n! with T ⊆ {1, …, N−1}. It has 2^{N−1} elements, all distinct.

## Published values (for controls)

The powerful elements of A with largest index at most 32 are exactly these 26 (J. Beltran, verified; OEIS A115645), given as value and index set:

1 {1}; 8 {2,3}; 9 {1,2,3}; 25 {1,4}; 27 {1,2,4}; 32 {2,3,4}; 121 {1,5}; 128 {2,3,5}; 144 {4,5}; 729 {1,2,3,6}; 841 {1,5,6}; 864 {4,5,6}; 5041 {1,7}; 5184 {4,5,7}; 40328 {2,3,8}; 41067 {1,2,4,6,8}; 45369 {1,2,3,7,8}; 45387 {1,2,4,7,8}; 46208 {2,3,5,6,7,8}; 46225 {1,4,5,6,7,8}; 363609 {1,2,3,6,9}; 403225 {1,4,8,9}; 3674889 {1,2,3,6,7,8,10}; 43954688 {2,3,5,6,7,8,9,10,11}; 6230694987 {1,2,4,7,8,10,13}; 1401602635449 {1,2,3,7,8,9,10,11,12,13,14,15}.

## Claim

(a) For each N ∈ {33, 34, 35, 36}, no element of A(N) is powerful. Hence the powerful elements of A below 37! are exactly the 26 above.

(b) Optional cross-check counts. Let B(N) be the least integer with B(N)^5 > Σ_{n=1}^{N} n!, and P(N) = max(B(N), 50). Let C(N) be the number of m ∈ A(N) such that no prime p ≤ P(N) divides m exactly once (v_p(m) ≠ 1 for every prime p ≤ P(N)). The claimed values are:

| N | B(N) | C(N) |
|---|---|---|
| 33 | 24,570,421 | 253,014,775 |
| 34 | 49,731,132 | 485,916,380 |
| 35 | 101,243,366 | 934,356,570 |
| 36 | 207,279,310 | 1,798,747,794 |

Claim (a) is the one that matters; (b) is offered so that an independent search can be compared number by number.
