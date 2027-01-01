# Blind referee report: Erdős #33, finite square completion, claims (A)–(F)

Referee: an AI model (Claude, Anthropic), working blind. I read only `review/claims.md` and `review/data/`;
I did not look at how the claims were obtained, nor at anyone else's code. No human reviewed this report.

## Verdicts

| Claim | Statement | Verdict | Evidence (my own exhaustive search, 8 threads on cores 8–15) |
|---|---|---|---|
| (A) | q(259) > 28 | **not refuted, confirmed** | NONE, 13,333,586 nodes, 126 s (table a(1..27)); NONE again without any table, 12,690,091 nodes, 107 s; NONE with two other branching orders and with fixing switched off |
| (B) | q(281) > 29 | **not refuted, confirmed** | NONE, 17,599,953 nodes, 180 s (table a(1..28)); NONE again without any table, 16,928,529 nodes, 159 s |
| (C) | q(294) > 30 | **not refuted, confirmed** | NONE, 53,299,981 nodes, 499 s (table a(1..29)); NONE again without any table, 51,177,770 nodes, 505 s; NONE with another branching order, 53,467,916 nodes, 577 s |
| (D) | q(318) > 31 | **not refuted, confirmed** | NONE, 79,933,720 nodes, 958 s (table a(1..30)); NONE again without any table, 77,274,732 nodes, 848 s |
| (E) | q nondecreasing | **true** (two-line proof below) | — |
| (F) | a(28)=258, a(29)=280, a(30)=293, a(31)=317 | **true, given (A)–(E)** | all five witnesses valid under two independent checkers; my own search also finds covers at these N |

## Cross-checks (same program, different trees or fewer rules)

Every run returned NONE, with frontier = done (`logs/claim*_*.txt`, `logs/crosscheck_A.txt`,
`logs/crosscheck_BCD_notable_and_C_alt.txt`). "no table" means no a(j) is used at all (R4 off).

| claim | run | nodes | wall s (8 threads) |
|---|---|---|---|
| (A) N=259 K=28 | main, table a(1..27) | 13,333,586 | 126 |
| (A) | main, split depth 10 instead of 8 | 13,333,586 (identical) | 125 |
| (A) | no table | 12,690,091 | 107 |
| (A) | ties to largest y (`T`) | 13,560,416 | 126 |
| (A) | candidates in increasing order (`O`) | 24,050,121 | 219 |
| (A) | without fixing R3 (`F`) | 17,934,771 | 168 |
| (B) N=281 K=29 | main, table a(1..28) | 17,599,953 | 180 |
| (B) | no table | 16,928,529 | 159 |
| (C) N=294 K=30 | main, table a(1..29) | 53,299,981 | 499 |
| (C) | no table | 51,177,770 | 505 |
| (C) | ties to largest y (`T`) | 53,467,916 | 577 |
| (D) N=318 K=31 | main, table a(1..30) | 79,933,720 | 958 |
| (D) | no table | 77,274,732 | 848 |

So none of the verdicts depends on the values a(j) (R4), on the fixing rule R3, or on one particular branching
order; all of them do depend on R0–R2, whose proofs are in the Method section below and which the controls exercise.

## Definitions used

S = {m² : m ≥ 0}. A set D ⊆ [0, N] *covers* [0, N] if every x in [0, N] is d + m² with d ∈ D.
q(N) is the least |D| of a cover, a(k) = max{N : q(N) ≤ k}. "NONE" below means the program proved that no
D ⊆ [0, N] with |D| ≤ K covers [0, N]; "FOUND" means it returned such a D, which is then re-checked by a separate
script.

## (E) Monotonicity

If D ⊆ [0, N+1] covers [0, N+1], then D' = D ∩ [0, N] covers [0, N]: for x ≤ N write x = d + m² with d ∈ D;
then d ≤ x ≤ N, so d ∈ D'. Hence q(N) ≤ |D'| ≤ |D|, so q(N) ≤ q(N+1). Consequently q(N₀) > k implies q(N) > k
for every N ≥ N₀, and a(k) = N₀ − 1 as soon as q(N₀ − 1) ≤ k and q(N₀) > k.

The same argument gives the fact used by the pruning rules: **for every cover D of [0, N] and every t ≤ N,
D ∩ [0, t] covers [0, t], so |D ∩ [0, t]| ≥ q(t).**

## (F)

