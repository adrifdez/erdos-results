# Claims to examine (Erdős problem 866)

For k ≥ 3 and N ≥ 1 let g_k(N) be the least integer t ≥ 0 such that every set A ⊆ {1, …, 2N} with |A| ≥ N + t contains all pairwise sums b_i + b_j (i < j) of some k distinct integers b_1, …, b_k. The b_i may be zero or negative, they need not lie in A, and different pairs may have the same sum.

Claim 1 (table).

| N | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| g_6 | 2 | 3 | 4 | 5 | 5 | 6 | 7 | 7 | 7 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 8 | 9 | 9 |
| g_7 | 2 | 3 | 4 | 5 | 6 | 6 | 7 | 8 | 9 | 9 | 9 | 10 | 10 | 10 | 11 | 11 | 11 | 11 | 12 | 12 | 12 | 12 | 12 |
| g_8 | 2 | 3 | 4 | 5 | 6 | 7 | 7 | 8 | 9 | 10 | 11 | 11 | 11 | 12 | 12 | 13 | 13 | 13 | 14 | 14 | 14 | 15 | 15 |
| g_9 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 8 | 9 | 10 | 11 | 12 | 13 | 13 | 13 | 14 | 14 | 15 | 15 | 16 | 16 | 17 | 17 |
| g_10 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 15 | 15 | 16 | 16 | 17 | 18 | 18 | 19 |

Claim 2 (reduction). Let M_k(N) be the largest size of a set A ⊆ {1, …, 2N} containing no such configuration. Then g_k(N) = M_k(N) − N + 1. If A contains no configuration, then |A ∩ {2s+1, …, 2s+2n}| ≤ M_k(n) whenever 0 ≤ s and s + n ≤ N. Hence M_k(N) ≤ M_k(N−1) + 2.

Claim 3 (search). In `../search/search.cpp` elements are added in increasing order. For b_1 < … < b_k the largest sum is b_{k−1} + b_k and the second largest is b_{k−2} + b_k, and both are strictly larger than every other sum. So it is enough, when x is added, to look for configurations whose second largest sum is x and to mark their largest sum as forbidden. The program is exhaustive.

Claim 4 (certificates). `../certify/check.py FOLDER TERMS TOOLS N BOUND` accepts only if g_TERMS(N) ≤ BOUND is proved by the chain in FOLDER, given that CaDiCaL and drat-trim are correct. A chain file `NXX_rYY.tuples` lists k-tuples, and its step proves that a configuration-free subset of {1, …, 2·XX} must omit more than YY elements, using only earlier steps of the same chain.
