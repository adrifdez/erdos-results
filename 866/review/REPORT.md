# Referee report on `review/claims.md` (problem 866)

Written by an AI referee (Claude; model version left out of this copy) on 2026-12-28. No human has checked this report.

## Verdicts

| Claim | Verdict |
|---|---|
| 1, table | Confirmed. All 115 entries were recomputed with a different method, with no differences |
| 2, reduction | Confirmed by hand proof |
| 3, search | Confirmed for the program's own limits, k ≥ 5 and N ≤ 31. The claim does not state those limits |
| 4, certificates | Confirmed. No false statement was accepted. One coding bug was found in `check.py`; it does not change any verdict |

I could not refute any of the four claims. I did not verify the project's own long chains: I generated and checked chains only up to N = 13 (k = 6), N = 14 (k = 7) and N = 17 (k = 10). No chain for N = 23 was seen or run by me.

## Defects, most serious first

1. **`certify/check_all.sh` exits 0 when the checker rejects.** The last command of the inner shell is `tail`, so the exit status of `check.py` is lost. With five false bounds, all five final lines said `"accepted": false` and the script still returned 0. Whoever relies on it must read the lines, or the script must be fixed.
2. **`certify/compare.sh` reports success with nothing to compare.** With a tables folder that does not exist it printed `compared 1 differences 0` for each k and returned 0.
3. **`certify/chain.py` can print a false equality.** After an UNSAT answer it records budget + 1 as exact without testing whether budget + 1 is enough. This is wrong whenever g_k(N) = g_k(N−1) − 1. For k = 5 it prints `g_5(15) = 5`, `g_5(16) = 5` and `g_5(17) = 5`; the published table and, for N = 15 and 16, my program give 4. The recorded number is still a valid lower bound on the omissions, so the lemmas stay sound. No row for k = 6 to 10 decreases for N ≤ 23, so the table is not affected. If a row decreases at some larger N, the chain can no longer prove the exact value. Repair: after UNSAT, try the same N again with a larger budget until the answer is SAT.
4. **`certify/check.py` silently drops clauses.** In `imply`, the test `True in conclusions` compares with `==`, and in Python `1 == True`. Variable 1 means "1 is removed", so the clauses "count(1, a) implies 1 is removed" are never written. This contradicts the intended encoding, and I found it because 16 of 1792 assignments behaved differently from the specification.
   - It cannot cause a false acceptance: over 450 formulas (N ≤ 25, budget ≤ 17), no clause appears that the repaired version lacks.
   - It cannot cause a false rejection either. In a satisfying assignment where count(1, 1) is true and 1 is kept, removing 1 as well satisfies the full formula, because the tuple clauses are monotone.
   - Repair: `any(p is False for p in premises) or any(c is True for c in conclusions)`. The repaired copy gave 0 disagreements and the same results in all 112 trials. The repair changes the formulas and therefore the printed `cnf_sha256` values.
5. **The search trusts its table file when it resumes.** Sizes read from the file are used for pruning and are not checked. A line cut in the middle was merged with the next one, the resume read a wrong witness for N = 12, returned 0 and wrote a duplicate line. I did not obtain a wrong value of g this way.
6. **`verify/witnesses.py` accepts an empty file** (`failures 0`, exit 0) and does not check that every N is present.

Defects 1 and 2 are in scripts that claims.md does not name; they appeared in `certify/` during the review. `chain.py` was also edited during the review. My chains come from the earlier version; by reading, the new version adds only a file lock and still has defect 3.

## Claim 1: values

Program: `own/hitting.cpp`. It lists every k-tuple of distinct integers with all pair sums in {1, …, 2N} directly from the definition, keeps the sets of sums, and looks for the smallest set of removed numbers that hits all of them. It branches on a configuration that is still present and prunes with disjoint configurations. It uses no increasing order, no forbidden mask, no SAT solver and no counters.

- **Entries confirmed:** g_6, g_7, g_8, g_9 and g_10 for every N from 1 to 23 (115 entries). **Entries that differ:** none.
- **Upper bounds:** all 115 were obtained in `plain` mode, which uses neither claim 2 nor any lemma. For g_6(22) and g_6(23) the run started at the budget to be refuted (13 and 14); refuting it also refutes smaller ones.
- **Second mode:** g_6(21) and the upper bound g_6(23) ≤ 9 were also refuted again with the window bound of claim 2. The g_6(22) run in that mode only found a set.
- **Lower bounds:** one witness per entry, all 115 rechecked by `own` code in Python (`attacks/naive_witness.py`). The witness for g_6(23) comes from a run restricted to sets containing all odd numbers; it omits 2 6 8 10 12 14 16 18 22 24 26 28 32 34 38.
- **Controls against published values:** the same program reproduces the published g_3 (N ≤ 14), g_4 (N ≤ 12) and g_5 (N ≤ 16).

Raw output is in `data/`.

