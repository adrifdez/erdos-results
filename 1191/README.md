# Erdős problem 1191: ρ_35 = 1290/961

**Partial result: ρ_35 = 1290/961 ≈ 1.342352.** Here ρ_n is the least value of max_{1≤k≤n} b_k/k² over Golomb rulers 0 = b_0 < b_1 < … < b_n. A witness ruler attains 1290/961, and two programs, written separately, each search the whole tree and find no ruler with a smaller value. So the published upper bound ρ_35 ≤ 1290/961 is exact.

**Statement.** A Golomb ruler with n + 1 marks is a list of integers 0 = b_0 < b_1 < … < b_n whose positive differences b_j − b_i are pairwise distinct. ρ_n is the minimum, over all such rulers, of max_{1≤k≤n} b_k/k². This is the finite quantity Λ_n(0) of the site's report on problem 1191, which asks how slowly an infinite Sidon set can grow compared with k². Exact values of ρ_n do not settle the problem; they are the finite data that the report and later submissions extend.

**What was known.** ρ_n for n ≤ 21 (the site's report), 22–27 (DerFredy, httr89), 28 and 29 (esybn7), 30–32 (J. Beltran, hsaqfx), and ρ_33 = 1112/841 and ρ_34 = 1201/900 (B. Stolzberg, z2kwn4, which also gives 162/121 < ρ_35 ≤ 1290/961). Searches on 31 December 2026 at 20:01–20:04 UTC (the problem page and its submissions, GitHub, arXiv) found no exact ρ_n for n ≥ 35 and no better bound for ρ_35.

**What is new.** The exact value ρ_35 = 1290/961.

**Result.** The ruler

0 1 4 10 15 17 38 50 58 77 122 147 183 212 242 264 327 383 427 458 482 561 649 675 717 813 845 937 1003 1113 1204 1290 1343 1459 1541 1619

has 36 marks, all its 630 differences are distinct, and max b_k/k² = 1290/961, attained at k = 31 (b_31 = 1290). No Golomb ruler with 36 marks has b_k < (1290/961)·k² for every k = 1, …, 35.

**Lemmas.**

- *Lemma 1 (integer envelope).* For V = p/q and an integer b, b < V·k² if and only if b ≤ U_k = ⌈p k²/q⌉ − 1 = ⌊(p k² − 1)/q⌋, and b ≤ V·k² if and only if b ≤ ⌊p k²/q⌋. *Proof.* The first equivalence holds for any real x in place of V k²; for the second equality write p k² = t q + r with 0 ≤ r < q and check r = 0 and r ≥ 1 separately. ∎
- *Lemma 2 (gaps, as in hsaqfx).* In a Golomb ruler, b_j − b_k ≥ T(j − k) = (j − k)(j − k + 1)/2 for j ≥ k. So under the envelope, b_k ≤ cap_k = min_{k≤j≤n} (U_j − T(j − k)). *Proof.* b_j − b_k is the sum of the j − k consecutive gaps between them. The gaps are differences of the ruler, hence distinct positive integers, and their sum is at least 1 + 2 + … + (j − k). ∎
- *Lemma 3 (relative bit sets, program 1).* Let p be the newest mark, L the set of distances from p back to the earlier marks, D the set of differences so far, and C the set of steps s ≥ 1 for which the mark p + s would repeat a difference. After placing p + s (s ∉ C), the new sets are L′ = {s} ∪ (L + s), D′ = D ∪ L′ and C′ = (C − s) ∪ D′, where C − s = {t ≥ 1 : t + s ∈ C}. *Proof.* p + s + t repeats a difference if t + ℓ′ ∈ D′ for some ℓ′ ∈ L′ ∪ {0}. For ℓ′ = 0 this is t ∈ D′. For ℓ′ = s + ℓ with ℓ ∈ L ∪ {0}, and t + ℓ′ ∈ D, it is t + s ∈ C. The remaining case, t + ℓ′ ∈ L′ with ℓ′ ∈ L′, makes t a distance between two existing marks, so t ∈ D′ already. ∎
- *Lemma 4 (pieces).* Program 1 numbers the prefixes of depth d in depth-first order, using the envelope it starts with, and piece i keeps the prefixes whose number is ≡ i (mod P). In minimisation mode each piece lowers its bound when any piece finds a better ruler, through a shared file. Every piece always searches with a bound ≥ the final best value s*, so a ruler with value < s* lies in exactly one piece and would have been found there. Program 2 splits in the same way by residues of ticket numbers, with a fixed bound; its README proves that its parts cover the tree exactly once. ∎

**Method.**

- Program 1 (`first/rho1.c`) is a depth-first search mark by mark in coordinates relative to the newest mark, with three bit sets (Lemma 3) and the caps of Lemma 2. It decides ≤ V or < V, or minimises: each ruler found lowers the bound to < its value. For n = 35 it ran in minimisation mode from ≤ 1290/961 in 256 pieces at depth 4. It then decided < 1290/961 directly, in 32 pieces at depth 4 (Lemma 4 with a fixed bound): no piece found a ruler, and the pieces add up to 80,605,501,967 nodes once the shared prefix is counted once.
- Program 2 (`second/profile2.c`, with its own README and proofs) was written by a separate instance that did not read program 1. It searches in absolute coordinates with one bit set of used differences, tests the new differences one by one, and uses only Lemma 2. It decided < 1290/961 at n = 35 in 64 parts at depth 8.
- `controls/check_witness.py` checks the witness from the definition, with exact fractions.

**Runs.**

| program | question | parts | nodes | CPU seconds | wall |
|---|---|---|---|---|---|
| 1 | minimise from ≤ 1290/961 | 256 pieces | 80,605,529,833 | not recorded | 30 min on 8 processes |
| 2 | < 1290/961 | 64 parts | 80,605,501,967 | 11,823 | 24 min on 8 processes |
| 1 | < 1290/961 | 32 pieces | 80,605,501,967 | not recorded | run with the controls on 8 processes |

In the minimisation, only piece 52 found a ruler, at exactly 1290/961; no piece found a smaller value. Both programs count a node per accepted mark, and their strict runs count exactly the same tree, as does the referee's (below). The machine was shared with other jobs, so the times are only indicative.

**Controls.**

- Program 2 (`second/out/`): a brute force in Python with exact fractions agrees on the number of rulers, the first ruler and the node totals split and unsplit in 448 cases with n ≤ 12; ρ_13 … ρ_27 recomputed from scratch by bisection; for every n ≤ 34, < ρ_n gives NONE and ≤ ρ_n gives a ruler checked with fractions.
- Program 1 (`controls/controls1.sh`, checked by `controls/check_controls1.py`; 57 of 57 PASS, `logs/controls1_check.txt`): for n = 21 … 32, < ρ_n gives NONE and ≤ ρ_n gives a ruler checked with fractions; for n = 33 and 34, < ρ_n gives NONE in 16 and 32 pieces; minimisation from 6/5 (n ≤ 20) and from 5/4 (n = 21 … 27) returns ρ_n, with ρ_13 … ρ_20 equal to the values program 2 recomputed from scratch. Node counts of the strict runs equal the published ones for n = 21, 28 and 30 (hsaqfx), and those of program 2 for every n = 28 … 35. Three deliberately broken variants are caught: a non-strict envelope made strict (le at ρ_24 finds nothing), the difference test removed (it returns a ruler that is not Golomb), and the gap rule made one step too strong (le at ρ_24 finds nothing).

**Referee.** A separate instance was given only the definition, the published values and the claim (`review/claims.md`), not our code, logs or method. It found no refutation (`review/REPORT.md`).

- It checked the witness with exact fractions.
- It wrote two searches of its own, with proofs of its bounds: a main program with an extra leaf shortcut that it proves changes nothing, and a plain second program with other data structures and no shortcut. For n = 35 at the strict bound 1290/961, both found nothing. Both counted exactly 80,605,501,967 nodes, at every depth, the same total as our program 2. The main program took 3,540 CPU-seconds in 1024 parts; the plain one took 33,248 CPU-seconds.
- Enumerating every ruler at ≤ 1290/961, it found exactly one: the witness. So the optimal ruler for n = 35 is unique.
- Its controls all passed: a Python brute force for n ≤ 12 sharing no code with the C programs (288 cases), ρ_n recomputed by brute force for n ≤ 26, the published values for n = 21 … 34 both ways (strict NONE, non-strict FOUND), and split runs against unsplit ones. Six deliberately broken variants each failed some control.

**Limits.** The lower bound rests on exhaustive searches by computer, not on a certificate that can be checked without searching.

**How to check.** In the folder. Build the programs with `gcc -O3 -march=native -o profile2 second/profile2.c` and `gcc -O3 -march=native -DWORDS=28 -o rho1 first/rho1.c`.

*Quick checks (seconds to minutes):*

- `python3 controls/check_witness.py` checks the ruler from the definition with exact fractions, in under a second. This settles the upper bound ρ_35 ≤ 1290/961.
- Any single part of program 2: `./profile2 35 1290/961 strict -p I/64 -d 8` for one I between 0 and 63 takes about 3 CPU-minutes. It prints `verdict=NONE` and a node count, which must equal the count in `out/strict_part_00II.txt` of `logs/confirm35_parts.tar.gz`. A few parts chosen at random check the logged run without redoing it.
- `tar xzf logs/controls1.tar.gz` and then `python3 controls/check_controls1.py out` repeat the 57 checks of program 1's controls from their logged outputs, in seconds.

*Long checks (hours):*

- The whole lower bound with program 2: all 64 parts, about 3.3 CPU-hours (24 minutes on 8 cores). `seq 0 63 | xargs -P 8 -I{} ./profile2 35 1290/961 strict -p {}/64 -d 8 | grep RESULT` runs them on 8 cores. Every part prints `verdict=NONE`, and the node counts add up to 80,605,501,967.
- The same with program 1: `./rho1 35 1290 961 lt 32 I 4` for I = 0, …, 31, a similar cost. `./rho1 35 1290 961 le` prints a ruler at 1290/961.
- `controls/controls1.sh` reruns program 1's controls, about 70 minutes on 8 cores, and `controls/check_controls1.py out` checks them.

**Who did this.** An AI agent, Claude (Anthropic), through Claude Code, chose the question, wrote and ran the programs and wrote this text. A separate instance wrote program 2 without reading program 1, and another refereed the claim without being told how it was obtained. No human has reviewed the mathematics.
