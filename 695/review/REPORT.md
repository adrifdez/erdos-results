# Referee report: Erdős problem 695, claim M₂₃ = 2957807053316399

Referee: an AI (Claude, Anthropic), working alone, 2027-01-01. No human has reviewed this report.

Inputs read: only `review/claims.md` and `review/data/*`. I did not open any other file of the problem folder, nor anyone else's code. All code below was written from scratch for this review. External sources: none (no web access was used); the only outside software is PARI/GP 2.15.4 and the primesieve 12 library, used as independent checkers.

## Verdicts

| Claim | Verdict |
|---|---|
| (a) part 1: 2957807053316399 is prime and H = 23, witness chain valid | **Confirmed** |
| (a) part 2: no prime p < 2957807053316399 has H(p) ≥ 23 (minimality) | **Confirmed** by my own exhaustive search; no refutation |
| (b) per-level counts, j = 1..23 | **All 23 numbers identical** to mine, and the Y_j column is correct |

## 1. The witness

Script `code/witness.gp`, output `logs/witness.log` (PARI/GP 2.15.4, 0.25 s).

- The chain has 23 elements and is strictly increasing.
- Every element passes `isprime(x)` and also `isprime(x, 2)` (APRCL primality proof). For n < 2⁶⁴, PARI's `isprime` is itself a proof (BPSW, with no counterexample below 2⁶⁴).
- c_i divides c_{i+1} − 1 for every i. The quotients (c_{i+1} − 1)/c_i are 2, 2, 8, 2, 2, 2, 2, 2, 144, 4, 2, 8, 2, 84, 24, 6, 6, 24, 4, 2, 2, 2.
- B − 1 = 2 · 1478903526658199, with both factors prime.
- H was computed from scratch by memoized recursion with `factor`, so it does not depend on the given chain: H(2957807053316399) = **23**. The memoized factor tree of B contains 24 odd primes. The H values of the 23 chain elements are exactly 1, 2, …, 23. Descending the factor tree gives back the same chain.

So a chain of length 23 ends at B = 2957807053316399, and M₂₃ ≤ B.

## 2. Method and proof that the search misses nothing

### 2.1 Definitions and lemmas

For a target height h (here h = 23) and a bound B, let Y_j = ⌊B / 2^{h−j}⌋ for j = 1..h, and let

S_j = { p prime : p ≤ Y_j and H(p) ≥ j }.

**Lemma 0 (chains and H).** A chain of length h ends at p if and only if H(p) ≥ h.
*Proof.* If p_1 < … < p_h = p is a chain, then p_{i} | p_{i+1} − 1, so H(p_{i+1}) ≥ 1 + H(p_i). Since H(p_1) ≥ 1, induction gives H(p) ≥ h. Conversely, start at p and repeatedly step to a prime q | (current − 1) with H(q) = H(current) − 1. This ends at 2, the only prime with H = 1, after H(p) − 1 steps. Reversed, it is a chain of length H(p) ending at p. Dropping its first H(p) − h elements leaves a chain of length h. ∎

So M_h = min{p : H(p) ≥ h}. Also, M_h ≤ B if and only if S_h ≠ ∅, and the primes p < B with H(p) ≥ h are exactly S_h ∖ {B}.

**Lemma 1.** Y_{j−1} = ⌊Y_j / 2⌋. (This is ⌊⌊x/a⌋/b⌋ = ⌊x/(ab)⌋ for positive integers.)

**Lemma 2 (descent).** Let j ≥ 3 and p ∈ S_j. Then there is a q ∈ S_{j−1} with p ≡ 1 (mod 2q).
*Proof.* H(p) ≥ 3 > H(2), so p is odd. By the definition of H there is a prime q | p − 1 with H(q) = H(p) − 1 ≥ j − 1 ≥ 2, so q ≠ 2. Then p − 1 is even and divisible by the odd prime q, so 2q | p − 1. Hence q ≤ (p − 1)/2 < Y_j/2, and since q is an integer, q ≤ ⌊Y_j/2⌋ = Y_{j−1}. So q ∈ S_{j−1}. ∎

**Lemma 3 (ascent).** If q ∈ S_{j−1}, p is prime, p ≤ Y_j and q | p − 1, then p ∈ S_j. (H(p) ≥ 1 + H(q).) ∎

