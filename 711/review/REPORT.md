# Referee report: Erdős problem 711, claims M(29) = 70 and M(30) = 70

Date: 2026-12-30. Referee: an AI model (Claude, Anthropic), working alone, without reading any code, data or notes of the authors of the claims. No human has reviewed this report.

Inputs read: `problems/711/review/claims.md`, `problems/711/SPEC.md`, `problems/711/novelty_pre.md`. Nothing else in `problems/711/` and nothing on the compute machine outside the referee's own folder was read.

Files written (all in this folder): `crt711.c` (main program), `brute711.c` (independent brute force), `check711.py` (exact checker from the definition), `analyze.py`, `compare_lists.py`, `cmp_brute29.py`, the drivers `small_sweep.sh`, `controls.txt`, `main_jobs.sh`, `phase2.sh`, `phase2b.txt`, `phase3.sh`, `cmp_small.sh`, `cmp_mid.sh`, `broken.sh`, `brute29*.sh` and `brute29_lane*.txt`, and the data in `data/` (deficient lists, logs, analyses). The last four lines of `phase2.txt` failed (xargs removed their quotes) and were run again with `phase3.sh`; nothing else was lost.

## 1. Definitions checked

From the Formal Conjectures text quoted in `novelty_pre.md`: `HasDivisibleDistinctTuple n m L` asks for an injective `a : Fin n → ℕ` with `m < a i < m + L` and `(i+1) ∣ a i`. So the interval is open, the representatives are distinct, the moduli are 1..n, and every representative is a positive integer (a_i > m ≥ 0).

- (m, m+L) contains exactly the L − 1 integers m+1, …, m+L−1 = W_{L−1}(m+1). So f(n, m) ≤ L iff W_{L−1}(m+1) is good.
- Goodness is monotone in t: W_t(a) ⊂ W_{t+1}(a), and an SDR in the smaller window is one in the larger. Hence f(n, m) = 2 + max{t : W_t(m+1) deficient} (with W_0 empty, deficient for n ≥ 1), and M(n) = 2 + max{t : some W_t(a), a ≥ 1, deficient}. This is the relation used in the claims. Correct.
- Hence M(n) = 70 iff some W_68(a) is deficient and no W_69(a) is deficient (by monotonicity no longer window is then deficient either).
- Period: the edge k — (a+j) depends only on a mod k, hence the whole bipartite graph (positions written as offsets j = x − a) depends only on a mod Λ(n). Every a ≥ 1 is congruent to some a ∈ [0, Λ), and every residue has positive representatives a = r + Λ ≥ 1, i.e. m = a − 1 ≥ 0. So a sweep of [0, Λ) is exactly the set of all windows that occur. Positivity is never an issue: the representatives of a window with a ≥ 1 are positive, and the residue 0 stands for the start a = Λ.
- Λ(29) = Λ(30) = 2^4·3^3·5^2·7·11·13·17·19·23·29 = 2 329 089 562 800. Checked.
- Reflection: x ↦ −x maps W_t(a) onto W_t(1 − t − a) and preserves k | x and distinctness, so W_t(a) is deficient iff W_t(1 − t − a) is (mod Λ). Correct. The referee did not use it to save work; it was used only as a check on the output.
- Growth in n: a Hall violator for n is a violator for n+1, so every window deficient for n = 29 is deficient for n = 30. Claim 3 says that the converse also holds at t = 68.

No flaw found in the definitions or in the relation M(n) = (largest deficient t) + 2.

## 2. Method of the referee's program (`crt711.c`)

Notation: window positions j ∈ {0, …, t−1}; modulus k is adjacent to j iff k | a + j. The window is good iff the bipartite graph has a matching that covers all moduli (Hall).

### 2.1 Splitting the period by the Chinese remainder theorem

Let P be the set of primes p with n/2 < p ≤ n (for n = 29, 30: P = {17, 19, 23, 29}), and B = {1, …, n} \ P, Λ' = lcm(B).

