# Referee report: maximum |A + A| for k-subsets of an interval, k = 10..13

Written by an AI referee (Claude, Anthropic; the version is listed in the submission) on 2026-12-28. No human has reviewed this report.

Published copy: in this folder the inputs are `SPEC.md` (top level), `review/claims.md`, `review/claims/`, `first/`, `second/` and `logs/first/` (the DRAT logs); the referee's code is in `review/src/` and its logs in `review/logs/`.

Inputs: `../../SPEC.md`, `../claims.md`, `../claims/k{10,11,12,13}.txt`, the code and READMEs of `first/` and `second/`, and the DRAT logs in `runs/first/logs/`. Nothing else under `problems/840/` was read.

Notation: C = C(k+1, 2); loss(A) = C − |A + A| (pairs a ≤ b minus distinct sums); g(k, D) is the claimed maximum of |A + A| over k-sets with min 0 and max D; for a partial set P and a point x outside it, c_P(x) = #{p ∈ P : x + p ∈ P + P} + [2x ∈ P + P].

## 1. Witnesses and derived claims

What: every row of the four claim tables (280 rows), and every derived statement in `claims.md`.

How: `src/check_claims.py` (log `logs/check_claims.log`). For each row: |A| = k, elements distinct and sorted, min 0 and max D, |A + A| recomputed from the definition equals g, g ≤ min(C, 2D + 1), count ≥ 1, count ≥ 2 when the witness is not symmetric; the rows cover D = k − 1 .. G(k) with no gap; g(k, G(k)) = C and no row below G(k) has g = C. It then rebuilds s(k, n) = max over D ≤ n − 1 of g(k, D), the thresholds (least n with s(k, n) ≥ v) for n ≥ 38 and the least diameter for each loss L = 0..6, and compares them with `claims.md`.

Outcome: all 280 witnesses are valid and attain the claimed g. The thresholds for k = 11, 12, 13 and the four least-diameter lists coincide with `claims.md`. The published values in SPEC are reproduced: the k = 10 column (2n − 1 up to n = 21; 52 on 40–46, 53 on 47–50, 54 on 51–55, 55 from 56, with count 2 at n = 40, 47, 51 and 56), s(11, 37) = 59, s(12, 37) = 64, s(13, 37) = 69, and saturation exactly at n = G(k) + 1.

## 2. Independent exact search

### Program

`src/refsearch.c`, written from scratch from the definition (no code from either program). The marks 0 and D are fixed and the interior marks are placed in increasing order. P + P is kept as a byte array, c_P(x) is computed for every free x by adding shifted copies of that array, and loss(P ∪ {x}) = loss(P) + c_P(x). For a limit L it enumerates every set with loss ≤ L and returns the full histogram of losses, the exact count at each loss and the lexicographically smallest set at the minimum loss. Three levels of pruning, at a node with r marks still to place in the interval J = (last, top]:

- level 0: only loss(P) + c_P(x) ≤ L, which holds because the loss never decreases when a mark is added. This is close to plain enumeration.
- level 1: adds the sum of the r smallest values of c_P on J. Proof: for every t ∈ P + P the number of pairs of A with sum t is at least the number of P-pairs, plus the cross pairs (p, f) with p + f = t, plus [t = 2f for some f ∈ F], so loss(A) ≥ Σ_{t ∈ P+P} (r_A(t) − 1) ≥ loss(P) + Σ_{f ∈ F} c_P(f).
- level 2: also adds λ(r, |J|), the least loss of an r-set inside |J| consecutive integers, read from my own earlier columns. It relies on loss(A) ≥ loss(P) + Σ_f c_P(f) + loss(F), which I proved separately (see section 3).

In "symmetric" mode it only visits sets with a_2 ≤ D − a_{k−1} and weights them by 2 or 1. In "no-symmetry" mode it visits every set once, so the counts come directly from the enumeration. "Column" mode raises L from the trivial floor max(0, C − (2D + 1)) until a set appears, so it uses no claimed value. "Cell" mode runs a single limit, and I set it to the claimed loss: a set with |A + A| > g would be found, and the count at the claimed loss is exact.

### Validation of my own program

- `src/brute.py` (enumeration of every set, no search tree) against level 0 without symmetry on k = 3..8 and D ≤ 20–24: 64 cells, with g, count and lexicographically smallest witness all identical (`logs/compare_columns.log`).
- Level 0 without symmetry against level 2 with symmetry on k = 3..9, every D up to saturation: 112 cells, g and count identical.
- The λ tables used at level 2 come only from my columns r ≤ 10 (for k = 13) and r ≤ 9 (for k = 12). Every one of those columns was also computed at level 0 without symmetry, which uses no λ and no weighting, with identical results.

### Results (`logs/data/`, `logs/compare_columns.log`, `logs/lfree_b1s0.log`, `logs/b0s0_k13_spot.log`)

