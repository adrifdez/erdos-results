# Erdős #1108 (ii): powerful values of N! + Σ_{n∈T} n!, second independent program

Written by an AI (Claude, Anthropic) as an independent cross-check. No human has reviewed it.

## Question

A(N) is the set of m = N! + Σ_{n∈T} n! with T ⊆ {1, …, N−1}; there are 2^{N−1} of them.
For every N ≤ 36 the program lists every powerful m in A(N) with its index set S = T ∪ {N},
and the count

    C(N) = #{ m ∈ A(N) : v_p(m) ≠ 1 for every prime p ≤ P(N) },

where B(N) is the least integer with B(N)^5 > Σ_{n=1}^{N} n! and P(N) = max(B(N), 50).

## Notation

Fix N and a split N − 1 = a + b (default a = ⌊(N−1)/2⌋). Write T = T_L ∪ T_H with
T_L ⊆ {1, …, a} and T_H ⊆ {a+1, …, N−1}, encoded by the bit masks i (bit k ↔ index k+1) and
j (bit k ↔ index a+1+k). The sum with masks (i, j) has global index j·2^a + i and value

    m(i, j) = M(j) + s(i),   s(i) = Σ_{n∈T_L} n!,   M(j) = N! + Σ_{n∈T_H} n!.

s(i) < 2^63 is kept exactly (a ≤ 20); M(j) is a GMP integer. Since n! > Σ_{k<n} k!, distinct
subsets have distinct sums, so the 2^{N−1} indices enumerate A(N) once each.

For a prime p, "exactly once" means v_p(m) = 1, i.e. m ≡ 0 (mod p) and m ≢ 0 (mod p²).
Every residue below is computed from the factorials mod p or mod p², so it depends only on
m mod p², which is all v_p(m) = 1 needs.

## Method

The primes p ≤ P are split in three classes. Each class marks exactly the indices with
v_p(m) = 1 for its primes; the marks of all three classes are OR-ed, so an index is unmarked
iff no prime p ≤ P divides m exactly once. C(N) is the number of unmarked indices.

1. **Mask primes** (p ≤ 47 by default). m ≡ c + s(i) (mod p²) with c = M(j) mod p². For every
   c ∈ [0, p²) a bit mask over i of {i : v_p(c + s(i)) = 1} is precomputed: i belongs to the mask
   of c iff c ≡ −s(i) (mod p) and c ≢ −s(i) (mod p²), which is how the table is filled (p − 1 of the
   p classes c ≡ −s(i) (mod p) are marked). In block j the mask of c = M(j) mod p² is OR-ed in.

2. **Grouped primes** (47 < p ≤ 8192). For each prime the low masks i are grouped by
   ρ = s(i) mod p, and each entry stores q_L = ⌊(s(i) mod p²)/p⌋. In block j let
   M(j) mod p² = q_H·p + r_H. p | m iff ρ ≡ −r_H (mod p), so only the group ρ = (−r_H) mod p
   is visited. For it, ρ + r_H = δ·p with δ = 0 if r_H = 0 and δ = 1 otherwise, hence

       m mod p² = (q_L + q_H + δ)·p mod p²,

   and p² | m iff q_L ≡ −(q_H + δ) (mod p). Entries failing this are marked; the others are
   recorded as square events (i, p).

3. **Meet-in-the-middle primes** (8192 < p ≤ P). For each prime separately:
   ℓ(i) = s(i) mod p for all 2^a masks and t(j) = −M(j) mod p for all 2^b masks are formed by
   doubling (ℓ of i + 2^k is ℓ(i) + (k+1)! mod p, and similarly for t). p | m(i, j) iff
   ℓ(i) = t(j). The pairs are found exactly as follows.
   * F is a bit map indexed by ℓ >> s_F; all ℓ(i) set their bit. Every j with F[t(j) >> s_F]
     set becomes a candidate (t(j), j). A j with t(j) = ℓ(i) for some i has the same shifted
     value, so no true match is lost.
   * The candidates are bucketed by t >> s_C (counting sort) and a second bit map G indexed by
     t >> s_G is filled from them. Every i with G[ℓ(i) >> s_G] set scans the bucket ℓ(i) >> s_C,
     which holds every candidate with t = ℓ(i) (equal values have equal shifted values), and
     compares t = ℓ(i) exactly.
   Each candidate is in one bucket and each i is visited once, so every pair with ℓ(i) = t(j)
   is reported exactly once. For a pair, m mod p² is the sum of four table look-ups
   (s(i) mod p² from two half-tables, M(j) mod p² from two half-tables). If it is non-zero,
   bit j·2^a + i of a global bit map (2^{N−1} bits) is set with an atomic OR; if it is zero the
   square event (j·2^a + i, p) is recorded.