## Definition

- The convention agrees with van Doorn, arXiv:2605.00040: distinct integers, not necessarily in A, at most one of them non-positive. The paper puts no condition on coinciding sums.
- When N + t > 2N the condition is vacuous. The paper uses the same reading: g_3(1) = 2, and g_4(2) = 3 is called vacuous there.
- The paper asks for the smallest integer, not the smallest t ≥ 0. For k ≥ 3 this makes no difference, because the odd numbers contain no configuration, so g_k(N) ≥ 1.
- The g_6 row agrees with the published table for all N ≤ 18.

## Claim 2: reduction

- **Formula for g.** A set of size M_k(N) avoids configurations and every larger set contains one, so the least t is M_k(N) + 1 − N, which is at least 1 for k ≥ 3.
- **Windows.** Subtracting 2s from A and s from each b_i maps configurations to configurations, so A ∩ {2s+1, …, 2s+2n}, shifted, is a configuration-free subset of {1, …, 2n}.
- **Step.** Taking s = 0 and n = N − 1 leaves two numbers, which gives M_k(N) ≤ M_k(N−1) + 2.

## Claim 3: search

- **Order of sums.** If j = k and i ≤ k−3, then b_i + b_k < b_{k−2} + b_k. If j ≤ k−1, then b_i + b_j ≤ b_{k−2} + b_{k−1} < b_{k−2} + b_k. So the statement holds.
- **Completeness.** When the second largest sum is added, all smaller sums have been decided, so the largest sum is marked before it is reached.
- **Loop limits.** Since b_1 + b_2 ≥ 1, b_2 ≥ 1 and hence b_{k−2} ≥ k − 3, which is the limit in the loop. This needs k ≥ 4; the program demands k ≥ 5.
- **Masks.** The integer b is stored at bit b + N. Every usable b_1 satisfies b_1 ≥ 2 − N, and every b below the third largest is stored below bit 2N. Bits lost in shifts are only values outside that range. The largest shift position is 63, at N = 31; N = 32 would fail, and the program refuses it.
- **Pruning.** The bound adds the current count, the available numbers up to 2s and M_k(N − s). It is valid by claim 2, provided the smaller values are right.
- **Threads.** The solution is written once and read only after all threads have joined.
- **Tests.** On 1000 random sets with N up to 31 and k in {5, 6, 7, 8, 10}, the marked sums equal a naive computation. Address, undefined-behaviour and thread sanitizers report nothing for N ≤ 15 (k = 6 to 10), nor does the undefined-behaviour one at N = 23 for k = 8, 9, 10. In those runs the values equal mine.

## Claim 4: checker

By reading: every step rebuilds its formula from the file name and the tuples, lemmas enter only after a verified proof and only for smaller N, a tuple is refused unless it has k distinct integers with all sums in range, and the final bound follows from monotonicity in N.

Trials (`attacks/attacks.py`, log in `data/attacks.log`): 112 runs, 0 unexpected.

- Intact chains for k = 6, 7, 10 were accepted at the true bound for every N up to the end of the chain, and rejected at one less.
- 24 damaged inputs were all rejected: missing first, middle or last step; repeated integer; sum above 2N; sum equal to 0; tuples of five or seven integers; step relabelled N − 1, with all tuples or only the fitting ones; budgets swapped; false extra step; false lemma in the middle; lemma with a third of its tuples; empty file; two files for one budget; a chain for another k in both directions; a solver that lies with a false or an empty proof; a proof checker that answers NOT VERIFIED with exit 0, times out, or is missing.
- A solver that lies only on satisfiable formulas (`attacks/selective_liar.sh`) got the true steps verified; the false one was answered NOT VERIFIED and the claim was rejected.
- With all configurations as tuples, 100 formulas (k = 5, 6, 7, 10) were satisfiable exactly when the budget allowed it, so the formula is not stronger than claimed.

Two harmless properties: a missing or empty folder is accepted for the trivial bound N + 1, and a chain with a failed step is still accepted for the weaker bound that its earlier steps prove.

## Statement

Nothing in claims.md is false. These points should be made explicit before publication:

1. 30 of the 115 entries are trivial. For N ≤ k − 2 no configuration fits, so g_k(N) = N + 1 (4, 5, 6, 7 and 8 entries for k = 6 to 10).
2. The 18 entries of g_6 with N ≤ 18 were already published. In that row only N = 19 to 23 go beyond the table I compared with. I made no wider novelty search.
3. Claim 4 covers upper bounds only. The table also needs the witnesses, which claims.md does not mention.
4. Claim 3 should state k ≥ 5 and N ≤ 31, and say that the pruning relies on claim 2 and on the values for smaller N.
5. Claim 4 assumes more than it needs: CaDiCaL does not have to be trusted, only drat-trim and the formula written by `check.py`.
6. The vacuous case N + t > 2N should be stated in the definition.