Each witness has exactly k distinct elements in [0, N] and covers [0, N] (checked by `code/check_witness.py` and,
separately, by `code/check_witness.awk`; logs `logs/witness_check.txt`, `logs/witness_check_awk.txt`).
So q(258) ≤ 28, q(280) ≤ 29, q(293) ≤ 30, q(317) ≤ 31. With (A)–(D) and (E): a(28) = 258, a(29) = 280,
a(30) = 293, a(31) = 317. The k = 27 witness (N = 247) is also valid.

Corrupted witnesses are rejected by both checkers: 8 corruptions of each of the 5 witnesses (drop the largest
element, drop the smallest non-zero element, move the largest up by one, move a middle element down by one,
same set with N+1, same set with k−1, replace an element by N+3, replace the largest by a duplicate of 0):
40/40 reported INVALID by each checker (`logs/witness_corrupted_check.txt`, `logs/witness_corrupted_check_awk.txt`).
Note that "same set with N+1" being invalid for the five witnesses is only a weak sanity check, not a proof of (A)–(D).

My search, run at N = a(k), also finds covers by itself (re-verified by both checkers, `logs/my_found_sets_check.txt`):

- N=258, K=28: the same set as the published witness;
- N=280, K=29: 0,2,4,6,8,10,11,…,24,26,28,30,32,178,205,214,216,225 (differs from the published witness);
- N=293, K=30: the same set as the published witness;
- N=317, K=31: 0,2,4,…,16,17,…,26,28,…,42,223,236,253,267 (differs from the published witness).

## Method

Program: `code/bb.c` (C, pthreads, bitsets of 320 bits). It decides "is there D ⊆ [0, N], |D| ≤ K, covering [0, N]?"
by a depth-first branch and bound. A node is (I, A, C): I = chosen elements, A = allowed candidates, C = I + S
restricted to [0, N]. U = [0, N] \ C is the set of uncovered numbers, r = K − |I| the remaining budget.
The subtree of a node stands for all sets D with I ⊆ D ⊆ I ∪ A. A *solution of the node* is such a D with
|D| ≤ K covering [0, N]; write N' = D \ I, so N' ⊆ A, |N'| ≤ r and every y ∈ U has some d ∈ N' with y − d ∈ S.

### Branching and why it is complete

If U is empty, I itself is a solution (|I| ≤ K is checked). Otherwise pick y ∈ U with the fewest allowed
candidates T(y) ∩ A, where T(y) = {y − m² ≥ 0} (ties: smallest y; flag `T`: largest y). Order T(y) ∩ A as
o₁, …, o_s (by decreasing number of uncovered numbers covered; flag `O`: increasing). Child i includes oᵢ and
removes o₁, …, o_{i−1} from A.

*Proof.* A solution D of the node must cover y ∉ C, so D \ I contains some element of T(y) ∩ A. Let i be the least
index with oᵢ ∈ D. Then D is a solution of child i (it contains oᵢ and none of o₁..o_{i−1}) and of no other child.
So the children partition the solutions of the node, and the search is exhaustive as long as every pruning rule
below removes only subtrees without solutions, or only candidates that no solution uses.

### Pruning rules and their proofs

R0. **Budget / dead element.** If U ≠ ∅ and r ≤ 0, there is no solution. If some y ∈ U has T(y) ∩ A = ∅, no
solution can cover y. Both are immediate.

