OVERALL: NO REFUTATION FOUND

Scope of this verdict: all eight claims, N = 72 … 79. Every witness was checked exactly. Every lower bound "no ruler covering N has score < claimed R_N" was checked directly, for each of the eight N, by exhaustive search in two independently written programs. For N = 74, 77 and 79 it also follows from N = 73, 76 and 78 by monotonicity. No search found a ruler below a claimed value, and no witness failed.

# Referee report: Erdős problem 1194, claimed exact values R_72 … R_79

Written by an AI model (Claude, Anthropic) acting as referee. No human has reviewed this report, the programs or the logs.

Computations ran on 2026-12-31, from 06:42 to 09:47 CET.

## 1. Inputs read

- `review/claims.md`, read at the start (definitions, published values, rows N = 72, 73, 74). I re-read it when the coordinator announced rows 75–77 and again for rows 78–79; the rows in the file matched the messages. The final file has rows N = 72 … 79.
- Nothing else in `problems/1194/`, nothing in `results/` or the project notes was opened. I did not see the authors' code, logs or verification outcome. All programs were written from the definition in `claims.md`.

## 2. Definitions used

A ruler is a finite B ⊂ ℤ≥0 with 0 ∈ B whose positive differences are pairwise distinct. B covers N if each d ∈ {1,…,N} is a difference. For such d, h_B(d) is the larger mark of the unique pair at distance d. score_N(B) = max_{1≤d≤N} (h_B(d)+1)/d, and R_N = min score_N(B) over rulers covering N.

For rational R = p/q > 0 and d ≥ 1:

- strict limit L⁻(d) = ⌈pd/q⌉ − 2;
- non-strict limit L⁺(d) = ⌊pd/q⌋ − 1.

"Strict search at R" looks for rulers covering N with score < R; "non-strict search at R" for score ≤ R.

## 3. Lemmas and proofs

**Lemma 1 (integer form of the bound).** For integers h ≥ 0, d ≥ 1: (h+1)/d < R ⇔ h ≤ L⁻(d), and (h+1)/d ≤ R ⇔ h ≤ L⁺(d). So score_N(B) < R ⇔ h_B(d) ≤ L⁻(d) for all d ≤ N; likewise with ≤ and L⁺.
*Proof.* h+1 < pd/q ⇔ h+1 ≤ ⌈pd/q⌉ − 1, since the largest integer strictly below a rational x is ⌈x⌉ − 1. h+1 ≤ pd/q ⇔ h+1 ≤ ⌊pd/q⌋. ∎
`check_bounds.py` compares both formulas with exact `Fraction` tests for every d ≤ N at nine (N, R) pairs, including N = 72, 73, 74 with their claimed values: 0 mismatches. The program-level tests in §5.1–5.2 compare the strict and non-strict modes with direct fraction comparisons in the brute force.

Below, L is L⁻ or L⁺ according to the mode. L is non-decreasing; M = L(N) = max_{d≤N} L(d).

**Lemma 2 (pair condition).** If B covers N and h_B(d) ≤ L(d) for all d ≤ N, then every pair y < x of B with x − y = e ≤ N has x ≤ L(e).
*Proof.* By the Golomb property (y, x) is the only pair at distance e, so x = h_B(e). ∎

A set A ⊂ [0, M] is *admissible* if 0 ∈ A, A is Golomb, and every pair y < x of A with x − y = e ≤ N has x ≤ L(e). Admissibility is inherited by subsets.

**Lemma 3 (cores).** Let B cover N with h_B(d) ≤ L(d) for all d ≤ N (a *valid* ruler), and let C = {0} ∪ ⋃_{d≤N} {h_B(d) − d, h_B(d)}. Then C is valid, h_C = h_B on {1,…,N} (so the score is the same), C ⊂ [0, M], and C is admissible.
*Proof.* C ⊂ B, so C is Golomb and contains 0. C contains the pair at each distance d ≤ N, so by uniqueness h_C(d) = h_B(d) ≤ L(d) ≤ M. Admissibility follows from Lemma 2 for C. ∎
A valid ruler equal to its own core is called a *core*. So a ruler covering N with score < R (or ≤ R) exists iff a core exists for L⁻ (or L⁺), and cores lie in [0, M].