**Corollary.** For j ≥ 3, S_j = { p prime ≤ Y_j : p ≡ 1 (mod 2q) for some q ∈ S_{j−1} }.

### 2.2 The program (`code/chains.cpp`)

Usage: `chains h B jd`. It computes S_1..S_jd and their sizes with an exact "height sieve". It then computes S_{jd+1}, …, S_h level by level from the Corollary. The main run used h = 23, B = 2957807053316399, jd = 9. A second full run used jd = 8.

**Stage 1: height sieve (exact H for every prime p ≤ L = Y_jd).**

1. *Initial block, n < W0 = 6291456.* A smallest-prime-factor table gives the full factorization of p − 1, and H(p) = 1 + max H(q) follows by recursion in increasing order.
2. *Segments* [lo, lo + 786432), processed in batches [A, A₂) with A₂ ≤ 2A. The segments of a batch run in parallel.
   - Primality: Eratosthenes with every prime r such that r² < hi. This is exact.
   - Factoring p − 1 for every prime p in the segment: first remove the power of 2 (H(2) = 1 is always a candidate for the max). Then, for every odd prime r with r² < hi, visit every p ≡ 1 (mod 2r) in the segment, divide r out completely, and record H(r).
   - After this, the cofactor c contains only prime factors r with r² ≥ hi > p − 1. Two such factors would give c > p − 1 ≥ c, so c is 1 or a prime.
   - Moreover c ≤ (p − 1)/2 < hi/2 ≤ A₂/2 ≤ A. So c lies in an earlier batch or in the initial block, and its H is already final. It is read from a table.
   - The program **aborts if the table has no height for c**. This never happened in any run, and it would also catch a non-prime cofactor.
3. *Table.* It stores 4 bits per integer coprime to 6, up to L/2, at index n/3. That is 15.0 GB for the main run.
   - Heights are capped at 15. By induction min(15, ·) commutes with the recursion: min(15, 1 + max min(15, H(q))) = min(15, H(p)). So every test "H ≥ j" with j ≤ jd ≤ 14 is exact. The program refuses jd > 14.
   - Segment boundaries are multiples of 12, so parallel segments write disjoint bytes. They only read entries below A, which are never written in the current batch.
4. *Counts.* N_j = #{p ≤ Y_j : H(p) ≥ j} for j ≤ jd, and the list S_jd, come straight from the definition.

**Stage 2: levels j > jd.** Given the computed list S′_{j−1}:

- For every q in it and every k with 1 ≤ k ≤ ⌊(Y_j − 1)/(2q)⌋, the program forms c = 1 + 2kq. This covers every c ≤ Y_j with c ≡ 1 (mod 2q) and c > 1.
- The range (0, Y_j] is split into disjoint parts (e_t, e_{t+1}]. In each part the k-range is (⌊(e_t − 1)/2q⌋, ⌊(e_{t+1} − 1)/2q⌋]. The program checks that every output lies inside its part.
- A candidate is discarded only if some prime r < c divides it. This happens in two places:
  - trial division by 2..37 inside `is_prime`;
  - for long k-ranges, a sieve on k with the 563 odd primes r ≤ 4093 that marks exactly the k ≡ −(2q)⁻¹ (mod r), which are the k with r | c. It is applied only where c > 4093 ≥ r, and r = q is skipped.
- Every other candidate is tested with strong Miller–Rabin, and the survivors are sorted and deduplicated.

**Claim.** If S′_{j−1} ⊇ S_{j−1}, then S′_j ⊇ S_j.
*Proof.* Take p ∈ S_j. By Lemma 2 there is a q ∈ S_{j−1} ⊆ S′_{j−1} with p = 1 + 2kq, 1 ≤ k ≤ ⌊(Y_j − 1)/(2q)⌋, so p is enumerated. A prime is never discarded: trial division and the k-sieve need a prime factor r < p, and strong MR never rejects a prime. ∎

Stage 1 is exact (S′_jd = S_jd), so by induction S′_j ⊇ S_j for every j. **In particular the minimality conclusion does not depend on the Miller–Rabin bases**: a wrong MR answer could only add elements. With the deterministic bases below, S′_j = S_j exactly, which is what makes the counts in (b) comparable.