The meet-in-the-middle phase ends (all threads joined) before the block pass reads the bit map.

**Block pass.** For each j: start from row j of the global bit map, OR the mask-prime masks,
mark the grouped primes as in 2. The unmarked i are counted (C(N)) and each one is tested:

* r := m; every mask prime p with p | m (read from m mod Q, Q the product of the mask primes,
  using M(j) mod Q and s(i) mod Q) and every prime of a square event at this index is divided out
  completely;
* m is reported powerful iff r = 1, r is a perfect square (`mpz_perfect_square_p`) or r is a
  perfect cube (filter by cubic residues mod 7, 9, 13, 19, 37, then exact `mpz_root`).

For an unmarked m every prime p ≤ P that divides m has v_p(m) ≥ 2, so it is either a mask prime
(tested directly) or appears as a square event of its class (classes 2 and 3 record every
index with p² | m). Hence r is m with every prime ≤ P removed.

### Lemma (why the test on r decides powerfulness)

Let m ∈ A(N) have v_p(m) ≠ 1 for all p ≤ P, where P ≥ B and B^5 > Σ_{n≤N} n!. Write m = s·r with
s the P-smooth part. Then m is powerful iff r = 1, r is a square, or r is a cube.

*Proof.* Every exponent in s is ≥ 2 by hypothesis and s, r are coprime, so m is powerful iff r
is. If r = x² or x³ then every exponent of r is a positive multiple of 2 or 3, so r is powerful;
r = 1 is powerful. Conversely let r > 1 be powerful, r = ∏ q_k^{e_k} with all q_k > P ≥ B and
e_k ≥ 2. Then B^{Σe_k} < r ≤ m ≤ Σ_{n≤N} n! < B^5, so Σ e_k ≤ 4. With every e_k ≥ 2 the exponent
vector is (2), (3), (4) or (2, 2), so r is q², q³, (q²)² or (q₁q₂)²: a square or a cube. ∎

Consequently a non-marked m that fails the test is not powerful, a marked m is not powerful
(some p divides it exactly once), and the reported list is complete and correct.

### The brute force (brute/brute.py)

Written separately, in Python with exact integers (gmpy2 only for gcd and is_square). For each
of the 2^{N−1} subsets it forms m and computes:

* C(N): g = gcd(m, ∏_{p≤P} p) is squarefree; v_p(m) ≠ 1 for all p ≤ P iff p² | m for every p | g
  iff g² | m.
* powerful (only needed when the C condition holds, since a prime dividing m exactly once rules
  powerfulness out): with K = ⌊(Σ n!)^{1/3}⌋ + 1 and g₃ = gcd(m, ∏_{p≤K} p), require g₃² | m, strip
  those primes, and accept iff the rest is 1 or a perfect square. The rest has only primes
  q > K > m^{1/3}, so it has at most two prime factors with multiplicity and is powerful iff it is
  1 or q². This uses the cube-root bound, not the B^5 argument above.

B is found by binary search on integer fifth powers, not by a root function.

## Files

* `src/powerful_sums.cpp` main program (C++17, GMP, threads). Options: `--n`, `--threads`,
  `--split a`, `--mask-bound`, `--csr-bound` (upper end of class 2), `--filter-bits`,
  `--guard-bits`, `--out`. Compiled with `-DBROKEN_VARIANT=k` it builds deliberately broken
  variants (see below).
* `brute/brute.py` brute force.
* `tests/run_tests.sh` builds everything, runs every configuration and comparison, writes
  `out/`. `tests/compare.py` does the comparisons. `tests/published_le32.txt` is the published
  control list.
* `out/` test outputs: `brute_1_22.txt`, `runs/<config>/N<n>.txt`, `compare_*.txt`,
  `test_summary.txt`, `timing_default.txt`.
* `job/` self-contained job for N = 33…36: `powerful_sums.cpp` (same source) and `run.sh`.

## Results for N ≤ 32 (default settings, `out/runs/default/`)