**Lemma 4 (branching).** Let B be admissible, C ⊇ B a core, and d ≤ N a distance that is not a difference of B. Then C has exactly one pair (a, a+d), with a ≥ 0 and a+d ≤ L(d), and exactly one of the following holds:
(i) a ∈ B, a+d ∉ B; (ii) a+d ∈ B, a ∉ B; (iii) a, a+d ∉ B, and then a−d ∉ B and a+2d ∉ B.
B ∪ {a, a+d} ⊂ C is admissible.
*Proof.* Existence and a+d ≤ L(d) follow from Lemma 1. Both marks in B would make d a difference of B. In (iii), if a−d ∈ B ⊂ C, then (a−d, a) and (a, a+d) are two pairs of C at distance d, contradicting Golomb; the same holds for a+2d. The last statement holds because admissibility is inherited by subsets. ∎

**Lemma 5 (forbidden positions, soundness).** Program 1 keeps a set F(B) ⊂ [0, M] such that x ∈ F(B) implies x ∈ B or B ∪ {x} is not admissible. When a mark m is added (B′ = B ∪ {m}, E = new differences |m − y|, y ∈ B, D′ = all differences of B′), it adds:
1. m;
2. m ± e for e ∈ D′;
3. y ± e for y ∈ B, e ∈ E;
4. (m+y)/2 for y ∈ B with m+y even;
5. m+e for 1 ≤ e ≤ N with m+e > L(e), and m−e ≥ 0 for 1 ≤ e ≤ N with m > L(e);
6. it clears everything above M.

*Proof of soundness.* In 2 and 3, a non-mark x would add a second pair at a distance already present in B′. In 4, x would be at the same distance from m and from y. In 5, the pair (m, x) or (x, m) breaks the pair condition. Positions above M are never marks of a core (Lemma 3). If B ∪ {x} is inadmissible, then so is B′ ∪ {x} ⊇ B ∪ {x}, so old entries stay valid. ∎
The "none" verdicts use only this direction. Every reported leaf is re-checked from scratch anyway.

**Lemma 6 (forward check).** For admissible B and an uncovered d ≤ N let
- T1(d) = {x ≤ L(d) : x−d ∈ B, x ∉ F};
- T2(d) = {a ≤ L(d)−d : a+d ∈ B, a ∉ F};
- T3(d) = {a ≤ L(d)−d : a ∉ F, a+d ∉ F, a−d ∉ B, a+2d ∉ B}.

If a core C ⊇ B exists, its pair at distance d lies in T1 (case i, as x = a+d), in T2 (case ii) or in T3 (case iii). So if T1 ∪ T2 ∪ T3 is empty for some uncovered d, no core contains B, and the node may be pruned.
*Proof.* Lemma 4 together with Lemma 5. For example, in case (i) B ∪ {a+d} is admissible, so a+d ∉ F. ∎

**Lemma 7 (completeness of program 1).** Program 1 starts from B = {0}. At each node it computes T1–T3 for every uncovered d and prunes if any is empty. Otherwise it picks some uncovered d*: by default the one with the smallest |T1|+|T2|+|T3| (ties to the smaller d); with `-smallest`, the smallest uncovered d. Its children are B ∪ {x} for x ∈ T1(d*), B ∪ {a} for a ∈ T2(d*), and B ∪ {a, a+d*} for a ∈ T3(d*), the last only if a+d* ∉ F(B ∪ {a}). A node with no uncovered d is reported as FOUND.
Claim: if any core C exists, a FOUND node is reported.
*Proof.* Follow nodes B ⊂ C, starting with {0} ⊂ C. Lemma 6 rules out a prune at such a node. If nothing is uncovered, the node is FOUND. Otherwise, by Lemma 4 the pair of C at d* gives one of the children. The extra test in case (iii) passes because B ∪ {a, a+d*} is admissible (Lemma 5). That child is still ⊂ C and strictly larger. Sets are bounded by [0, M], so a FOUND node is reached. ∎
Each FOUND node is re-checked independently: marks sorted, 0 least, Golomb via a fresh table, coverage, exact score, and comparison with R by integer cross-multiplication. A failure is counted in `recheck_failures`.