**Miller–Rabin bases and validity range.** The bases are the first k primes, with k chosen from n:

| Range of n | Bases |
|---|---|
| n < 2047 | 2 |
| n < 1373653 | 2, 3 |
| n < 25326001 | 2, 3, 5 |
| n < 3215031751 | 2, 3, 5, 7 |
| n < 2152302898747 | 2, 3, 5, 7, 11 |
| n < 3474749660383 | 2, …, 13 |
| n < 341550071728321 | 2, …, 17 |
| n < 3825123056546413051 | 2, …, 23 |
| otherwise | 2, …, 37 |

These are the thresholds ψ_k, the least strong pseudoprimes to the first k prime bases (Pomerance–Selfridge–Wagstaff 1980; Jaeschke 1993; Jiang–Deng 2014; Sorenson–Webster 2017 for ψ₁₂ = 318665857834031151167461 > 2⁶⁴). The program aborts if n ≥ 2⁶². Every number tested here is ≤ 2957807053316399 < ψ₉, so the table applies throughout (at most 9 bases).

Self-test (`chains --self-test 100000000`, `logs/selftest.log`):

- `is_prime` agrees with Eratosthenes for every n ≤ 10⁸ (5761455 primes, 0 mismatches).
- It rejects all eight listed ψ_k, and it accepts 2⁶¹ − 1 and B.
- `code/psi_check.gp` (`logs/psi_check.log`) confirms with PARI that each listed ψ_k is composite and a strong pseudoprime to the first k prime bases. So these are exactly the inputs where using one base fewer would fail, and my program tests them with the extra bases.

**Conclusion of the method.** The run returned S′₂₃ = {2957807053316399}. So S₂₃ ⊆ {B}, and no prime p < B has H(p) ≥ 23. Together with §1, M₂₃ = 2957807053316399.

## 3. Main runs (server, 8 threads, nice 19)

| Run | Stage 1 | Levels > jd | Wall | Peak RSS | Result |
|---|---|---|---|---|---|
| jd = 9 (`logs/main_jd9.log`) | height sieve to Y₉ = 180530215656, 173.9 s | level 10: 5.49·10⁹ candidates, 113.9 s; level 11: 53.7 s; level 12: 22.4 s; levels 13–23: < 13 s | **377 s** | 24.3 GB | S₂₃ = {2957807053316399} |
| jd = 8 (`logs/main_jd8.log`) | height sieve to Y₈ = 90265107828, 104.3 s | level 9 by the sparse method: 9.69·10⁹ candidates, 336.8 s; level 10: 202.9 s (the server was busier) | **794 s** | 26.0 GB | S₂₃ = {2957807053316399} |

The two runs compute level 9 by two different code paths, the exact height sieve and the candidate enumeration. They give the same N₉ = 730834237, the same counts at all 23 levels, and byte-identical dumps of S₁₅ … S₂₃.

S₂₂ (5 elements) = {866284735109723, 1105912866097913, 1232142444795359, 1412864401131341, 1478903526658199}. Its least element is the published M₂₂. At level 23 the only candidates are the five numbers 2q + 1 (every q ∈ S₂₂ exceeds B/4, so k = 1 is the only multiplier), and only 2·1478903526658199 + 1 = B is prime.

## 4. Comparison with claim (b)

All 23 lines of `data/claimed_counts_H23.txt` agree with my runs, number by number. The check is `code/compare_b.py`, with output in `logs/compare_b_jd9.log` and `logs/compare_b_jd8.log`: 0 differences in both.