**Lemma 1.** Λ = Λ'·∏_{p∈P} p, and a ↦ (a mod Λ', ((−a) mod p)_{p∈P}) is a bijection [0, Λ) → [0, Λ') × ∏ Z_p. In offset coordinates the neighbours of k ∈ B depend only on a mod Λ', and the neighbours of p ∈ P are N_p(o) = {j < t : j ≡ o (mod p)} with o = (−a) mod p.

*Proof.* Since 2p > n, p divides no k ≤ n other than p, so p ∤ Λ', and p² ∤ Λ. The factors are pairwise coprime and their product is Λ; CRT gives the bijection. k | Λ' gives a ≡ a' (mod k). For p, p | a + j iff j ≡ −a (mod p). ∎

For n = 29, 30: Λ' = 2^4·3^3·5^2·7·11·13 = 10 810 800 and 17·19·23·29 = 215 441. The program loops over all a' ∈ [0, Λ') and, for each, decides exactly how many of the 215 441 offset tuples give a deficient window, and prints each deficient one as the start a reconstructed by CRT.

### 2.2 Exact tests used inside the loop

Let H be a bipartite graph (a set A of moduli and the positions) with a matching M covering A. F = positions not used by M. R = the smallest set of positions that contains F and contains every matched position y whose modulus M⁻¹(y) has a neighbour in R (computed by a fixpoint).

**Lemma 2.** R is exactly the set of positions y from which there is an M-alternating path y = y_0, M⁻¹(y_0), y_1, M⁻¹(y_1), …, y_r with distinct positions, y_{i+1} a neighbour of M⁻¹(y_i), and y_r ∈ F.

*Proof.* (⊆) By induction on the fixpoint stage. Elements of stage 0 are free. If y enters at stage i+1, its modulus has a neighbour y' of stage ≤ i, and y' ≠ y because y was not in R yet. By induction y' has such a path, and it uses only positions of stage ≤ i, so it avoids y. Prepending y gives a path with distinct positions. (⊇) By induction on the length of the path: y_1 ∈ R, so y_0 enters R. ∎

**Lemma 3 (adding one modulus).** For a new modulus v with neighbour set N(v), the graph H + v has a matching covering A ∪ {v} iff N(v) ∩ R ≠ ∅. The answer does not depend on which covering matching M of H is used.

*Proof.* By Berge's theorem, M (of size |A|) is not maximum in H + v iff there is an M-augmenting path. Such a path joins an uncovered modulus, which can only be v, to a free position. Its first position y_0 ∈ N(v) then has an alternating path to a free position, so y_0 ∈ R by Lemma 2. Conversely, y_0 ∈ N(v) ∩ R and the path of Lemma 2 give an augmenting path. The left-hand side does not mention M, so neither does the answer. ∎

**Lemma 4 (monotonicity).** If a set of moduli has no covering matching, no superset has one (a Hall violator stays a violator). So when the base moduli, or the base moduli plus some primes of P, cannot be covered, every completion of the offsets is deficient, and the program counts all of them.

**Lemma 5 (last two primes).** Let H, M, F, R be as above, and u, v two new moduli with neighbour sets N_u, N_v.
(a) If N_u ∩ R = ∅ or N_v ∩ R = ∅, then H + u + v is deficient (Lemmas 3 and 4).
(b) If both meet R and |(N_u ∪ N_v) ∩ F| ≥ 2, then H + u + v has a covering matching.
(c) Otherwise the program decides exactly: it augments u (Lemma 3), recomputes R for the new matching, and tests N_v ∩ R (Lemma 3 again).

*Proof of (b).* If N_u ∩ F and N_v ∩ F are both nonempty, they are not the same single position (their union has at least 2 elements), so one can pick distinct free x ∈ N_u, y ∈ N_v and put u on x and v on y. If N_v ∩ F = ∅, then |N_u ∩ F| ≥ 2. Augment v along a path from Lemma 2: it changes the matching only on its own positions and uses exactly one free position z, so N_u ∩ (F \ {z}) is still nonempty and u is placed there. The case N_u ∩ F = ∅ is symmetric. ∎

### 2.3 The algorithm and why it is complete

For each a' ∈ [0, Λ'): build the neighbour masks of B (128-bit masks), then cover B with Kuhn's algorithm. If this fails, all 215 441 tuples are deficient (Lemma 4). Otherwise, for each offset of 17 add 17 (directly on a free position if N_17 has one, else by an augmenting path, else count all completions as deficient: Lemmas 3, 4). Then do the same for 19. Then classify all 23 × 29 pairs (o_23, o_29) with Lemma 5. In this way every tuple, hence by Lemma 1 every a ∈ [0, Λ), is decided by an exact argument. No filter is used that could miss a deficient window: case (b) of Lemma 5 is the only shortcut, and it is a proof of goodness. For general n the same code enumerates all primes of P except the last two and treats the last two with Lemma 5 (one prime: Lemma 3; none: plain matching). The option `-f r` keeps only the r largest primes of P as free and moves the others into B, which gives a different decomposition of the same sweep.

Further lemma used as a check:

**Lemma 6 (subwindows).** W_{t+1}(a) ⊇ W_t(a) ∪ W_t(a+1) as sets of integers, so if W_{t+1}(a) is deficient then W_t(a) and W_t(a+1) are both deficient. Hence {deficient starts at t+1} ⊆ D_t ∩ (D_t − 1), where D_t is the set of deficient starts at length t.

## 3. Controls

All runs on the compute machine with `taskset -c 0-7 nice -n 10`, at most 6 processes at a time. Times are single-thread seconds of the program.

### 3.1 Brute force for small n

- `brute711.c`: a separate plain program. For each a in the full period it builds the neighbour lists directly (j ≡ −a mod k) and runs Kuhn's algorithm on all moduli 1..n. It shares no code with `crt711.c`. (The first version tested k | a+j for every j; the second, faster version computes the first multiple directly; both were used.)
- `small_sweep.sh`: for every n = 1, …, 16 and every t = 1, …, M(n)+1: count of `brute711` = count of `crt711`. **273 of 273 comparisons agree, 0 mismatches.**
- `check711.py brute` (plain Python, from the definition) for n = 2…10 at t = 2n−3, …, 2n: deficient counts at t = 2n−3 are 2 (n = 2, t = 1), 1, 1, 3, 2, 10, 15, 35, 28 for n = 2…10, and 0 at t = 2n−2, 2n−1, 2n. This agrees with the published `n_argmax` values 2, 1, 1, 3, 2, 10, 15, 35, 28 and with M(n) = 2n − 1, and with the C programs.
- Phase 2 (see 3.4): brute force against `crt711` with every decomposition `-f 0…3` for n = 17 (t = 26…35) and n = 18 (t = 27…36), with `-f 0…4` for n = 19 at t = 36…39, and full-period brute force for n = 19, t = 37 and 38; n = 20, t = 41; n = 21, t = 40; n = 22, t = 46.

### 3.2 Published table, n = 13…28 (full period, `crt711`)

| n | free primes | t = M−2 | deficient (published) | deficient (referee) | secs | t = M−1 | referee | secs |
|---|---|---|---|---|---|---|---|---|
| 13 | 7,11,13 | 23 | 2312 | 2312 | 0.005 | 24 | 0 (small sweep) | — |
| 14 | 11,13 | 25 | 2000 | 2000 | 0.006 | 26 | 0 (small sweep) | — |
| 15 | 11,13 | 27 | 1716 | 1716 | 0.004 | 28 | 0 (small sweep) | — |
| 16 | 11,13 | 29 | 3021 | 3021 | 0.02 | 30 | 0 (small sweep) | — |
| 17 | 11,13,17 | 32 | 32 | 32 | 0.09 | 33 | 0 | 0.09 |
| 18 | 11,13,17 | 33 | 40 252 | 40 252 | 0.19 | 34 | 0 | 0.07 |
| 19 | 11,13,17,19 | 38 | 264 | 264 | 1.3 | 39 | 0 | 1.5 |
| 20 | 11,13,17,19 | 41 | 286 | 286 | 1.1 | 42 | 0 | 1.4 |
| 21 | 11,13,17,19 | 41 | 286 | 286 | 1.3 | 42 | 0 | 1.1 |
| 22 | 13,17,19 | 47 | 624 | 624 | 0.8 | 48 | 0 | 0.7 |
| 23 | 13,17,19,23 | 50 | 1664 | 1664 | 16.8 | 51 | 0 | 15.5 |
| 24 | 13,17,19,23 | 50 | 11 596 | 11 596 | 19.5 | 51 | 0 | 18.1 |
| 25 | 13,17,19,23 | 56 | 2652 | 2652 | 59.8 | 57 | 0 | 53.6 |
| 26 | 17,19,23 | 59 | 19 380 | 19 380 | 52.3 | 60 | 0 | 46.0 |
| 27 | 17,19,23 | 62 | 1292 | 1292 | 129.3 | 63 | 0 | 112.6 |
| 28 | 17,19,23 | 65 | 41 344 | 41 344 | 106.0 | 66 | 0 | 94.5 |

All 16 counts agree, and all t = M−1 counts are 0. The cases n = 19, 20, 21, 23, 24, 25 use the same code path as n = 29, 30 (four free primes: two enumerated, two handled by Lemma 5).

Finer controls (`analyze.py`, from the printed lists):

- n = 27, t = 62: 1292 distinct starts, first 4 686 508, last 80 308 746 631, 8 ranges 161, 162, 162, 161, 161, 162, 162, 161, closed under the reflection, all 1292 have the obstacle {21, …, 27}; the Python checker confirms all 1292 deficient (independent matching, minimal obstacle {21, …, 27} in every case); 260 windows W_63(a) and W_63(a−1) checked good with an explicit SDR. W_62(37 550 594 908) is in the list. All as published.
- n = 28, t = 65: 41 344 distinct starts, first 421 829, 8 ranges 5168 each, reflection-closed, obstacle {22, 24, 25, 26, 27, 28} for 29 716 and {22, 23, 24, 25, 26, 28} for 11 628 (no window has both). Python check of every 4th window: 10 336 confirmed deficient, 0 not; 2068 windows of length 66 good. W_65(421 829) is in the list. All as published.

### 3.3 Must-succeed and must-fail

- f(29, 21 348 171 602) = 70: the Python checker finds W_68(21 348 171 603) deficient, with obstacle {23, 24, 25, 26, 27, 29} on the 5 positions with offsets 18, 21, 22, 45, 47, and W_69(21 348 171 602), W_69(21 348 171 603) good with explicit SDRs. The start 21 348 171 603 is in the referee's n = 29, t = 68 list.
- Checker self-test (`check711.py selftest`): rejects a non-system with a wrong divisibility, with a repeated element and with an element outside the window; rejects a non-obstacle ({23, 24, 25, 26, 28} at a = 3 298 730, and the true obstacle placed in a window of length 69); accepts the true obstacle. All as expected.
- Broken variants of `crt711` (phase 2, 3.4): `-b 1` skips the exact check of Lemma 5(c) (treats those pairs as good); `-b 2` replaces R by F (forgets augmenting paths).

### 3.4 Phase 2 results

- Brute force (`brute711`, full period) against `crt711`: n = 19, t = 37: 572 = 572; n = 19, t = 38: 264 = 264, and the two lists of 264 starts are identical; n = 20, t = 41: 286 = 286; n = 21, t = 40: 572 = 572; n = 22, t = 46: 1248 = 1248.
- n = 17, t = 26…35 and n = 18, t = 27…36: brute force against `crt711 -f 0`, `-f 1`, `-f 2`, `-f 3` (no free prime up to three free primes, so every branch of the program, including Lemma 5 and the enumerated levels, is used): 80 comparisons, 0 mismatches. The counts range from 1 211 598 (n = 17, t = 26) down to 0.
- n = 19, t = 36…39 with `-f 0…4`: all five decompositions agree (892, 572, 264, 0).
- Broken variants against the correct counts:

| control | correct | `-b 1` (skip Lemma 5(c)) | `-b 2` (R replaced by F) |
|---|---|---|---|
| n = 13, t = 23 | 2312 | 2310 | 118 405 |
| n = 17, t = 32 | 32 | 0 | 3 133 882 |
| n = 18, t = 33 | 40 252 | 40 040 | 3 406 285 |
| n = 19, t = 38 | 264 | 0 | 55 159 631 |
| n = 22, t = 47 | 624 | 442 | 17 627 959 |
| n = 23, t = 50 | 1664 | 0 | 638 707 138 |
| n = 24, t = 50 | 11 596 | 3588 | 867 799 223 |
| n = 25, t = 56 | 2652 | 0 | 1 830 474 712 |
| n = 27, t = 62 | 1292 | 1292 | 2 876 775 770 |
| n = 28, t = 65 | 41 344 | 41 344 | 2 086 181 906 |
| n = 28, t = 66 | 0 | 0 | 1 657 943 210 |

Both broken variants change control counts (`-b 1` in 8 of 11 controls, `-b 2` in all 11), so the controls do detect a wrong decision rule. `-b 1` can only lose windows decided in case (c), so in the three controls where it changes nothing (n = 27, t = 62; n = 28, t = 65; n = 28, t = 66, where the count is 0) every deficient window was found by Lemma 4 or Lemma 5(a).

## 4. The claims

### 4.1 Main sweeps (decomposition with free primes 17, 19, 23, 29)

Each sweep: 48 chunks of 225 225 values of a', contiguous, covering [0, 10 810 800) exactly (checked from the logs), so all of [0, Λ) by Lemma 1.

| n | t | deficient starts in [0, Λ) | base graph deficient | CPU seconds |
|---|---|---|---|---|
| 29 | 68 | 127 908 | 0 | 4348 |
| 29 | 69 | **0** | 0 | 3920 |
| 30 | 68 | 127 908 | 0 | 4879 |
| 30 | 69 | **0** | 0 | 4509 |

### 4.2 Claim 1 (n = 29, t = 68)

From the 127 908 printed starts (all distinct):

- count 127 908: **agrees**;
- first 3 298 730, last 2 329 086 264 003: **agree**; 1 − 68 − 3 298 730 ≡ 2 329 086 264 003 (mod Λ);
- 8 ranges of 291 136 195 350: 15 988, 15 989, 15 989, 15 988, 15 988, 15 989, 15 989, 15 988: **agree**;
- closed under a ↦ 1 − 68 − a (mod Λ): **yes**;
- obstacles: {23, 24, 25, 26, 27, 29} has its multiples in exactly 5 positions for 99 484 windows, {23, 25, 26, 27, 28, 29} for 28 424, and no window has both (position counts (S1, S2): (5, 6) 28 424, (5, 7) 28 424, (5, 8) 42 636, (8, 5) 28 424): **agrees**;
- independent Python check of all 127 908 windows from the definition: all deficient, and the minimal obstacle it extracts is one of the two sets above in every case (99 484 and 28 424);
- 63 954 windows W_69(a) and W_69(a − 1), for every 4th deficient a, good with an explicit SDR verified in Python.

### 4.3 Claim 2 (n = 29, t = 69)

The sweep gives 0 deficient starts. Independent confirmation through Lemma 6: the 127 908 deficient starts at t = 68 contain no two consecutive residues (smallest gap 2 701 350, wrap-around included), so D_69 ⊆ D_68 ∩ (D_68 − 1) = ∅. **Agrees.**

### 4.4 Claim 3 (n = 30)

The n = 30, t = 68 list is the same set as the n = 29 list (127 908 = 127 908, set difference empty both ways). It has the same first and last start, 8-range counts, reflection closure and obstacle split. The Python check confirms all 127 908 deficient for n = 30, and 63 954 windows of length 69 are good for n = 30. The n = 30, t = 69 sweep gives 0, and Lemma 6 again gives D_69 = ∅ from the t = 68 list. **Agrees.**

### 4.5 Claim 4

Since D_68 ≠ ∅ and D_69 = ∅ for n = 29 and n = 30, M(29) = M(30) = 68 + 2 = 70. **Agrees.**

### 4.6 Second decomposition

The two t = 68 sweeps were repeated with `-f 3`: 17 moves into the base (Λ' = 183 783 600, 48 contiguous chunks of 3 828 825 covering it exactly), free primes 19, 23, 29 (one enumerated, two by Lemma 5). The loop runs over different residues, and the enumerated levels and the pair step use different primes. Result: 127 908 for n = 29 and 127 908 for n = 30, the same set as the main sweeps (empty set difference both ways). CPU 4530 s and 5227 s.

### 4.7 Brute force at n = 29 and 30 on sample ranges

`brute711` (no CRT, no shortcut: Kuhn's algorithm on all n moduli for every single window) was run on 16 ranges of 3·10⁸ consecutive starts, 4.8·10⁹ windows in all (0.2 % of the period). The ranges were [0, 3·10⁸), [Λ − 3·10⁸, Λ), [21.2·10⁹, 21.5·10⁹) (around the published witness), and starts 123 456 789 012, 555 555 555 555, 10¹², 1 777 777 777 777. For each range the set of deficient starts found by brute force is identical to the part of the `crt711` list in that range:

| n | t | ranges | deficient found by brute force | expected from `crt711` | identical |
|---|---|---|---|---|---|
| 29 | 68 | 7 | 17, 18, 16, 18, 17, 17, 18 | the same | yes, all 7 |
| 29 | 69 | 4 | 0, 0, 0, 0 | 0 | yes |
| 30 | 68 | 3 | 17, 18, 17 | the same | yes |
| 30 | 69 | 2 | 0, 0 | 0 | yes |

## 5. Times and budget

Single-thread CPU seconds on the compute machine (cores 0–7, nice 10, at most 6 processes at once):

| work | CPU s |
|---|---|
| published controls n = 13…28 (28 runs) | 734 |
| main sweeps n = 29, 30 at t = 68, 69 (4 × 48 chunks) | 17 656 |
| second decomposition, t = 68 (2 × 48 chunks) | 9757 |
| broken variants (33 runs) | 873 |
| `crt711` runs in the n = 17, 18, 19 comparisons | 435 |
| brute force n ≤ 22 (small sweep, 5 full periods n = 19…22, 20 runs n = 17, 18) | about 2000 (not timed one by one) |
| brute force n = 29, 30 on 16 ranges of 3·10⁸ starts | about 5900 (about 1.2 µs per window) |
| **total** | **about 37 000 (≈ 10.3 CPU-hours)** |

Wall time: about 2 h 15 min. The Python checks (all 127 908 windows for n = 29 and for n = 30, plus 2 × 63 954 windows of length 69) took 2 × 74 s on one core of the coordinating machine.

Speed of `crt711` at n = 29, 30: about 81–93 s for 225 225 values of a', i.e. about 4000–4900 CPU s for a full period of 2.33·10¹² windows (about 2 ns per window). For n = 28 the full period takes about 100 s.

## 6. Possible weak points examined

- Open interval versus window length: handled as in Formal Conjectures (L − 1 integers); M = largest deficient t + 2. Correct.
- Distinctness and positivity: built into the matching and the period argument (1).
- Period and CRT split: Lemma 1. The four free primes really are free for n = 29 and 30 (2p > 30 for p ≥ 17). Modulus 30 = 2·3·5 belongs to B and divides Λ'.
- The claim at t = 69 rests on a complete sweep. The referee's sweep is exact by Lemmas 1–5, was validated on every published control for n ≤ 28 and by brute force, and is confirmed for t = 69 by Lemma 6 from the t = 68 list.
- What the referee did not do: an independent proof that does not use any computer program, and a brute-force sweep of the full period at n = 29 (too costly). The two programs (`crt711.c` and `brute711.c`) are by the same referee; `brute711.c` and `check711.py` share no code with `crt711.c`.

## 7. Verdict

Every claim was reproduced by an independently written exact program and cross-checked:

1. n = 29, t = 68: 127 908 deficient starts. The first, the last, the 8 range counts, the reflection symmetry and the obstacle split (99 484 / 28 424, 6 moduli in 5 positions) all agree. Two decompositions give the same set, brute force agrees on 7 sample ranges, and Python confirms every one of the 127 908 windows.
2. n = 29, t = 69: 0 deficient starts (full sweep). Lemma 6 gives the same from the t = 68 list, and brute force finds none on 4 ranges.
3. n = 30: the same 127 908 starts at t = 68 (two decompositions; Python confirms all of them) and 0 at t = 69.
4. Hence M(29) = M(30) = 70.

The method was validated on all published controls for n ≤ 28 (16 counts at t = M − 2, 16 zeros at t = M − 1, and the finer controls for n = 27 and 28), on brute force for n ≤ 22, and by two broken variants that change the control counts.

VERDICT: NO REFUTATION FOUND
