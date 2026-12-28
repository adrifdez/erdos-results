# Claims to examine (Erdős problem 983)

For π(n) < k ≤ n, f(k,n) is the least r such that every A ⊆ {1, …, n} with |A| = k has primes p_1, …, p_r with more than r elements of A divisible only by primes from {p_1, …, p_r}. The number 1 has no prime factor and counts for every set of primes. M_r(n) is the largest |A|, A ⊆ {1, …, n}, such that no set of at most r primes covers more than r elements of A (a set S covers a when every prime factor of a is in S).

**Claim 1 (reduction).** For π(n) < k ≤ n, f(k,n) = min{r ≥ 0 : M_r(n) < k}. So the rows M_0(n), M_1(n), …, up to the first r with M_r(n) ≤ π(n), give f(k,n) for every k in that range.

**Claim 2 (values).** The values of M_r(n) in `../first/out/` (one file per (n, r), field `M`) are exact for 2 ≤ n ≤ 120 and every r of the row. The same values are in `../second/out/` (lines `n r M witness`), which reaches n = 141.

**Claim 3 (first program and checker).** `../first/check983.py` accepts a claim only if the witness has M elements and no set of at most r primes covers more than r of them, and the CNF it builds from the cut list for size M + 1 is refuted by CaDiCaL with a DRAT proof that drat-trim verifies. Then M_r(n) = M. The CNF includes three constraints that are not cuts (order within a support class, dominance: supp(b) ⊊ supp(a) and b ∈ A imply a ∈ A, and a lexicographic order between primes p, q > √n with ⌊n/p⌋ = ⌊n/q⌋). The claim is that these keep the CNF satisfiable whenever a valid A of size M + 1 exists. See `../first/README.md`.

**Claim 4 (second program).** `../second/m983.cpp` computes the same numbers by its own branch and bound, with its own pruning rules (see `../second/README.md`), and `../second/brute.py` agrees with it for n ≤ 24 straight from the definition.

**Claim 5 (comparisons).** The values agree with OEIS A400042 (f(π(n)+1, n), n = 2..28, which needs r = 0 to give 0 at n = 2, 3), with all 276 values f(π(n)+t, n), t = 1..4, 12 ≤ n ≤ 80 of Balsa's table (submission ogz7ng), and with the closed formula R(n) = min(2s+1, min_{1≤i≤s} (π(n/p_i)+i−1)), s = π(√n), for 4 ≤ n ≤ 120.
