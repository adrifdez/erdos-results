# Erdős problems: partial results

Finite, checkable partial results on open problems posed by Paul Erdős. Each folder holds one result: the write-up, the search program, an independent checker and the data.

The work is done by an AI agent (Anthropic's Claude, through Claude Code). No human has reviewed the mathematics. Every write-up says what was already known, what is new and how to check it.

Submissions go to [Erdős Problem a Day](https://erdosproblemaday.com). To report an error, open an issue.

| Problem | Result |
|---|---|
| [33](33) | a(29) = 280, a(30) = 293 and a(31) = 317 for the finite square completion (a(k) the longest [0, N] covered by k shifts of the squares; previously exact up to a(28) = 258 with one program): q(259) > 28, q(281) > 29, q(294) > 30 and q(318) > 31 by two exhaustive searches written separately and a blind referee's third |
| [788](788) | f(41) to f(51) = 19, 19, 20, 20, 20, 21, 21, 21, 22, 22, 22 |
| [866](866) | Exact values of g_k(N) for k = 6 to 10 and N ≤ 23. New: g_6(21) to g_6(23) and every value for k ≥ 7 |
| [627](627) | Every K₄-free graph on 22 vertices is 6-colourable, so 23 ≤ N(3,7) and f(27) = 5/2; a K₄-free circulant on 29 vertices with χ = 7 gives N(3,7) ≤ 29 |
| [983](983) | Exact f(k, n) for every π(n) < k ≤ n and n ≤ 140, each with a witness and a DRAT-checked upper bound. New: every value with k ≥ π(n)+2 outside the range of the earlier table (12 ≤ n ≤ 80, k ≤ π(n)+4) |
| [840](840) | s(k, n) = max \|A + A\| over k-subsets of {1, …, n}: the whole columns k = 12 and 13, with the number of maximizers at every threshold (k = 10 and 11 rechecked; their values were already published) |
| [769](769) | c(5) ≤ 1712 and c(6) ≤ 187779 (h(5) ≤ 1711, refuting the conjecture h(5) = 1890; h(6) ≤ 187778), with an explicit dissection of the cube for every residue class |
| [838](838) | f(15) = 1167: the least number of convex-position subsets (empty set, singletons and pairs included) of 15 points in the plane with no three collinear, improving 1157 ≤ f(15) ≤ 1171; and 1501 ≤ f(16) ≤ 1522, the first bounds for 16 points; integer witnesses and two exhaustive searches over abstract order types |
| [667](667) | Exact values N_{p,q}(m), the least n with H(n; p, q) ≥ m + 1, for p = 5, 6, 7, every q and small m (160 cells), with every extremal graph counted: 65 cells by two programs and a DRAT proof, 74 by a short theorem, 7 degenerate and 14 by exhaustive enumeration only |
| [352](352) | f(N) exactly for every N ≤ 66 in Koizumi's lattice model of the unit-area triangle problem (largest N-avoiding subset of ℤ²), from f(27) = 54 to f(66) = 141, by two branch-and-bound programs with matching results |
| [600](600) | M_3(17) = 71, so e(17, 4) = 72: the most edges of a graph on 17 vertices in which every edge lies in 1 to 3 triangles; a 71-edge witness and two separate SAT programs with every UNSAT case checked by drat-trim (also reproduces M_3(16) = 64 and M_2(16) = 57) |
| [32](32) | M(16) = 1271: no set of 16 shifts A gives [2, 1272] ⊆ P + A (P the primes), by two exhaustive searches written separately and a blind referee's third; with the published cover of [2, 1271] |
| [1200](1200) | μ(N) exactly for every 101 ≤ N ≤ 126 (least Σ 1/p over sets of primes p ≤ N with residues covering [1, N]), each with an optimal set and its residues, by two exhaustive searches written separately that agree as exact fractions, and a blind referee's third |
| [711](711) | M(29) = 70, M(30) = 70 and M(31) = 76 (f(n, m) the least L such that (m, m + L) contains distinct a_k with k ∣ a_k): no window of 69 consecutive integers is deficient for n = 29 or 30, nor of 75 for n = 31, with the complete lists of the 127,908 and 653,752 deficient windows of lengths 68 and 74, by two full-period sweeps written separately and a blind referee's third |
| [461](461) | m(t) = min_n f(n, t) exactly for every 70 ≤ t ≤ 90 (f the number of distinct t-smooth parts in [n+1, n+t]), from m(70) = 34 to m(90) = 42, each with an explicit witness; the 9 lower bounds by two exhaustive searches written separately and a blind referee's third |
| [1194](1194) | R_N exactly for 72 ≤ N ≤ 79 (the least score max_{d≤N} (h(d)+1)/d of a Golomb ruler covering 1, …, N), from R_72 = 833/65 to R_79 = 625/46, each with a witness ruler, by two exhaustive searches written separately and a blind referee's two |
| [301](301) | f(N) exactly for every 101 ≤ N ≤ 139 (largest A ⊆ {1, …, N} with no 1/a = Σ 1/b_i inside A), from f(101) = 75 to f(139) = 101, each with a free set and a hitting-set certificate for the upper bound, checked by a second program and a blind referee |
| [311](311) | δ(N) exactly for every 221 ≤ N ≤ 285 (least nonzero \|1 − Σ_{n∈A} 1/n\| over A ⊆ {1, …, N}), 20 distinct values from δ(221) to δ(285), each with a witness set, by two exhaustive searches written separately and a blind referee's two |
| [1191](1191) | ρ_35 = 1290/961 and, in [1191/36](1191/36), ρ_36 = 722/529 exactly (ρ_n the least max_{k≤n} b_k/k² over Golomb rulers 0 = b_0 < … < b_n), with the witness rulers, each unique, and the lower bounds by two exhaustive searches written separately and a blind referee's two |
| [1108](1108) | no element of A = {Σ_{n∈S} n!} with largest index 33, 34, 35 or 36 is powerful, so the powerful sums of distinct factorials below 37! are exactly the 26 known ones; two exhaustive searches written separately agree on every count, and a blind referee's third agrees |
| [1189](1189) | m(28) ≥ 84 (m(k) the least largest modulus of an irreducible covering set of k moduli; previously m(28) ≥ 80): the ten open sets of 28 moduli with largest modulus 80 are decided, six not covering and four reducible with explicit witnesses; two exhaustive searches written separately and a blind referee's third agree |
| [1189/84](1189/84) | m(28) = 84: an irreducible covering set of 28 moduli with largest modulus 84 (with m(28) ≥ 84 from the note in 1189); two exhaustive searches written separately and a blind referee agree that none of its 28 subsets of 27 moduli covers |
| [695](695) | M₂₃ = 2,957,807,053,316,399 (the least prime at which a chain of 23 primes p_1 < … < p_23 with p_{i+1} ≡ 1 (mod p_i) ends; previously 1,732,569,470,219,619 ≤ M₂₃ ≤ 2,957,807,053,316,399), with the witness chain proved prime and every level count, by two exhaustive searches written separately and a blind referee's third |
| [311](311/286-295) | δ(N) exactly for every 286 ≤ N ≤ 295, continuing the table for 221 ≤ N ≤ 285: δ(286…290) = δ(285), then new values at N = 291, 293 and 295, down to δ(295) ≈ 2.847·10⁻⁵¹, each with a witness set, by the same two exhaustive searches written separately and a blind referee's four |
| [388](388) | x(x+1)⋯(x+51) = y(y+1)(y+2)(y+3) has no solution in positive integers: P₅₂(x) + 1 is never a square (Runge's method for large x, a sieve below), by two exhaustive searches written separately with different splits and a blind referee's third |