Program 2 rests on Lemmas 1–4 only and has separate code. It branches on the smallest uncovered d, tries every a with a+d ≤ L(d), and tests each new mark directly from the definition: new differences unused and pairwise distinct, plus the pair condition. It has no F and no forward check. The same induction proves it complete.

**Lemma 8 (leaves = cores, counted once).** In both programs each FOUND leaf is a core, and each core is reached by exactly one path. So leaf counts do not depend on the branching rule.
*Proof.* Every added mark belongs to the pair chosen for some distance, and that is the unique pair of C at that distance. So a leaf is its own core. For a fixed core C, the choice at each node is forced: the pair of C at the chosen distance. ∎
This makes the counts of program 1 (both branching rules), program 2 and the brute force directly comparable (§5.2).

**Lemma 9 (parallel split).** With split depth s and J jobs, the nodes at depth s get serial numbers in DFS order, and job j explores below a depth-s node only if its number ≡ j (mod J). The job number is used only at depth s, so the tree above depth s is identical in every job, and every depth-s subtree is explored by exactly one job.
Each job prints `pieces_total` (depth-s nodes seen) and `pieces_owned`. `summarize.py` and `summarize2.py` print `complete=True` only if all J jobs finished with a RESULT line, all jobs report the same `pieces_total`, and Σ `pieces_owned` = `pieces_total`. Every run cited in §6 has `complete=True`. ∎
Node totals are summed over jobs. They count the nodes at depth ≤ s once per job, an overcount of at most (J−1)·(nodes at depth ≤ s): about 0.2·10^6 at s = 3 and about 4·10^6 at s = 4, under 1 % of every total cited.

**Lemma 10 (monotonicity).** R_N ≤ R_{N+1}: a ruler covering N+1 covers N, and score_N ≤ score_{N+1}. So "no ruler covering N has score < r" implies the same for N+1. For a repeated value R_N = R_{N+1} = r it is then enough to have a witness covering N+1 with score_{N+1} = r.

## 4. Programs and files (`review/referee/`)

| file | role |
|---|---|
| `check_ruler.py` | exact witness checker from the definition (Golomb, 0, coverage, `Fraction` score, where attained) |
| `check_ruler_alt.py` | second witness checker, separate code (itertools/Counter) |
| `check_bounds.py` | Lemma 1 against exact fractions |
| `brute.c` | brute force without Lemmas 2–9: every Golomb ruler ⊂ [0, T] containing 0 (marks added in increasing order, only the Golomb test), T = ⌊R·N⌋ − 1; exact minimum score and the number of cores with score ≤ R or < R |
| `search.c` | program 1 (bitsets; Lemmas 1–7 and 9; MRV or `-smallest`; leaf recheck; `-broken k` for must-fail controls) |
| `search2.c` | program 2 (plain arrays; Lemmas 1–4 and 9; `-broken 3/4`) |
| `run_pieces*.sh`, `summarize*.py` | run the J = 64 jobs (resumable via `piece_j.done`) and check completeness per Lemma 9 |
| `crosscheck_small.sh`, `mustfail.sh`, `sparsity_probe.sh`, `master*.sh` | control and run batches |
| `witness_checks*.txt`, `check_bounds.txt`, `logs/` | outputs; `logs/runs/<tag>/piece_j.out` are the raw job outputs copied back from the compute machine |