| N | B(N) | P(N) | C(N) | powerful m in A(N) |
|---|---|---|---|---|
| 1 | 2 | 50 | 1 | 1 {1} |
| 2 | 2 | 50 | 0 | — |
| 3 | 2 | 50 | 2 | 8 {2,3}; 9 {1,2,3} |
| 4 | 3 | 50 | 3 | 25 {1,4}; 27 {1,2,4}; 32 {2,3,4} |
| 5 | 3 | 50 | 5 | 121 {1,5}; 128 {2,3,5}; 144 {4,5} |
| 6 | 4 | 50 | 9 | 729 {1,2,3,6}; 841 {1,5,6}; 864 {4,5,6} |
| 7 | 6 | 50 | 16 | 5041 {1,7}; 5184 {4,5,7} |
| 8 | 9 | 50 | 32 | 40328 {2,3,8}; 41067 {1,2,4,6,8}; 45369 {1,2,3,7,8}; 45387 {1,2,4,7,8}; 46208 {2,3,5,6,7,8}; 46225 {1,4,5,6,7,8} |
| 9 | 14 | 50 | 62 | 363609 {1,2,3,6,9}; 403225 {1,4,8,9} |
| 10 | 21 | 50 | 127 | 3674889 {1,2,3,6,7,8,10} |
| 11 | 34 | 50 | 257 | 43954688 {2,3,5,6,7,8,9,10,11} |
| 12 | 56 | 56 | 511 | — |
| 13 | 93 | 93 | 878 | 6230694987 {1,2,4,7,8,10,13} |
| 14 | 157 | 157 | 1593 | — |
| 15 | 269 | 269 | 2915 | 1401602635449 {1,2,3,7,8,9,10,11,12,13,14,15} |
| 16 | 468 | 468 | 5252 | — |
| 17 | 824 | 824 | 9664 | — |
| 18 | 1467 | 1467 | 17963 | — |
| 19 | 2641 | 2641 | 33322 | — |
| 20 | 4805 | 4805 | 62041 | — |
| 21 | 8830 | 8830 | 115870 | — |
| 22 | 16376 | 16376 | 216628 | — |
| 23 | 30646 | 30646 | 406970 | — |
| 24 | 57843 | 57843 | 767047 | — |
| 25 | 110074 | 110074 | 1446975 | — |
| 26 | 211124 | 211124 | 2741320 | — |
| 27 | 408019 | 408019 | 5204876 | — |
| 28 | 794313 | 794313 | 9901664 | — |
| 29 | 1557256 | 1557256 | 18876206 | — |
| 30 | 3073833 | 3073833 | 36030310 | — |
| 31 | 6107391 | 6107391 | 68886207 | — |
| 32 | 12212229 | 12212229 | 131944267 | — |

26 powerful values in total for N ≤ 32, all with max index ≤ 15: exactly the published list
(`tests/published_le32.txt`), with the same index sets and nothing else.

## Tests (`tests/run_tests.sh`, summary in `out/test_summary.txt`)

Configurations of the main program (all compared on C(N), P(N) and the full powerful list):

| label | options | N range | exercises |
|---|---|---|---|
| default | — | 1–32 | masks ≤ 47, grouped ≤ 8192, meet-in-the-middle above |
| mixed | `--mask-bound 5 --csr-bound 13` | 1–28 | meet-in-the-middle from p = 17, including p ≤ N |
| allmitm | `--mask-bound 0 --csr-bound 0` | 1–24 | every prime, p = 2 included, by meet-in-the-middle |
| allcsr | `--mask-bound 0 --csr-bound 1000000` | 1–24 | every prime by the grouped path |
| lowsplit | `--split 3 --csr-bound 30` | 4–24 | tiny low part, big high part |
| lowheavy | `--split N−5 --mask-bound 7 --csr-bound 60` | 6–25 | big low part, tiny high part |
| filter1 | `--filter-bits 1 --guard-bits 1` | 1–26 | dense filters, many false candidates |
| split17 | `--split 17` | 29–32 | low list of 2^17 (the N = 36 size) |
| split13 | `--split 13` | 29–32 | high list of 2^18 (the N = 36 size) |
| bounds | `--mask-bound 13 --csr-bound 1000` | 29–31 | other class boundaries |
| mixedlarge | `--mask-bound 5 --csr-bound 13` | 29–30 | small primes by meet-in-the-middle at large N |

Results (all as required):

* brute force, N = 1…22 (`out/brute_1_22.txt`): default, mixed, allmitm, allcsr and filter1 agree
  on all 22 values of N.
* lowsplit 21/21, lowheavy 20/20, mixed 28/28, allmitm 24/24, allcsr 24/24, filter1 26/26,
  split17 4/4, split13 4/4, bounds 3/3, mixedlarge 2/2 agree with default.