| k | cells | method | g | count |
|---|---|---|---|---|
| 10 | all 47 (D = 9..55) | column, level 0, no symmetry | all equal | all equal |
| 10 | all 47 | column, level 2, symmetry | all equal | all equal |
| 11 | all 63 (D = 10..72) | column, level 0, no symmetry | all equal | all equal |
| 11 | all 63 | column, level 2, symmetry | all equal | all equal |
| 12 | all 75 (D = 11..85) | column, level 2, symmetry (444 CPU s) | all equal | all equal |
| 12 | 19 cells: D = T − 1 and T − 2 for every threshold T ≥ 38 | cell, level 1 (no λ), no symmetry | all equal | all equal |
| 13 | all 95 (D = 12..106) | column, level 2, symmetry (8 349 CPU s) | all equal | all equal |
| 13 | 30 cells: D = T − 1 and T − 2 for every threshold T ≥ 38 (37..106) | cell, level 1 (no λ), no symmetry (≈ 3 800 CPU s) | all equal | all equal |
| 13 | D = 45, 62, 93 | cell, level 0, no symmetry | all equal | all equal |

In every column run, each limit below the minimum came back with no set, and that minimum is the claimed loss. So the claimed g is reproduced as an upper bound as well as by the witnesses, and the claimed count matches in all 280 cells, without any claimed value as input. No set with |A + A| larger than a claimed g was found anywhere. That includes the hardest cells: k = 13 at D = 93 (89, count 2), 100 (89, 2022), 101 (90, 6), 104 (90, 54), 105 (90, 168), 106 (91, 2), and every D just below a threshold.

Total compute for the whole review: about 4.3 CPU-hours on at most 8 cores, about 2 hours of wall time.

## 3. Pruning bounds in the two READMEs

**First program (`first/README.md`, `s840.c`).** The identity (α + β + γ − 1)⁺ = (α − 1)⁺ + (γ − 1)⁺ + β[α + γ ≥ 1] + (β − 1)⁺[α + γ = 0] + [α ≥ 1][γ ≥ 1] holds in all four cases (α ≥ 1 or 0, γ ≥ 1 or 0), I checked each one. Summing it and dropping non-negative terms gives (★) loss(A) ≥ loss(P) + loss(F) + Σ_{f ∈ F} c_P(f), using that f ↦ 2f is injective. I also proved (★) a second way: for t ∈ P + P, γ ≥ [2f = t for some f] + (γ − 1)⁺; for t ∉ P + P, (β + γ − 1)⁺ ≥ (γ − 1)⁺. The way the bound is used is also correct:
- F lies in (a_m, D − a_2] because of the symmetry restriction.
- λ(r, m) = C(r+1, 2) − s(r, m), with 0 used past an unsaturated computed range, which is safe.
- The child bound with c_P in place of c_{P ∪ {x}} is valid because c only grows when P grows.
- Both `break` conditions are monotone in x: the interval shrinks, so λ and the smallest-sum can only grow.
- Leaves are exact.
- Weights: 2 when a_2 < D − a_{k−1}, 1 when they are equal, including the self-mirror leaf x = D − a_2.

In the code: the 4-bit counters hold c ≤ k ≤ 15 without overflow; `window128` and `shifted_up` are correct for shifts 1..127; the halves mask is kept from fresh even sums; the prefix split rebuilds `hi` the same way `expand` does. Each threshold restarts from the last refuted threshold of the same D, never of another D, which matters because g is not monotone. Verdict: sound. I found no unsound cut.

**Second program (`second/README.md`, `sumset_extremal.cpp`).**
- Lemma 1 (exact increment) is correct.
- Lemma 2 (pairs listed K, then K×G, then G; the first G-pair of a sum already in S counts) is correct.
- Lemma 3 (the floor F(m, d) is a running minimum and 0 from saturation on; the code builds exactly that table) is correct.
- Lemma 4: every new sum lies in ((l, r) + K) ∪ [2l + 2, 2r − 2]. Correct.
- Pruning rule 4 is correct for left and right children. It uses F(m, ·) for the remaining set including x, on [x, r − 1] or [l + 1, y], and both `break`s are monotone.
- The saturating counters are correct. `add` propagates the "≥ level" masks top-down. Every comparison is against a number ≤ b, because the floor of a child interval is ≥ the floor of the gap.
- Passes with a shared limit that only goes down are correct. Each tally keeps only its least loss, and the merge sums the tallies whose least loss is the global minimum. No set with the final loss can be cut, because the limit never drops below a loss already found.
- The reflection restriction a_{k−1} ≤ D − a_2 at the first right step, with weights 2/1, is correct.

Verdict: sound. I found no unsound cut.

## 4. CNF encoding and DRAT logs

Reading `first/cnf840.py`:
- There is one variable x_i per point, with x_0 = 1.
- Pair variables p_ij imply x_i and x_j. The converse is not needed, because y_t only implies the existence of a pair.
- y_t → ∨_{i < j, i + j = t} p_ij ∨ x_{t/2}: the index range max(0, t − box + 1) ≤ i < ⌈t/2⌉ covers every pair with j ≤ box − 1.
- Exactly k is two Sinz sequential counters, on x and on ¬x. I checked them clause by clause against the standard LTseq encoding.
- "At least v sums" is the same counter on ¬y.

