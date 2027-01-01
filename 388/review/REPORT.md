# Referee report: Erdős problem 388, block lengths (52, 4)

Claims checked (from `review/claims.md`):

- (A) For every integer x ≥ 1, P_52(x) + 1 is not a perfect square, where P_52(x) = x(x+1)⋯(x+51).
- (B) Hence x(x+1)⋯(x+51) = y(y+1)(y+2)(y+3) has no solution in positive integers x, y.

I tried to refute both claims. I found no refutation, and I confirmed both with a method and code I wrote myself. I did not read or run the authors' code or notes. For method ideas I read two published write-ups: Torres's README and WRITEUP (github.com/alextorres94/erdos-388, page text only, no code) and the summary page of submission j5kqki on erdosproblemaday.com.

| Claim | Verdict |
|---|---|
| (A) | **confirmed**: no x ≥ 1 makes P_52(x) + 1 a square |
| (B) | **confirmed**: it follows from (A) by the identity y(y+1)(y+2)(y+3) + 1 = (y²+3y+1)² |

Sections 1–7 prove (A) and (B). The proof has two parts: an argument covering every x ≥ 2·10^13, which ends in an exhaustive finite loop (Section 5), and an exhaustive sieve for 1 ≤ x ≤ 2·10^13 (Section 6). Sections 8–11 cover the controls, the broken variants, the comparison with published counts, and the times.

---

## 1. Reduction

Fix k = 52 and m = 26. For an integer x ≥ 1 put X = 2x + 51. X is odd, X ≥ 53, and every odd X ≥ 53 comes from exactly one x ≥ 1.

**Lemma 1.** 2^52 (P_52(x) + 1) = F(X), where

F(X) = ∏_{i=1}^{26} (X² − (2i−1)²) + 4^26.

*Proof.* For j = 0, …, 51 we have 2(x + j) = X − (51 − 2j). As j runs over 0..51, the number 51 − 2j runs over the odd integers −51, …, −1, 1, …, 51. Pair ±(2i−1) to get 2^52 P_52(x) = ∏_i (X − (2i−1))(X + (2i−1)) = ∏_i (X² − (2i−1)²). Then add 2^52 = 4^26 to both sides. ∎

So P_52(x) + 1 = z² if and only if F(X) = Y² with Y = 2^26 z. In particular, any integer Y ≥ 0 with Y² = F(X) is divisible by 2^26, because v_2(Y²) = 52 + v_2(P_52(x) + 1) ≥ 52.

Write F(X) = A(X²), with A(w) = ∏_{i=1}^{26} (w − (2i−1)²) + 4^26 ∈ Z[w].

## 2. Runge data

Let q(w) be the polynomial part, at w = ∞, of the expansion of √A(w). It has degree 13. Its coefficients turn out to be integers (listed constant term first, so q_13 = 1):

```
q_0  = -352236080655793330243665819775207598765
q_1  = -137495845262631738176372260519120315
q_2  = -115263611051859576681355816070430
q_3  = 1046557702317891048673467092390
q_4  = -9304032562183584440503529735
q_5  = 45953550627455232636480567
q_6  = -139691507189168133889716
q_7  = 273361178777884978116
q_8  = -352765303341725547
q_9  = 301869527883235
q_10 = -168837530446
q_11 = 59103798
q_12 = -11713
q_13 = 1
```

The next two coefficients of the expansion √A = q(w) + c/w + c1/w² + … are also integers:

- c = −893551562749223343345132652559085889781760 (≈ −8.9355·10^41)
- c1 = −2265848319326452260389185487073887048597372928 (≈ −2.2658·10^45)

Set Q(X) = q(X²) ∈ Z[X]. The proofs below use only these explicit integers and exact polynomial identities and inequalities. Whether q, c and c1 really are the Laurent coefficients does not matter for correctness; that only explains why the inequalities hold.

I computed these data two independent ways:

1. `code/runge.py`: an exact power-series square root over Q (Python `Fraction`), in the variable v = 1/w.
2. `code/runge_check.gp`: a PARI/GP series `sqrt` in the variable t = 1/X.