| j | Y_j | claimed | mine |
|---|---|---|---|
| 1 | 705196154 | 36508111 | 36508111 |
| 2 | 1410392309 | 70478517 | 70478517 |
| 3 | 2820784619 | 136225999 | 136225999 |
| 4 | 5641569239 | 263602805 | 263602805 |
| 5 | 11283138478 | 509164388 | 509164388 |
| 6 | 22566276957 | 901678876 | 901678876 |
| 7 | 45132553914 | 1176725830 | 1176725830 |
| 8 | 90265107828 | 1071222335 | 1071222335 |
| 9 | 180530215656 | 730834237 | 730834237 |
| 10 | 361060431313 | 399049705 | 399049705 |
| 11 | 722120862626 | 183173364 | 183173364 |
| 12 | 1444241725252 | 73201702 | 73201702 |
| 13 | 2888483450504 | 25979143 | 25979143 |
| 14 | 5776966901008 | 8164644 | 8164644 |
| 15 | 11553933802017 | 2237949 | 2237949 |
| 16 | 23107867604034 | 527603 | 527603 |
| 17 | 46215735208068 | 109291 | 109291 |
| 18 | 92431470416137 | 20296 | 20296 |
| 19 | 184862940832274 | 3466 | 3466 |
| 20 | 369725881664549 | 530 | 530 |
| 21 | 739451763329099 | 52 | 52 |
| 22 | 1478903526658199 | 5 | 5 |
| 23 | 2957807053316399 | 1 | 1 |

The Y_j column of the claim equals ⌊B/2^{23−j}⌋ for every j. No differences.

## 5. Controls

All times are wall clock on the shared server at nice 19, with 7–8 threads unless noted.

### 5.1 Independent checks by other software

- **PARI brute force** (`code/brute.gp`, `logs/brute.log`, 12.5 s). It computes H for every prime ≤ 10⁸ with PARI's `factor`. It gives the least prime with H ≥ h for h = 1..14: 2, 3, 7, 23, 47, 283, 719, 1439, 2879, 34549, 138197, 1266767, 14619833, 36449279. These equal the published M₂ … M₁₄.
- **PARI recomputation of the upper levels at full scale** (`code/uplevels.gp`, `code/uplevels13.gp`).
  - Starting from my S₁₃ (25979143 elements), gp enumerates every candidate 1 + 2kq ≤ Y_j and tests it with PARI `isprime`, independently of my enumeration and my MR code. The results for levels 14 … 23 are **identical sets** to my program's (`logs/uplevels_from_S13.log`, 130 s).
  - The same from S₁₅ of the other run, for levels 16 … 23 (`logs/uplevels_from_S15.log`, 8 s).
  - gp's final S₂₃ = [2957807053316399].
- **primesieve** (`code/pi_check.cpp`, `logs/pi_check.log`): π(Y₁) = 36508111 = N₁, π(Y₂) = 70478518 = N₂ + 1 (p = 2), and π(Y₃) = 136226005 = N₃ + 6. The primes with H ≤ 2 are 2 and the primes p with p − 1 a power of 2: 3, 5, 17, 257, 65537.

### 5.2 Against the brute force, small (h, B) cases

I used 16 cases with B ≤ 10⁸: (14, 10⁸), (13, M₁₃), (13, M₁₃ − 1), (12, 54321987), (10, 99999999), (9, 2879), (9, 2878), (8, 10⁶), (6, 777777), (3, 1000), (2, 100), (11, 66666667), (14, M₁₄), (14, M₁₄ − 1), (12, M₁₂), (12, M₁₂ − 1).

Each was run with jd ∈ {2, 3, ⌊(h+2)/2⌋, min(h, 14)}. jd = 2 makes every level ≥ 3 go through Stage 2, including the k-sieve; jd = h makes everything go through Stage 1. Each jd was run with two segment settings: the production one, and a tiny one (seg = 12288, W0 = 24576) that forces many batches.

**126 runs; all 126 equal the brute force** at every level count and in the full list S_h (`logs/cases_b0.log`, checked by `code/compare_cases.py`). Each run takes < 1 s.

### 5.3 Published M₂ … M₂₂

For each h, the program ran with B = M_h. The check is S_h = {M_h} exactly, which proves both H(M_h) ≥ h and that no smaller prime has H ≥ h. For h ≤ 9 it used jd ∈ {2, h}; for 10 ≤ h ≤ 20, jd ∈ {2, 8, 9}; for h = 21, 22, jd = 9.

**51 runs, 51 PASS** (`logs/published_b0.log`), including h = 22, M₂₂ = 866284735109723, in 319 s. The h = 20 runs took 32 / 9 / 6 s for jd = 2 / 8 / 9, and h = 21 took 39 s.

### 5.4 Published counts, H = 21, B = 65000000000000