So the formula is satisfiable iff some A ⊆ box with 0 ∈ A, |A| = k and |A + A| ≥ v exists. The cube (D, a_2) fixes x_D = 1, x_1..x_{a_2−1} = 0, x_{a_2} = 1 and x_i = 0 for D − a_2 < i < D. Every set, or its mirror, has a_2 ≤ D − a_{k−1}, which forces a_2 < D/2 for k > 3, so a_2 = 1..⌊D/2⌋ covers every case. Diameters with 2D + 1 < v are skipped correctly.

Checks (`src/cnf_audit.py`, `src/check_drat_logs.py`):
- Semantics: 426 formulas generated by `cnf840.py` and solved with CaDiCaL 1.9.5, against my own brute force: every (D, a_2) cube and every whole box with reflection breaking, for k = 6, 7, 8 and D ≤ 18, at targets g and g + 1. There were 0 mismatches, each cube individually as well as the unions (`logs/cnf_semantics.log`).
- Coverage: for every threshold up to the claimed certified level (k = 10 to T = 40, 11 to 45, 12 to 49, 13 to 50), I rebuilt the target s(k, T − 1) + 1 from the claim table. I listed every expected cube: D from k − 1 to T − 2 with 2D + 1 ≥ v, and a_2 = 1..⌊D/2⌋. Each one appears exactly once in `drat_k{k}.detail` as UNSATISFIABLE and VERIFIED, with no SAT, UNKNOWN or extra entries. The summary counts agree, and the TRIVIAL thresholds satisfy 2(T − 2) + 1 < v. The 2 962 cubes in total are 402, 785, 890 and 885 for k = 10..13 (`logs/check_drat_logs.log`).
- Hashes: I regenerated all 2 962 CNF files. The SHA-256, number of variables and number of clauses of each are identical to the logged ones (`logs/cnf_hashes.log`).
- Reproduction: I re-solved 36 cubes with CaDiCaL 1.9.5 and checked them with drat-trim (24 random, 12 with logged solve time 5–40 s, from all four k). All 36 are UNSAT and VERIFIED, and all 36 proofs are byte-identical to the logged proof hashes (`logs/drat_reproduce_easy.log`, `logs/drat_reproduce_hard.log`). The `-w` flag passed to drat-trim only suppresses warnings.

## 5. Targeted attacks

- Exhaustive symmetric sets (`src/attack.c symmetric`, `logs/symmetric.log`, `src/compare_symmetric.py`): every set with A = D − A for k = 10..13 and every D in range. No symmetric set beats a claim. Since non-symmetric maximizers come in mirror pairs, each claimed count minus the number of symmetric maximizers must be even. It is, in all 280 cells.
- Simulated annealing (`src/attack.c anneal`, `logs/anneal.log`) with target g + 1, 6 restarts × 2·10⁷ moves per cell, on 36 cells:
  - k = 13 at D = 93, 101, 105 and the D just below every threshold;
  - k = 12 and 11 at the D just below every threshold.

  It reached exactly the claimed g in all 36 cells and never exceeded it.
- Golomb rulers with one mark moved (`src/attack.c moved`, `logs/moved_k*.log`). The input was every Golomb ruler of length G(k) .. G(k) + 7 (k = 10), + 6 (k = 11), + 7 (k = 12) and + 5 (k = 13), enumerated by my search at loss 0: 123, 244, 16 and 16 rulers up to reflection. Every mark was moved to every free position inside the span. The best set per resulting diameter never beats a claim; it equals the claim in 4 cells and is below it elsewhere.

## Defects (most serious first)

No correctness defect was found. The points below concern scope and process.

1. **The certificates cover only the bottom of each column.** The DRAT proofs establish the upper bounds only for boxes n ≤ 39, 44, 48 and 49 (k = 10..13). The larger thresholds rest on branch and bound alone: k = 10 at 47, 51, 56; k = 11 from 53; k = 12 from 60; k = 13 from 53. So does every value g(k, D) and every count. Those are now independently reproduced by section 2, but they are not certified by a checkable proof. Any write-up must keep the two kinds of evidence apart. `claims.md` already does.
2. **The proofs are not archived.** Only SHA-256 hashes remain, so an outside checker would have to regenerate up to about 1 GB per hard threshold with exactly CaDiCaL 1.9.5. That this works was confirmed on 36 cubes, all byte-identical, but the evidence is weaker than archived proofs.
3. **The λ-free check covers only some k = 12 and 13 cells.** All three searches (both programs and my level 2) share the inequality loss(A) ≥ loss(P) + Σ c_P(f) + loss(F). I proved it twice. Even so, of the cells outside the thresholds, 56 of k = 12 and 65 of k = 13 were checked here only with that bound. The search without λ (level 1 or 0, no symmetry) covered every cell of k ≤ 11, plus 19 of k = 12 and 30 of k = 13: every D = T − 1 and T − 2 for thresholds T ≥ 38. So the cells at and just below each threshold do not depend on λ, but the smaller diameters below a threshold, which also bound it, were checked for k = 12 and 13 only with λ (and also by the DRAT certificates up to n = 48 and 49).

VERDICT: NO REFUTATION FOUND