PARI also confirms three things: the odd powers of X vanish, the denominator of Q is 1, and F − Q² has degree 24 with leading coefficient 2c. Both computations give identical q, c and c1. The logs are `logs/runge_check_gp_52.log` and `logs/data/params_52.json`.

## 3. Lemma 2 (enclosure, valid for all large X)

Define the integer polynomials

- G1(w) = w·q(w) + c
- G2(w) = (w·q(w) + c)² − w²·A(w)
- G3(w) = w²·q(w) + c·w + 2c1
- G4(w) = w⁴·A(w) − (w²·q(w) + c·w + 2c1)²

**Lemma 2.** G1, G2, G3 and G4 are strictly positive for every real w ≥ 10^4. Hence for every real X ≥ 100 (in particular for X ≥ X1 = 4·10^13 + 51), with Y = √F(X) > 0 and L(X) = Q(X) − Y:

|c| < L(X)·X² < |c| + 2|c1|/X².

*Proof of positivity.* G1 and G3 have leading coefficient 1. The cancellation of the top coefficients of G2 and G4 is exact, leaving degrees 13 and 15 with the same leading coefficient 2|c1| > 0. For each G_i, `code/certify.py` computes the Taylor shift G_i(a + y) ∈ Z[y] exactly, with a = 10^4 and with a = W1 = X1². In both cases every coefficient is ≥ 0 and the constant term is > 0, so G_i(a + y) > 0 for every real y ≥ 0. As an independent check, PARI/GP's `polsturm` counts 0 real roots of H_i(X) = G_i(X²) on [X1, +∞) and finds H_i(X1) > 0 (`logs/runge_check_gp_52.log`).

*Proof of the enclosure.* Let w = X² ≥ W1.

- G1 > 0 says q + c/w > 0. G2 > 0 says A < (q + c/w)². Since Y = √A > 0, this gives Y < q + c/w, that is, L·w > −c = |c|.
- G3 > 0 says R := q + c/w + 2c1/w² > 0. G4 > 0 says A > R². So Y > R, that is, L·w < |c| + 2|c1|/w. ∎

A numerical sanity check, not used in the proof: at 205 sample points X ∈ [X1, 10·X1] ∪ {10^20+1, 10^30+1, 10^50+1}, evaluated with exact integer square roots, the ratio (L·X² − |c|)·X²/|c1| equals 1.000000000000 to 12 digits. The window allows any value in (0, 2). See `logs/enclosure_sample.log`.

## 4. Lemma 3 (a 2-adic congruence)

**Lemma 3.** For every odd integer X, Q(X) ≡ 65536 (mod 2^17).

*Proof.* Write X² = 1 + 8u with u ∈ Z. Taylor-expand q at w = 1: q(1 + 8u) = Σ_{j=0}^{13} d_j 8^j u^j, where d_j = Σ_i q_i·C(i, j) ∈ Z. Exact computation gives v_2(d_j) + 3j = 17, 20, 21, 23, 24, 28, 29, 31, 32, 35, 36, 38, 39 for j = 1, …, 13. So every term with j ≥ 1 is ≡ 0 (mod 2^17). The remaining term is d_0 = q(1) ≡ 65536 (mod 2^17). ∎

Independent check: PARI evaluates Q at all 2^16 odd residues modulo 2^17, and the image is the single value {65536}. The bound 17 is sharp, because modulo 2^18 the image has 2 values; this is the control that must fail in `logs/runge_check_gp_52.log`.

## 5. Every x ≥ 2·10^13 is excluded (finite ℓ-loop)

Let x1 = 2·10^13 and X1 = 2·x1 + 51 = 40000000000051.

**Proposition.** Suppose P_52(x) + 1 = z² with x ≥ x1, so X ≥ X1. Set Y = 2^26 z and ℓ = Q(X) − Y. Then ℓ is an integer, and:

1. N_lo ≤ ℓ·X² ≤ N_hi, where N_lo = |c| + 1 and N_hi = |c| + ⌊2|c1|/X1²⌋:
   - N_lo = 893551562749223343345132652559085889781761
   - N_hi = 893551562749223343345135484869485040624693
   - window width W = 2832310399150842933
2. ℓ ≡ 65536 (mod 2^17).
3. 65536 ≤ ℓ ≤ ℓ_max = ⌊N_hi/X1²⌋ = 558469726716840.