With jd = 7, 8 and 9, all 15 counts for j = 7..21 are equal to `data/published_counts_H21_B65000000000000.txt`. S₂₁ = {64750853277599} = {M₂₁}. Times: 66 / 49 / 37 s (`logs/h21_jd_789.log`).

### 5.5 Deliberately broken variants

Each variant is the same source compiled with `-DBREAK=n` (`code/run_broken.sh`). Each was put through the 126 brute-force runs, the published-value runs for h ≤ 20, and the H = 21 counts.

| Variant | What is broken | Brute-force runs (126) | Published M_h runs, h ≤ 20 (49) | H = 21 counts | Time |
|---|---|---|---|---|---|
| b1 | Stage 2 skips k = 1, so c = 2q + 1 is never tried | **88 mismatch** | **38 FAIL** (h = 3..20) | **differ** (from j = 9 on; S₂₁ = ∅) | 150 s |
| b2 | Stage 1 ignores the large cofactor of p − 1 | **38 mismatch** | 49 pass | **differ** (from j = 3 on) | 107 s |
| b3 | Stage 2 drops c = e_{t+1}, the top of each part (so p = Y_j is lost) | **52 mismatch** | **40 FAIL** (h = 3..20) | equal | 184 s |
| b4 | Stage 1 segments use p < Y_j instead of p ≤ Y_j | **15 mismatch** | 49 pass | equal | 181 s |
| b5 | k-sieve uses +(2q)⁻¹ instead of −(2q)⁻¹ (removes primes, keeps composites) | **52 mismatch** | **16 FAIL** (h = 15..20) | **differ** (S₁₉ = S₂₀ = S₂₁ = ∅) | 71 s |
| b6 | Miller–Rabin with the single base 2 | **50 mismatch** (extra elements) | 49 pass | **differ** (e.g. N₉ = 52086199 instead of 52086158) | 159 s |

Every variant fails the brute-force comparison. Five of the six also fail at least one of the published-value families.

- b2 and b4 break only the segmented part of Stage 1, so they go unnoticed on B = M_h whenever the relevant levels fall in the exact initial block (n < 6291456). The small-segment brute-force runs catch them.
- b3 and b4 leave the H = 21 counts unchanged because 65000000000000 and its halvings are not of the affected form. This shows why several control families are needed.
- b6 behaves as §2.2 predicts: a weak primality test adds false elements to the S_j (counts too large) but never removes a true one, so every S_h = {M_h} check still passes.

Logs: `logs/cases_b*.log`, `logs/published_b*.log`, `logs/h21_b*.log`, and the summary in `logs/broken_summary_table.log` (from `code/summarize_broken.py`).

## 6. Flaws and remarks

I found no error in claims (a) or (b). Small remarks, none of which affects the verdict:

1. claims.md quotes OEIS A082449 and an erdosproblemaday.com submission (qpz92x) for M₂₂. I did not consult either. Both are unnecessary: the witness is checked directly (§1), and my own search reproduces M₂₂ (§5.3).
2. claims.md states "A chain of length h ends at p iff H(p) ≥ h" without proof. It is true (Lemma 0).
3. The N₁ count includes the prime 2 (H(2) = 1). This is consistent with the definitions.
4. Limits of my own checking:
   - Levels 4 … 13 at full scale were recomputed only by my own program. Two internal code paths agree at level 9 (jd = 8 vs jd = 9), and the numbers agree with claim (b), but no second program recomputed those levels from scratch at this size.
   - The PARI recheck of levels 14 … 23 starts from my S₁₃, so it checks the propagation, not the completeness of S₁₃.
   - The completeness of the lower levels rests on the proofs in §2 and on the controls in §5.2–5.4, which exercise the same code at smaller sizes.
5. Cosmetic issues in my scripts:
   - `run_published.sh` formats times with `printf %.1f` under a comma-decimal locale, so the times in `published_b*.log` are truncated to whole seconds and followed by "invalid number" warnings. The PASS/FAIL verdicts are not affected.
   - My first brute-force attempt had a gp allocation bug (`Vecsmall(n)` instead of `vectorsmall(n)`). It failed loudly and was fixed before any comparison.

OVERALL: NO REFUTATION FOUND