All arithmetic is integer: 64-bit cross-multiplication, values < 10^6, or Python `Fraction`. Built with `gcc -O3 -march=native`. Runs used `taskset -c 0-7` with at most 4 processes at nice 5, and at the end (after the coordinator's instruction) at most 8 processes at nice 19.

## 5. Controls

### 5.1 Brute force against the published small values

`brute N T`, T = ⌊R_N·N⌋ − 1. A ruler with score < R_N would have a core in [0, T] with the same score (Lemma 3), so "minimum over [0, T] = R_N" proves R_N.

| N | 1–4 | 5–7 | 8–9 | 10–13 | 14 | 15 | 16–17 | 18 | 19 |
|---|---|---|---|---|---|---|---|---|---|
| brute-force minimum | 2 | 13/5 | 21/8 | 31/10 | 45/14 | 23/7 | 62/15 | 31/7 | 19/4 |

All 19 values equal the published ones. The largest case, N = 19 (T = 89), enumerated 1,082,656,244 Golomb rulers in 97.8 s.
Program 1 at the same values: the strict search found nothing for every N (for N ≤ 4 the root is already impossible, L⁻(1) = 0 < 1). The non-strict search found a ruler of exactly the published score for every N.

### 5.2 Core counts from independent programs agree (Lemma 8)

- `logs/crosscheck_small.txt`: program 1 (MRV), program 1 (`-smallest`), program 2 and the brute force, at 13 (N, R, mode) settings with N ≤ 19. All four counts agree everywhere. Examples: N=10, R=4, strict: 5; N=14, R=9/2, strict: 7; N=19, R=5, non-strict: 10.
- `logs/sparsity_probe.txt`: program 1 vs program 2 at 22 settings, N = 10 … 50, with counts up to 1152. Examples: N=35, R=9, non-strict: 1152 = 1152; N=45, R=10: 957 = 957; N=30, R=8: 255 = 255. All agree.
- At the published and claimed values (§5.3, §6), programs 1 and 2 give the same number of cores in every setting both ran: N = 35, 50, 56: 1; N = 60, R = 11: 77; N = 66, 71, 72, 73: 1; N = 72 at 99/8: 0. Where only one core exists, both programs return the same marks.

### 5.3 Published larger values

"none" = the strict search at the published value finds nothing; "found" = the non-strict search finds rulers, all of exactly that score. Together they prove R_N = value.

| N, published value | program 1 | program 2 |
|---|---|---|
| 35, 86/11 | none (32,703 nodes); found: 1 core, 86/11 | none; 1 core |
| 44, 133/17 | none (32,877); found, 133/17 | – |
| 45, 8 | none (40,386); found, 8 | – |
| 50, 421/47 | none (211,805); 1 core, 421/47 | none; 1 core |
| 56, 285/28 | none (1,816,668); 1 core, 285/28 | none; 1 core |
| 60, 11 | none (5,928,261); 77 cores, score 11 | none; 77 cores |
| 65, 11 | none (5,928,261); found, 11 | – |
| 66, 403/33 | none (46,161,235 nodes, 64.8 CPU-s); 1 core = the published 24-mark witness | 1 core, same ruler (52,410,012 nodes) |
| 67, 99/8 | none (59,754,633 nodes, 85.8 CPU-s) | none (67,854,180 nodes) |
| 71, 99/8 | 1 core = the published 25-mark witness | 1 core, same ruler |
| 72, "R_72 > 99/8" | non-strict at 99/8: none (60,287,520 nodes) | none (68,471,163 nodes) |

All published values in `claims.md` were reproduced.

### 5.4 Controls that must fail (`logs/mustfail.txt`, run `b72s`)

| deliberate fault | effect |
|---|---|
| `-broken 5`: strict limit raised by one | The strict search now "finds" rulers: N=35: 94, N=50: 1, N=60: 77, N=72 at 833/65: 1 (the claimed witness, score = 833/65). All are rejected by the recheck (score not < R). |
| `-broken 4`: case (iii) dropped | The non-strict search finds nothing (N = 35, 50, 60: 0 instead of 1, 1, 77; the tree dies after 8 nodes). Same in program 2. |
| `-broken 1`: midpoint rule removed | Non-Golomb leaves: N=35: 33 found, 33 rejected; N=50: 1 found, 1 rejected; N=60: 197 found, 197 rejected. |
| `-broken 2`: rule 3 of Lemma 5 removed | 598, 2226 and 6420 non-Golomb leaves at N = 35, 50, 60, all rejected. |
| `-broken 3`: pair condition removed from F | Rarely active. It adds one invalid leaf at N=30, R=8 (rejected) and otherwise changes only node counts. It is a sound pruning rule (Lemma 5), not a needed one. |
| strict search just above the value (R + 1/1000 or less) | Must find, and does: 1, 1 and 77 at N = 35, 50, 60. |
| non-strict search just below the value (R − 1/1000 or less) | Must not find, and does not: 0 at N = 35, 50, 60, in both programs. |

## 6. Results per claimed N

Setup: J = 64 jobs, split depth 3 unless stated. All cited runs report `complete=True` and `recheck_failures=0`. Strict runs report `found=0`. "Wall" is from the first job start to the last job end on the shared machine.

### 6.1 Summary table

| N | claimed R_N | witness check | lower bound "no score < R_N" | category |
|---|---|---|---|---|
| 72 | 833/65 | valid, score 833/65 at d=65 (h=832) | none in program 1 (two branching rules) and program 2 | **confirmed by two programs** |
| 73 | 881/67 | valid, score 881/67 at d=67 (h=880) | none in program 1 (two rules) and program 2 | **confirmed by two programs** |
| 74 | 881/67 | N=73 ruler covers 74, score 881/67 at d=67 | none in programs 1 and 2 (also follows from N=73) | **confirmed by two programs** |
| 75 | 309/23 | valid, score 309/23 at d=46 (h=617) | none in programs 1 and 2 | **confirmed by two programs** |
| 76 | 987/73 | valid, score 987/73 at d=73 (h=986) | none in programs 1 and 2 | **confirmed by two programs** |
| 77 | 987/73 | N=76 ruler covers 77, score 987/73 at d=73 | none in programs 1 and 2 directly (also follows from N=76) | **confirmed by two programs** |
| 78 | 625/46 | valid, score 625/46 at d=46 (h=624) | none in programs 1 and 2 | **confirmed by two programs** |
| 79 | 625/46 | N=78 ruler covers 79, score 625/46 at d=46 | none in programs 1 and 2 directly (also follows from N=78) | **confirmed by two programs** |

Nothing is in the "not checked" category. Both witness checkers agree on all rows. The rulers used for repeated values do not cover the following N (the N=73 ruler misses 75, the N=76 ruler misses 78, the N=78 ruler misses 80).

### 6.2 Details (nodes; CPU seconds; wall seconds)

| N | run | verdict | nodes | CPU-s | wall-s |
|---|---|---|---|---|---|
| 72 | program 1, MRV, strict | none | 117,911,958 | 192.8 | 51 |
| 72 | program 1, `-smallest`, strict | none | 113,217,061 | 228.5 | 59 |
| 72 | program 2, strict | none | 134,477,836 | 658.0 | 197 |
| 72 | program 1, non-strict | 1 core = the claimed witness | 117,911,962 | 193.2 | 53 |
| 72 | program 2, non-strict | 1 core = the claimed witness | 134,477,838 | 661.1 | 174 |
| 73 | program 1, MRV, strict | none | 205,886,095 | 345.1 | 97 |
| 73 | program 1, `-smallest`, strict | none | 197,937,530 | 415.5 | 116 |
| 73 | program 2, strict | none | 235,389,901 | 1246.9 | 389 |
| 73 | program 1 / program 2, non-strict | 1 core = the claimed witness (both) | 205,886,096 / 235,389,902 | 343.2 / 1221.4 | 110 / 361 |
| 74 | program 1, strict | none | 205,886,095 | 340.6 | 96 |
| 74 | program 2, strict | none | 235,389,901 | 1224.4 | 380 |
| 74 | program 1, non-strict | 1 core; it must be the claimed ruler, which is valid at 74 and is its own core | 205,886,096 | 337.8 | 116 |
| 75 | program 1, strict | none | 317,564,557 | 534.8 | 263 |
| 75 | program 2, strict | none | 364,049,167 | 2003.1 | 839 |
| 75 | program 1, non-strict | 1 core = the claimed 27-mark witness | 318,240,951 | 537.3 | 226 |
| 76 | program 1, strict | none | 366,252,506 | 668.4 | 298 |
| 76 | program 2, strict | none | 420,197,227 | 2320.5 | 892 |
| 76 | program 1, non-strict | 1 core = the claimed witness | 366,252,507 | 702.0 | 363 |
| 77 | program 1, strict | none | 366,252,506 | 658.8 | 263 |
| 77 | program 2, strict, split depth 4, 8 processes at nice 19 | none | 423,904,462 | 2411.2 | 1084 |
| 78 | program 1, strict | none | 403,224,184 | 729.7 | 283 |
| 78 | program 2, strict, split depth 4 | none | 466,722,439 | 2634.6 | 909 |
| 78 | program 1, non-strict | 2 cores, both score 625/46: the claimed witness, and the same ruler with 893 replaced by 895 | 403,251,087 | 748.9 | 235 |
| 79 | program 1, strict | none | 403,224,184 | 776.0 | 330 |
| 79 | program 2, strict, split depth 4, 7 processes at nice 19 | none | 466,722,439 | 2710.4 | 916 |

Remarks:
- At N = 72, 73, 75, 76 the optimal core is unique, and it is the claimed witness with all its marks. At N = 78 there are exactly two optimal cores. The second, 0 4 11 12 14 33 38 51 68 74 83 99 127 185 205 324 367 432 481 523 578 624 676 753 820 895 968, also has score 625/46 at N = 78 and at N = 79 (checked with `check_ruler.py`). This is consistent with the claim, which concerns the value only.
- Equal node counts at N and N+1 (73/74, 76/77, 78/79, and 60/65 among the controls) are expected. With the same R, the limits L(d) for d ≤ N are identical. The extra distance N+1 has many options, so it is never the emptiest or the chosen distance before every branch dies; the tree is therefore the same. The non-strict counts differ by exactly the leaves, as they should.
- Must-fail at a claimed instance: at N = 72 with the strict limit raised by one, the search finds the claimed witness, and the recheck rejects it (score = 833/65, not < 833/65).

### 6.3 Monotonicity of the claimed sequence

99/8 (R_71, published) < 833/65 < 881/67 = 881/67 < 309/23 < 987/73 = 987/73 < 625/46. The sequence is non-decreasing, as Lemma 10 requires. Every repeat has a witness valid at the larger N.

## 7. What was not checked

- Nothing among the claims was left unchecked (see §6.1).
- I did not see or run the authors' programs, and I made no comparison with their node counts.
- The brute force without the search reductions was feasible only up to N = 19. Above that, the controls rest on programs 1 and 2. These share the mathematics of Lemmas 1–4 and 8 but no code.
- Published values other than those listed in `claims.md` (for example R_20 … R_34) were not reproduced.
- No non-strict run for N = 77 or 79 (not needed: the witness checks give the upper bounds).

## 8. Limits

- Both search programs depend on the same reductions: Lemma 1 (integer bound), Lemma 3 (cores in [0, M]) and Lemma 4 (branching on the pair of one uncovered distance). An error in those arguments would affect both. The arguments are short and proved above. They are tested empirically by the brute-force agreement for N ≤ 19 (values and core counts) and by reproducing every published value for N = 35 … 72.
- The verdicts are exhaustive-search results. There is no formal certificate (such as DRAT or a proof-assistant proof). Compiler and hardware are trusted. The runs are reproducible from the files listed in §4.
- Programs 1 and 2 build different trees: program 1 with a forward check and MRV, program 2 with neither. They agree on every core count in more than 40 settings and on "none" at every claimed N. This is the main evidence that neither contains a pruning bug.
- This report was produced by an AI model. No human has reviewed it.