*Proof.* Y is an integer with Y² = F(X) (Lemma 1), and Q(X) ∈ Z, so ℓ ∈ Z.

- (1): By Lemma 2, ℓX² is an integer in the open interval (|c|, |c| + 2|c1|/X²), which lies inside (|c|, |c| + 2|c1|/X1²].
- (2): Y ≡ 0 (mod 2^26) by Lemma 1, and Q(X) ≡ 65536 (mod 2^17) by Lemma 3.
- (3): ℓ > 0 by (1), and the least positive member of the class is 65536. The upper bound is ℓ ≤ N_hi/X² ≤ N_hi/X1². ∎

So every solution with x ≥ x1, however large, gives a pair (ℓ, X) with ℓ in the finite list {65536 + 2^17·t : 0 ≤ t ≤ 4260785878}, which has 4,260,785,879 values, and X an integer with ⌈N_lo/ℓ⌉ ≤ X² ≤ ⌊N_hi/ℓ⌋.

**Search.** For every ℓ in the list, the search finds every integer X in that range. Each such pair is a "hit". The arithmetic is exact:

- `lloop1.c` uses 192/64-bit division by `divq`. It takes a `sqrtl` estimate and then corrects it with exact 128-bit squares. For large quotients it falls back to GMP.
- `lloop2.py` is a separate implementation with gmpy2 (`c_div`, `f_div`, `isqrt`).

Each hit is then tested: if X is odd and X ≥ X1, check whether F(X) (equivalently P_52(x) + 1) is a perfect square, using `gmpy2.is_square` on the exact integer.

**Result (k = 52).** Both programs tested all 4,260,785,879 values of ℓ, from ℓ = 65536 to ℓ = 558469726666752; the driver checks chunk coverage and the tested count. Both found exactly one hit:

ℓ = 68544474710016, X = 114175673753076.

This X is even, so it is not of the form 2x + 51 and corresponds to no x. The expected number of chance hits was about 0.5. So no x ≥ 2·10^13 makes P_52(x) + 1 a square.

Times on 8 threads: lloop1 took 17.9 s and lloop2 took 283.7 s.

## 6. Every 1 ≤ x ≤ 2·10^13 is excluded (exhaustive sieve)

**Lemma 4.** If P_52(x) + 1 = z², then for every prime p, the residue (P_52(x) + 1) mod p is 0 or a quadratic residue mod p. That residue depends only on x mod p. ∎

For each prime p, the allowed set A_p is the set of r mod p with P_52(r) + 1 equal to 0 or a square mod p. Only x with x mod p ∈ A_p for every sieving prime can be a solution. Primes p ≤ 52 are useless, because there P_52(x) ≡ 0 always. For larger p the allowed fraction is about 1/2; I chose the primes with the smallest allowed fraction. Two independent sieves were run over the whole range 1 ≤ x ≤ 2·10^13:

- **sieve1** (`code/sieve1.c`) uses 74 primes, taking A_p from a table of squares:
  - a wheel modulo 17137·26557: each allowed residue class r is enumerated by CRT, and x = r + M1·t;
  - 12 "dense" primes in (64, 2100], applied as 64-bit masks over t from precomputed word tables;
  - 60 "sparse" primes below 8000, checked bit by bit.
- **sieve2** (`code/sieve2.c`) uses 72 primes, disjoint from sieve1's, taking A_p from Euler's criterion and a sliding product:
  - no wheel; a plain segmented bitmap over x;
  - 12 dense primes in [8000, 16000), read as shifted words of a replicated bit array;
  - 60 sparse primes in [33000, 40000].

The full prime lists are in `logs/data/primes1_52.txt` and `logs/data/primes2_52.txt`.

Every survivor of either sieve would have been tested exactly with `gmpy2.is_square(P_52(x) + 1)`.

**Result (k = 52).** Both sieves leave **0 survivors** in 1 ≤ x ≤ 2·10^13.

- sieve1 examined all 4,710,897,008,775 x lying in allowed wheel classes. It took 154 s on 8 threads.
- sieve2 examined all 20,000,000,000,000 x. It took 938.5 s on 8 threads.