R1. **Counting bound.** For d ∈ A let g(d) = |U ∩ (d + S)|. For a solution, Σ_{d ∈ N'} g(d) ≥ |U| because every
y ∈ U is counted at least once. Since |N'| ≤ r, the sum of the r largest g(d) must be ≥ |U|; otherwise prune.

R2. **Weighted (Lagrangian) bound with nested caps.** For any integer weights w(y) ≥ 0 on U, put
v(d) = Σ_{y ∈ U ∩ (d+S)} w(y). For a solution, Σ_{d ∈ N'} v(d) ≥ Σ_{y ∈ U} w(y) by the same counting. Moreover N'
obeys the caps of R4 below: |N'| ≤ r and |N' ∩ (t_j, N]| ≤ L_j for nested sets (t₁, N] ⊇ (t₂, N] ⊇ … . Sets
satisfying caps on a nested (laminar) family form a matroid, so the greedy algorithm (take candidates by
decreasing v, skip one that would break a cap, stop after r) returns the maximum of Σ v over all such sets
(Rado–Edmonds). If that maximum is < Σ w, no solution exists: prune. The weights are improved by 20 rounds of an
integer subgradient step (w(y) += step·(1 − number of greedy picks covering y), clipped at 0), starting from the
parent's final weights. The choice of weights only affects strength, never validity, and all arithmetic is in
64-bit integers, so there is no rounding. R1 is the special case w ≡ 1 without caps.

R3. **Candidate fixing.** With the final weights of R2, let rest be the sum of the min(r, |A|) − 1 largest values
v over A. A solution containing d has Σ_{N'} v ≤ v(d) + rest (the other at most r − 1 members contribute at most
the r − 1 largest values). If Σ w > v(d) + rest, no solution contains d, so d is removed from A. Afterwards R0 is
re-checked and the branching element recomputed.

R4. **Prefix bound from smaller a(j)** (only when a table a(1..m), m < K, is supplied). From the fact after (E):
for a solution D and t ≤ N, |D ∩ [0, t]| ≥ q(t), and q(t) ≥ q_low(t) := min{j ≤ m : a(j) ≥ t} (or m + 1 if
t > a(m)); this uses only that t > a(j − 1) implies q(t) > j − 1, which is the definition of a(j − 1).
 (a) For e ∈ I that is the j-th largest element of I: D has at least j elements ≥ e and at least
 max(q_low(e − 1), |I| − j) elements ≤ e − 1. If the sum exceeds K, prune.
 (b) Caps: with t_j = a(j) + 1, q(t_j) ≥ j + 1, so |D ∩ (t_j, N]| ≤ K − j − 1, hence
 |N' ∩ (t_j, N]| ≤ L_j := K − j − 1 − |I ∩ (t_j, N]|. If some L_j < 0, prune; otherwise the caps are used in R2.
 (If t_j > N the set (t_j, N] is empty and the cap is vacuous; L_j ≥ 0 then, so nothing is pruned.)

The table used for each claim contains only values established before: a(1..27) for (A) (the published values,
each re-derived by my program in the controls below), a(1..28) for (B) where a(28) = 258 follows from the witness
and (A), a(1..29) for (C), a(1..30) for (D). To remove even this dependence, every claim was also re-run with no
table at all (R4 off): same verdict (cross-checks).

Dominance pruning and a packing bound exist in the code (flags `M`, `P`) but are **off** in every run reported
here except the broken-variant tests.

### Parallel split

All threads walk the same deterministic tree down to depth 8 (the *frontier*); frontier node number i is
searched only by the thread holding ticket i, tickets being drawn from one atomic counter, so each frontier node
is searched exactly once. The program prints the number of frontier nodes seen in a separate counting pass and
the number searched: they are equal in every run (`frontier=… done=…`). Node counts do not depend on the
number of threads or on the split depth (k = 24, N = 199: 565,401 nodes with 1 thread and split depth 0, and with
8 threads and split depth 6 or 10; k = 26, N = 230: 2,603,684 nodes with 1 thread and with 8 threads at split
depth 8; (A): identical count at split depth 8 and 10, see cross-checks), which also shows that the traversal
is deterministic.

## Controls that must pass

All in `logs/validate_all.txt` (driver `code/validate.py`; every FOUND set is re-checked in Python, independent
of the C code): **495 cases, 0 failures**, 355 s wall on 8 cores.

- Brute force (`code/brute.c`, all 2^(N+1) subsets) gives q(N) for N = 0..30 (`logs/brute.txt`, 5.4 s).
  For each N, bb must return FOUND with K = q(N) and NONE with K = q(N) − 1. These values reproduce
  a(1..7) = 1, 4, 6, 11, 14, 20, 25.
- All 27 known values: FOUND at (a(k), k) and NONE at (a(k) + 1, k), k = 1..27.
- The whole q table implied by the known values: for every N = 1..247, FOUND at K = q(N) and NONE at K = q(N) − 1.

Single-thread cost of the hardest control of each k, (a(k)+1, k), NONE:

| k | N | nodes | s |
|---|---|---|---|
| 18 | 122 | 3,933 | 0.13 |
| 20 | 145 | 24,867 | 0.9 |
| 22 | 170 | 100,982 | 4.3 |
| 23 | 188 | 215,719 | 15 |
| 24 | 199 | 565,401 | 28 |
| 25 | 219 | 894,646 | 50 |
| 26 | 230 | 2,603,684 | 151 |
| 27 | 248 | 4,775,656 | 297 |

## Controls that must fail: deliberately broken variants

Flag `b<n>` plants one bug. Each variant was run on the brute-force cases (N ≤ 30) and the known values k ≤ 24,
both directions (94 cases). Every variant is caught (`logs/broken_summary.txt`, `logs/broken_b*.txt`):

| variant | planted bug | failures / 94 |
|---|---|---|
| b1 | square 49 missing from the model | 14 (e.g. (55, 11) reported NONE) |
| b2 | packing bound off by one (prune when packing ≥ r) | 48 |
| b3 | prefix bound uses q(e) instead of q(e − 1) | 26 (e.g. (3, 2) NONE) |
| b4 | branching skips the last candidate | 2 ((90, 15) and (98, 16) NONE) |
| b5 | counting bound prunes on equality | 48 |
| b6 | dominance by candidates already excluded | 10 (e.g. (2, 2) NONE) |
| b7 | weighted bound prunes on equality | 48 |
| b8 | fixing removes on equality | 48 |

b4 is the instructive one: an incomplete branching is only caught by the FOUND-direction controls, and only in
2 of 94 cases, which is why the full q table (N ≤ 247, both directions) was also run with the real program.

## Cost estimate before (C) and (D), and actual cost

Growth of the hardest control per k was ×1.6–×2.9 (table above); (A) and (B) then took 13.3 M and 17.6 M nodes.
Before launching I estimated (C) at 23–53 M nodes (≤ 10 min on 8 threads) and (D) at 70–160 M nodes
(≤ 30 min). Actual: (C) 53.3 M nodes, 499 s; (D) 79.9 M nodes, 958 s. So (D) was completed in full; nothing is
left unfinished.

## Approaches tried and dropped

- SAT (`code/encode.py`: one clause per x, sequential counter for |D| ≤ K, prefix caps) with CaDiCaL:
  k = 14 UNSAT in 2.6 s, k = 18 in 857 s, k = 20 not finished in 900 s. Dropped.
- First branch and bound with only R1, packing and dominance: 7.3 M nodes / 21 s for k = 20; extrapolated to
  days for k = 30. R2 + R3 cut the tree by 100× or more.

## What worried me, and how it was handled

1. *Dependence on earlier values a(j)*: R4 is only as sound as the table. Handled by re-deriving a(1..27) and by
   re-running all four claims with no table (see cross-checks): the verdicts do not depend on R4.
2. *Completeness of the branching*: b4 shows how weakly a missing branch is detected. Handled by the
   495-case control (every N ≤ 247 both directions) and by re-running with other branching orders (flags `T`, `O`),
   which build different trees.
3. *Rounding*: none; all bounds use integers.
4. *Binary versions*: `code/bb_v1.c` was used for the control suite and for (A), (B), (C); `code/bb.c` adds only a
   progress line (flag `p`) and was used for (D), the broken variants and the cross-checks. Both give identical node
   counts (k = 26: 2,603,684).
5. Problem statement: the search takes D ⊆ [0, N], exactly as defined; elements above N could not help anyway.

## Files

- `code/bb.c` (final), `code/bb_v1.c` (version for the controls and (A)–(C)), `code/brute.c`, `code/validate.py`,
  `code/check_witness.py`, `code/check_witness.awk`, `code/corrupt_witnesses.py`, `code/broken_suite.sh`,
  `code/crosscheck.sh`, `code/crosscheck2.sh`, `code/encode.py` (dropped SAT approach).
- `logs/`: all outputs named above; the tables given to the program are `review/data/known_values.txt` for (A) and
  `logs/tables/table_upto28.txt`, `table_upto29.txt`, `table_upto30.txt` for (B), (C), (D).
- Total compute: about 1 h 40 min wall on 8 cores (controls 6 min, main runs 29 min, cross-checks 58 min,
  broken variants 3 min), plus development runs.
- Build: `gcc -O3 -march=native -pthread -o bb bb.c`. Run: `./bb N K threads split_depth table|- flags`
  (flags: `x` default; `T`, `O`, `F` (no fixing), `K` (no caps), `Q` (no prefix bound), `L` (no weighted bound),
  `p<n>` progress).

OVERALL: NO REFUTATION FOUND