* published list: 26 found, 26 published, 0 extra, 0 lost.

Deliberately broken variants (`-DBROKEN_VARIANT=k`), each run with default (N ≤ 28) and mixed
(N ≤ 22) settings; every one fails, as it must:

1. counts every p | m as "exactly once" (drops the p² exception, in all three classes):
   brute agreement 2/22 (only N = 1, 2), e.g. N = 3: C = 0 instead of 2, 8 and 9 lost;
   N = 8: C = 10 instead of 32, all six values lost; N = 15: 1401602635449 lost.
2. forgets the N! term in the meet-in-the-middle targets: default settings agree with the brute
   force only where no meet-in-the-middle prime exists (20/22; N = 21: C = 115855 instead of
   115870, N = 22: 216490 instead of 216628) and with the correct program on 20/28 (N = 21…28
   differ); mixed settings 2/22.
3. drops the carry δ in the grouped p² test: brute 14/22 (default), 6/22 (mixed); 15/28
   against the correct program.

## Timing (4 threads, `nice -n 19`, shared AMD EPYC 7502P, default settings)

| N | split | meet-in-the-middle primes | MITM s | tables s | block pass s | total s |
|---|---|---|---|---|---|---|
| 28 | 13+14 | 62508 | 1.48 | 0.05 | 1.27 | 2.80 |
| 29 | 14+14 | 117149 | 3.65 | 0.12 | 1.73 | 5.50 |
| 30 | 14+15 | 220690 | 9.31 | 0.10 | 3.44 | 12.86 |
| 31 | 15+15 | 418696 | 24.43 | 0.21 | 5.20 | 29.85 |
| 32 | 15+16 | 800015 | 66.25 | 0.21 | 10.50 | 76.99 |

With split 17 (low list 2^17) N = 32 took 92.3 s of MITM, with split 13 (high list 2^18)
115.5 s. A least-squares fit over the 13 runs (N = 28…32, three splits) of thread time per
prime gives 2.14 ns per low element, 1.57 ns per high element and 93 ns per exactly-once or
square event (events counted by the program); it reproduces the largest run of each family
within 3 %. Extrapolation (8 threads assumed to scale linearly from 4; π(P) counted exactly):

| N | split | MITM primes | events (est.) | MITM thread s | wall, 8 threads |
|---|---|---|---|---|---|
| 33 | 16+16 | 1539688 | 2.7·10^9 | 628 | 1.3 min |
| 34 | 16+17 | 2984895 | 5.8·10^9 | 1573 | 3.3 min |
| 35 | 17+17 | 5827860 | 1.2·10^10 | 3976 | 8.3 min |
| 36 | 17+18 | 11458497 | 2.6·10^10 | 10343 | 21.5 min |

At N = 36 the high-side probe reads a 256 KB filter instead of the L1-sized one of the split-13
runs; the profile of the split-17 runs puts that at about +15 % on the high side, so I expect
22–30 min of MITM for N = 36 and about 35–50 min in total for N = 33…36 including the block
passes (about 240 ns per survivor; C(36) is expected near 1.8·10^9 from the trend
C(N)/2^{N−1} = 7.4 %, 7.0 %, 6.7 %, 6.4 %, 6.1 % for N = 28…32). Memory at N = 36: global bit map
2^35 bits = 4 GiB, grouped tables 1013 × 2^17 × 4 B = 0.53 GB, masks 10466 × 16 KB = 0.17 GB,
primes 46 MB, about 6 MB per thread: about 4.9 GB (N = 32 measured 0.47 GB RSS, matching the same
formula).

## Job for N = 33…36

`job/run.sh` compiles `job/powerful_sums.cpp` (identical to `src/powerful_sums.cpp`) with

    g++ -O3 -march=native -std=c++17 -o powerful_sums powerful_sums.cpp -lgmp -lpthread

and for each N in 33 34 35 36 not yet finished (an `out/N<n>.txt` ending in the line
`complete`; the program writes it through a temporary file and a rename) runs

    nice -n 19 ./powerful_sums --n "$n" --threads "$THREADS" --out out/N$n.txt > out/N$n.stdout 2> out/N$n.log

with `THREADS=${THREADS:-8}`. Progress (every 5 % of the primes) goes to `out/N<n>.log`. It ends
with one `SUMMARY | N=33 C=… powerful=… seconds=… | …` line, also written to `out/summary.txt`.
`NS="10 11"` overrides the list of N; that was used to test the resume logic.