With these primes the expected number of chance survivors is about 1.5·10^-10 for sieve1 and 1.4·10^-9 for sieve2. These are the products of the allowed fractions, times 2·10^13.

## 7. Conclusion for (A) and (B)

Sections 5 and 6 together cover every x ≥ 1. The overlap at x = x1 is harmless. So (A) holds.

For (B): y(y+1)(y+2)(y+3) + 1 = (y² + 3y + 1)², so a solution of x(x+1)⋯(x+51) = y(y+1)(y+2)(y+3) would make P_52(x) + 1 a square. That is impossible by (A). Non-overlap is not even needed.

---

## 8. Controls that must pass

| Control | Outcome |
|---|---|
| k = 4: F = Q² identically (runge.py: F − Q² = 0, `logs/runge_py.log`), so every x works | sieve1 and sieve2 keep all 1,000,037 x in [1, 1,000,037]; all are exact squares. PASS |
| k = 6: x = 2 (P_6(2) + 1 = 71²) | sieve1 and sieve2 on [1, 10^9]: exactly one survivor, x = 2, confirmed square. PASS |
| Sieves against a direct evaluation (Python, gmpy2 Legendre symbol), same 7 primes in different roles | identical survivor sets on [1, 2·10^6] for k = 52 (204,303 survivors) and k = 6 (25,287), and on [999999999937, 1000001999999] for k = 52 (204,382). PASS |
| Brute-force exact test, x ≤ 10^6, for k = 4, 6, 8, 12, …, 52 | k = 4: all 10^6 are squares; k = 6: only x = 2; every k ≡ 0 mod 4 from 8 to 52: none. PASS (`logs/brute_1e6.log`) |
| ℓ-loop: three implementations against each other (lloop1 in C, lloop2 with gmpy2, and xloop, which loops over X instead of ℓ) on 6 synthetic windows, including 3-limb numbers and the real k = 52 N_lo | identical hit sets, 1,165 hits compared. PASS (`logs/crosscheck.log`) |
| ℓ-loop: planted hits at real k = 52 sizes: ℓ = ℓ_min (X ≈ 3.7·10^18), ℓ = last ℓ of the class (X ≈ X1), and 3 random ℓ; window placed so that ℓX² = N_lo, = N_hi or inside (must be found), or = N_lo − 1 or = N_hi + 1 (must not be found); ℓ-ranges starting at, ending at, and straddling the plant | 150/150 PASS for k = 52; all PASS for k = 44 and k = 48 (`logs/planted_*.log`) |
| Full reproduction of k = 44 (Torres), with his x1 = 5·10^11 and X1 = 10^12 + 43 | sieve1 and sieve2: 0 survivors. Restricted ℓ-loop (ℓ ≡ 16384 mod 2^15): 290,644 values, 0 hits, lloop1 = lloop2. Unrestricted ℓ-loop over ℓ = 1 … 9,523,819,743: 16 hits, none a square. **No solution.** |
| Full reproduction of k = 48 (Torres), with his x1 = 1.8·10^13 and X1 = 3.6·10^13 + 47 | sieve1 on [1, 1.8·10^13]: 0 survivors. Restricted ℓ-loop (ℓ ≡ 0 mod 2^24, since Q(X) ≡ 0 mod 2^24 on odd X, brute-forced in PARI): 3,912 values, 0 hits, lloop1 = lloop2. Unrestricted ℓ-loop over ℓ = 1 … 65,636,243,329: 8 hits, none a square. **No solution.** sieve2 was run only on its first chunk, 1 ≤ x ≤ 5.625·10^11, with 0 survivors. I stopped it there to save about 50 min, since it is a control case. |
| Published no-solution cases k = 32, 36, 40 (Martínez Llinares), plus k = 8, 12, …, 28 | full pipeline (both sieves, certified enclosure, both ℓ-loops) finds no solution for every k ≡ 0 mod 4 from 8 to 44. Table in Section 10 |

## 9. Controls that must fail (deliberately broken variants)

All variants are generated by `code/make_broken.py` and run by `code/controls.sh`. The log is `logs/controls.log`.

