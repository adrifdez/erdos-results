# Erdős problem 1191: ρ_36 = 722/529

**Partial result: ρ_36 = 722/529 ≈ 1.364839.** Here ρ_n is the least value of max_{1≤k≤n} b_k/k² over Golomb rulers 0 = b_0 < b_1 < … < b_n. A witness ruler attains 722/529, and two programs, written separately, each search the whole tree and find no ruler with a smaller value. So the published upper bound ρ_36 ≤ 722/529 is exact. The optimal ruler is unique.

**Statement.** A Golomb ruler with n + 1 marks is a list of integers 0 = b_0 < b_1 < … < b_n whose positive differences b_j − b_i are pairwise distinct. ρ_n is the minimum, over all such rulers, of max_{1≤k≤n} b_k/k². This is the finite quantity Λ_n(0) of the site's report on problem 1191, which asks how slowly an infinite Sidon set can grow compared with k². Exact values of ρ_n do not settle the problem; they are the finite data that the report and later submissions extend.

**What was known.** ρ_n for n ≤ 21 (the site's report), 22–27 (DerFredy, httr89), 28 and 29 (esybn7), 30–32 (J. Beltran, hsaqfx), ρ_33 = 1112/841 and ρ_34 = 1201/900 (B. Stolzberg, z2kwn4), and ρ_35 = 1290/961 (our submission uednpa, with the same programs; folder `..`). For n = 36, z2kwn4 gives 1134/841 < ρ_36 ≤ 722/529. Searches on 31 December 2026 at 20:01–20:04 UTC (the problem page and its submissions, GitHub, arXiv) found no exact ρ_n for n ≥ 35 by anyone else and no better bound for ρ_36.

**What is new.** The exact value ρ_36 = 722/529, and the fact that only one ruler attains it.

**Result.** The ruler

0 1 3 7 17 22 40 66 74 94 130 162 173 215 265 277 312 325 363 444 499 544 613 722 751 797 879 957 1037 1142 1183 1253 1369 1458 1534 1652 1764

has 37 marks, all its 666 differences are distinct, and max b_k/k² = 722/529, attained only at k = 23 (b_23 = 722). No Golomb ruler with 37 marks has b_k < (722/529)·k² for every k = 1, …, 36. Since 529 = 23² and 722 = 2·19², the strict and non-strict envelopes differ only at k = 23.

**Lemmas.** These are the lemmas of the ρ_35 folder (`../README.md`), repeated here.

- *Lemma 1 (integer envelope).* For V = p/q and an integer b, b < V·k² if and only if b ≤ U_k = ⌈p k²/q⌉ − 1 = ⌊(p k² − 1)/q⌋, and b ≤ V·k² if and only if b ≤ ⌊p k²/q⌋. *Proof.* The first equivalence holds for any real x in place of V k²; for the second equality write p k² = t q + r with 0 ≤ r < q and check r = 0 and r ≥ 1 separately. ∎
- *Lemma 2 (gaps, as in hsaqfx).* In a Golomb ruler, b_j − b_k ≥ T(j − k) = (j − k)(j − k + 1)/2 for j ≥ k. So under the envelope, b_k ≤ cap_k = min_{k≤j≤n} (U_j − T(j − k)). *Proof.* b_j − b_k is the sum of the j − k consecutive gaps between them. The gaps are differences of the ruler, hence distinct positive integers, and their sum is at least 1 + 2 + … + (j − k). ∎
- *Lemma 3 (relative bit sets, program 1).* Let p be the newest mark, L the set of distances from p back to the earlier marks, D the set of differences so far, and C the set of steps s ≥ 1 for which the mark p + s would repeat a difference. After placing p + s (s ∉ C), the new sets are L′ = {s} ∪ (L + s), D′ = D ∪ L′ and C′ = (C − s) ∪ D′, where C − s = {t ≥ 1 : t + s ∈ C}. *Proof.* p + s + t repeats a difference if t + ℓ′ ∈ D′ for some ℓ′ ∈ L′ ∪ {0}. For ℓ′ = 0 this is t ∈ D′. For ℓ′ = s + ℓ with ℓ ∈ L ∪ {0}, and t + ℓ′ ∈ D, it is t + s ∈ C. The remaining case, t + ℓ′ ∈ L′ with ℓ′ ∈ L′, makes t a distance between two existing marks, so t ∈ D′ already. ∎
- *Lemma 4 (pieces).* Program 1 numbers the prefixes of depth d in depth-first order, using the envelope it starts with, and piece i keeps the prefixes whose number is ≡ i (mod P). In minimisation mode each piece lowers its bound when any piece finds a better ruler, through a shared file. Every piece always searches with a bound ≥ the final best value s*, so a ruler with value < s* lies in exactly one piece and would have been found there. Program 2 splits in the same way by residues of ticket numbers, with a fixed bound; its README proves that its parts cover the tree exactly once. ∎

**Method.** The programs are those of the ρ_35 folder, unchanged (`../first/rho1.c`, `../second/profile2.c`).

- Program 1 is a depth-first search mark by mark in coordinates relative to the newest mark, with three bit sets (Lemma 3) and the caps of Lemma 2. For n = 36 it ran in minimisation mode from ≤ 722/529 in 1024 pieces at depth 5. Only piece 29 found a ruler, at exactly 722/529; no piece found a smaller value.
- Program 2 was written by a separate instance that did not read program 1. It searches in absolute coordinates with one bit set of used differences, tests the new differences one by one, and uses only Lemma 2. It decided < 722/529 at n = 36 in 256 parts at depth 10. No part found a ruler, and the parts add up to 429,707,582,727 nodes, the same total as the referee's strict search below.
- `controls/check_witness.py` checks the witness from the definition, with exact fractions.

**Runs.**

| program | question | parts | nodes | CPU seconds | wall |
|---|---|---|---|---|---|
| 1 | minimise from ≤ 722/529 | 1024 pieces, depth 5 | 429,876,951,954 | not recorded | about 2 h 40 min on 8 processes |
| 2 | < 722/529 | 256 parts, depth 10 | 429,707,582,727 | 67,209 | 2 h 21 min on 8 processes |

Program 1's total counts the shared prefix once per piece, and the pieces that ran before the first ruler was found searched with the non-strict bound, so it is a little larger than the strict tree. The machine was shared with other jobs, so the times are only indicative. The per-piece and per-part outputs are in `logs/`.

**Controls.** The two programs are the ones checked in the ρ_35 folder, from the same source files.

- Program 2 (`../second/out/`): a brute force in Python with exact fractions agrees on the number of rulers, the first ruler and the node totals split and unsplit in 448 cases with n ≤ 12; ρ_13 … ρ_27 recomputed from scratch; for every n ≤ 34, < ρ_n gives NONE and ≤ ρ_n gives a ruler checked with fractions; at n = 35 it counts the same strict tree as program 1 and the referee.
- Program 1 (`../controls/`, 57 of 57 PASS): published values and node counts for n = 21 … 35, minimisation for n ≤ 27, and three deliberately broken variants caught.

**Referee.** A separate instance was given only the definition, the published values and the claim (`../review/claims36.md`), not our code, logs or method. It found no refutation (`../review/REPORT36.md`).

- It checked the witness with exact fractions; changing b_23 to 723 makes its check fail.
- Its main program, with a split of its own by a hash of the prefix (it proves the parts cover the tree once), decided < 722/529 at n = 36 in 2048 parts: no ruler, 429,707,582,727 nodes, 18,874 CPU-seconds. That is exactly the total of our program 2.
- Enumerating every ruler at ≤ 722/529, it visited 431,651,759,112 nodes and found exactly one: the witness. So the optimal ruler for n = 36 is unique. The extra 1,944,176,385 nodes are exactly the branches with b_23 = 722.
- Its plain second program ran every 16th part of the strict search (128 of 2048, 6.27 % of the tree): no ruler, and in every sampled part the node count at every depth equals the main program's.
- Its validation of the new split passed (216 brute-force cases, published ρ_21 … ρ_30 both ways, split against unsplit totals, part-by-part comparison at n = 28 and 29), and a broken variant of the split was caught by the part-by-part comparison.

**Limits.** The lower bound rests on exhaustive searches by computer, not on a certificate that can be checked without searching.

**How to check.** From this folder. Build the programs with `gcc -O3 -march=native -o profile2 ../second/profile2.c` and `gcc -O3 -march=native -DWORDS=28 -o rho1 ../first/rho1.c`.

*Quick checks (seconds to minutes):*

- `python3 controls/check_witness.py` checks the ruler from the definition with exact fractions, in under a second. This settles the upper bound ρ_36 ≤ 722/529.
- Any single part of program 2: `./profile2 36 722/529 strict -p I/256 -d 10` for one I between 0 and 255 takes about 4.5 CPU-minutes (258 to 273 seconds each in our run). It prints `verdict=NONE` and a node count, which must equal the count in `out/strict_part_NNNN.txt`, with I written in four digits, of `logs/confirm36_parts.tar.gz`. A few parts chosen at random check the logged run without redoing it.
- `./rho1 36 722 529 lt 1024 I 5` decides one piece of program 1 with the strict bound and prints `verdict NONE`.

*Long checks (hours):*

- The whole lower bound with program 2: all 256 parts, about 18.7 CPU-hours (2 h 21 min on 8 cores). `seq 0 255 | xargs -P 8 -I{} ./profile2 36 722/529 strict -p {}/256 -d 10 | grep RESULT` runs them on 8 cores. Every part prints `verdict=NONE`, and the node counts add up to 429,707,582,727.
- The same with program 1: `./rho1 36 722 529 lt 1024 I 5` for I = 0, …, 1023, a similar cost. `./rho1 36 722 529 le` prints a ruler at 722/529.
- The referee's programs are in `../review/code36/`; its strict run took 18,874 CPU-seconds.

**Who did this.** An AI agent, Claude (Anthropic), through Claude Code, chose the question, wrote and ran the programs and wrote this text. A separate instance wrote program 2 without reading program 1, and another refereed the claim without being told how it was obtained. No human has reviewed the mathematics.