| Broken variant | Control that caught it |
|---|---|
| sieve1 with 0 not counted as allowed | k = 4 keeps only 660,003 of 1,000,037, and the survivor set differs from the direct evaluation: CAUGHT |
| sieve1 with an off-by-one in the dense-prime offset | k = 6 loses x = 2, and the survivor set differs from the direct evaluation: CAUGHT |
| sieve2 with a wrong mask on the last partial word | k = 4 gives 1,000,036 survivors instead of 1,000,037: CAUGHT |
| lloop1 using ⌊N_lo/ℓ⌋ instead of ⌈N_lo/ℓ⌉ | planted "ℓX² = N_lo − 1" cases are wrongly reported: 15 failures, CAUGHT |
| lloop1 skipping the last ℓ of its range | planted cases with the plant at the end of the range are missed: 15 failures, CAUGHT. The driver's coverage assertion (reported last ℓ and tested count) also catches it |
| False enclosure G4 with c1 in place of 2c1 (claims Y > Q + c/w + c1/w²) | Taylor-shift certificate refuses it (leading coefficient < 0), and PARI finds H < 0 at X1: CAUGHT |
| False enclosure G2 with c − 1 in place of c (claims L·X² > |c| + 1) | certificate refuses it, and PARI finds a real root in [X1, ∞): CAUGHT |
| False 2-adic claim (Q constant modulo 2^18 on odd X) | PARI image has 2 values: CAUGHT |

## 10. Comparison with published counts

Torres's write-up defines the same window, |c| < ℓX² < |c| + ε with ε = 2|c1|/X1², and loops over ℓ = 1 … ⌊(M+ε)/X1²⌋ + 1. My unrestricted loop uses the same range and the same X1.

| k | ℓ values tested: Torres | ℓ values tested: this review | window hits: Torres | window hits: this review |
|---|---|---|---|---|
| 44 | 9,523,819,743 | 9,523,819,743 | 16 | 16 (7 with X odd; none in the 2-adic class ℓ ≡ 16384 mod 2^15; none a square) |
| 48 | 65,636,243,329 | 65,636,243,329 | 8 | 8 (4 with X odd; none in the 2-adic class ℓ ≡ 0 mod 2^24; none a square) |

Torres's other quantities also match mine: M = |c| ≈ 9.52·10^33 (k = 44) and ≈ 8.51·10^37 (k = 48), D = 1, and a = 0, b = 1 for m even.

All runs of the full pipeline on k ≡ 0 mod 4:

| run | k | x1 | X1 | e | r0 | cert | s1_surv | s2_surv | l_tested | l_hits | L1==L2 | U_tested | U_hits all/odd/class | secs |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| k8 | 8 | 1000000 | 2000007 | 4 | 0 | True | 0 | 0 | empty | - | - | - | - | 3.8 |
| k12 | 12 | 1000000 | 2000011 | 6 | 32 | True | 0 | 0 | empty | - | - | - | - | 4.4 |
| k16 | 16 | 1000000 | 2000015 | 8 | 0 | True | 0 | 0 | empty | - | - | - | - | 4.0 |
| k20 | 20 | 1000000 | 2000019 | 8 | 128 | True | 0 | 0 | 0 | 0 | True | 1 | 0/0/0 | 3.9 |
| k24 | 24 | 1000000 | 2000023 | 12 | 0 | True | 0 | 0 | 0 | 0 | True | 883 | 0/0/0 | 4.2 |
| k28 | 28 | 1000000 | 2000027 | 11 | 1024 | True | 0 | 0 | 1288 | 0 | True | 2637274 | 1846/924/0 | 4.7 |
| k32 | 32 | 1000000 | 2000031 | 16 | 0 | True | 0 | 0 | 157824 | 170 | True | - | - | 4.1 |
| k36 | 36 | 10000000 | 20000035 | 12 | 2048 | True | 0 | 0 | 125815602 | 14863 | True | - | - | 50.1 |
| k40 | 40 | 100000000 | 200000039 | 20 | 0 | True | 0 | 0 | 30327118 | 426 | True | - | - | 23.0 |
| k44 | 44 | 500000000000 | 1000000000043 | 15 | 16384 | True | 0 | 0 | 290644 | 0 | True | 9523819743 | 16/7/0 | 328.8 |
| k48 | 48 | 18000000000000 | 36000000000047 | 24 | 0 | True | 0 | - | 3912 | 0 | True | 65636243329 | 8/4/0 | 1309.1 |
| k52 | 52 | 20000000000000 | 40000000000051 | 17 | 65536 | True | 0 | 0 | 4260785879 | 1 | True | - | - | 1394.4 |

Notes on the table:

- "empty" means the window is empty (N_hi < N_lo), so no X ≥ X1 is possible at all. A count of 0 in l_tested means ℓ_max < ℓ_min.
- For small k, I chose x1 small on purpose so that the windows are wide. The restricted hits for k = 32, 36 and 40 (170, 14,863 and 426) exercise the exact test; all are non-squares.
- U_hits is given as all / odd X / in the 2-adic class. No unrestricted hit ever lies in the 2-adic class, as Lemma 3 predicts for a non-solution. Every hit in every run was tested exactly and none is a square.

An observation beyond the published method: the analogue of Lemma 3 holds for k = 44 and k = 48 as well. Q(X) mod 2^e is constant on odd X with e = 15 (k = 44), e ≥ 36 (k = 48) and e = 17 (k = 52). Combined with 2^m | Y, it cuts the ℓ-loop by a factor of 2^min(e, m). That is what makes k = 52 cheap here.

## 11. Times and resources

All runs were on the compute server under `nice -n 19`.

- **Development and controls:** at most 2 threads, pinned to cores 0–1, shared with other jobs.
- **k = 52 full run:** 8 threads pinned to cores 0–7, started at 2027-01-01 05:39:16 UTC, once the cores it was given were free.
  - Cost estimated on small cases before launch: about 40 min on 8 threads, below the 6 h limit.
  - Measured: 1394 s (23 min) wall in total. sieve1 took 154 s, sieve2 938.5 s, lloop1 17.9 s and lloop2 283.7 s.
- **Memory:** a few MB per process, under 16 GB in total.
- **Disk:** a few MB.

## 12. Files

- `code/`: every program and script used.
  - `runge.py`, `certify.py`: Runge data, positivity certificates, the 2-adic lemma, the window constants.
  - `runge_check.gp`: independent PARI check, including the must-fail claims.
  - `keep.c`, `select_primes.py`: choice of sieving primes.
  - `sieve1.c`, `sieve2.c`: the two sieves.
  - `lloop1.c`, `lloop2.py`, `xloop.py`: ℓ-loops and the X-loop.
  - `exact_check.py`, `brute.py`, `direct_check.py`: exact tests.
  - `crosscheck.py`, `planted.py`, `controls.sh`, `make_broken.py`, `broken_cert.py`, `enclosure_sample.py`: controls.
  - `driver.py`, `small_k.sh`, `run_k52.sh`, `run_k48.sh`: run management.
  - `collect.py`: result table.
- `logs/`: outputs.
  - `data/params_*.json`: constants and certificates for k = 44, 48, 52. The other k have theirs in `runs/k*/params.json`.
  - `data/keep_*.txt`: allowed-residue counts per prime.
  - `data/primes{1,2}_*.txt`: the sieving primes of each sieve.
  - `runs/k*/`: per-run `driver.log`, `params.json`, `summary.json`, chunk outputs, hits, survivors, and `U1_exact.txt` (exact test of every unrestricted hit).
  - `runs/k48/partial_sieve2/`: the single sieve2 chunk run for k = 48.
  - Top-level logs: `controls.log`, `crosscheck.log`, `planted_{44,48,52}.log`, `brute_1e6.log`, `runge_check_gp_{44,48,52}.log` and `runge_check_gp.log`, `enclosure_sample.log`, `broken_cert.log`, `run_k44.log`, `run_k48.log`, `run_k52.log`, `small_k.log`.

## 13. Remaining caveats

- The proof is computer-assisted. Its correctness rests on: exact big-integer arithmetic (Python integers, GMP, PARI), two independently written sieves with disjoint primes, two ℓ-loop implementations, and the controls above.
- I found no step that depends on floating point. `sqrtl` is used only as a starting estimate, which is then corrected by exact integer comparisons.
- I did not examine the authors' own code or method, as instructed, so this report says nothing about their implementation, only about the truth of the claims.

OVERALL: NO REFUTATION FOUND
