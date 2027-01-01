# Erdős #33, finite square completion: program 1

Program 1 of two independent programs for the finite version of Erdős problem #33.
It is a set-cover branch and bound: it branches on the uncovered point with the fewest candidate shifts, keeps only non-dominated candidates ordered by coverage, forbids failed shifts in later sibling branches, and prunes with a capacity bound and two integer LP dual bounds.
The search is split into independent pieces that run on several threads, one checkpoint file per finished piece.
A Python summary script re-checks the top of the tree independently and adds up the pieces.

Status (2027-01-01): every control passes, including all 27 known values of a(k).
All 8 deliberately broken builds are caught.
The target runs are reported in `../README.md`.
Sampled estimates, in CPU-seconds and at 94 % parallel efficiency on 8 threads:

| target | instance | CPU-seconds | wall time on 8 threads |
|---|---|---|---|
| 1 | k = 28, N = 259 | ~1 100 | ~2.4 min |
| 2 | k = 29, N = 281 | ~1 600 | ~3.6 min |
| 3 | k = 30, N = 294 | ~5 300 | ~12 min |
| 4 | k = 31, N = 318 | ~8 900 | ~20 min |

Targets 1–3 together come to about 18 minutes of wall time.

## 1. The problem and what the program decides

S = {m² : m ≥ 0}, P = [0, N].
q(N) = min{|D| : D ⊆ P, P ⊆ D + S} and a(k) = max{N : q(N) ≤ k}.

The program decides **Cover(N, k)**: is there a D ⊆ P with |D| ≤ k and P ⊆ D + S?
It answers either `INFEASIBLE` (q(N) > k) or `COVERS <set>` (q(N) ≤ k, with a set that is checked point by point).

*At most k versus exactly k.* The search looks for |D| ≤ k.
This is equivalent to |D| = k whenever k ≤ N + 1: if D covers and |D| < k, adding any k − |D| other elements of P keeps a cover of size exactly k.
Every instance used here has k ≤ N + 1.

*From Cover to a(k).* q is non-decreasing (method note: a cover of [0, N] restricted to [0, N − 1] covers [0, N − 1]).
So a(k) = N is equivalent to Cover(N, k) true and Cover(N + 1, k) false, and the controls test both sides.
The targets are Cover(259, 28), Cover(281, 29) and Cover(294, 30), expected `INFEASIBLE`.

## 2. Notation

For d ∈ P, cov(d) = (d + S) ∩ P = {d + j² ≤ N}.
For x ∈ P, cand(x) = {x − m² : m ≥ 0, m² ≤ x}.
For d, x ∈ P, **x ∈ cov(d) ⟺ d ∈ cand(x)**: both say x = d + m² for some m ≥ 0.
So cand(x) is exactly the set of shifts that cover x.
|cand(x)| = ⌊√x⌋ + 1 and |cov(d)| = ⌊√(N − d)⌋ + 1, both at most 20 for N ≤ 383, which is the largest N the 384-bit sets allow.

A **node** is a pair ν = (A, F). A ⊆ P is the list of chosen elements (`D=` in files). F ⊆ P is the set of forbidden shifts (`F=`).
Its uncovered set is U = P \ ⋃_{a∈A} cov(a) and its budget is r = k − |A|.

A **completion** of ν is a set E ⊆ P \ F with |E| ≤ r and U ⊆ ⋃_{e∈E} cov(e).
Then A ∪ E is a cover of P of size ≤ k.
A node is **dead** if it has no completion.

The root is (∅, ∅). Its completions are exactly the covers of size ≤ k, so **the root is dead ⟺ q(N) > k**.

For a node let c(d) = |cov(d) ∩ U| if d ∉ F, and c(d) = 0 if d ∈ F (the array `cnt`).
Let hi = max U. Then:

- for d > hi, cov(d) ∩ U = ∅, because cov(d) ⊆ [d, N];
- for x ∈ U and d ∈ cand(x) \ F, c(d) ≥ 1, because x ∈ cov(d) ∩ U.

So the allowed candidates of an uncovered point x are exactly {d ∈ cand(x) : c(d) > 0}.
This is how the code tests "allowed" throughout, and c is computed for every d ∈ [0, hi].

## 3. The search

`Searcher::dfs` evaluates a node (`evaluate`) and applies the first rule that fires, in this order:

| rule | condition | effect |
|---|---|---|
| R1 solved | U = ∅ | report A as a cover; the program checks it point by point |
| R2 budget | r ≤ 0 and U ≠ ∅ | dead |
| R3 no candidate | some x ∈ U has no allowed candidate | dead |
| R4 capacity | sum of the r largest c(d) < \|U\| | dead |
| R5a greedy LP dual | integer dual weights w, scale L = 2²⁰, with Σw > r·L | dead |
| R5b weights LP dual | integer dual weights from multiplicative weights, scale L = max load, with Σw > r·L | dead |
| R6 branch | otherwise | children as below |

**Branching point (minimum remaining values).**
The uncovered point x with the fewest allowed candidates.
Ties go to the point whose best candidate covers the most uncovered points, then to the largest x.

**Candidates.**
C = allowed candidates of x. Candidate c′ *dominates* c when cov(c) ∩ U ⊆ cov(c′) ∩ U and either c(c′) > c(c), or c(c′) = c(c) and c′ < c.
K is the set of non-dominated candidates and R = C \ K the dominated ones.
K is sorted by c(·) descending (most coverage first), then by value.

**Children.**
Child i chooses c_i and forbids R together with c_1, …, c_{i−1}:
ν_i = (A ∪ {c_i}, F ∪ R ∪ {c_1, …, c_{i−1}}).

**R5a, greedy dual.**
Every allowed shift d ≤ hi gets a slack s(d) = 2²⁰.
The uncovered points are processed in increasing order of their best coverage.
Each point takes a fair share y = min over its allowed shifts of ⌊s(d)·⌊2³²/rem(d)⌋/2³²⌋, where rem(d) is the number of still unprocessed uncovered points of cov(d).
Every allowed shift of the point then loses y of its slack.
A second pass, in the same order, raises each point by the minimum remaining slack of its allowed shifts.

**R5b, multiplicative weights.**
This is a Garg–Könemann style packing iteration, in integers.
Each allowed shift d has a load ℓ(d), and each point a price Σ_{allowed d ∋ x} 2^{ℓ(d)}.
Each step gives one unit (a "hit") to the point with the smallest price, and raises the load of each of its allowed shifts by one.
After m, 2m, 4m and 8m steps (m = |U|), the scale is L = max ℓ.
An augmentation pass then gives each point the minimum of L − ℓ(d) over its allowed shifts, and subtracts it, exactly as in R5a.
The bound is tested each time, and the iteration stops once a load reaches 56.

The prices and the fair shares only steer where weight goes. Correctness does not depend on them (Section 4, R5).

The dual bounds decide almost all pruning.
A design experiment justified adding R5b. Its code is not part of the deliverable, and it used floating point only to measure.
It took 800 branching nodes sampled from the k = 21 search, all nodes the greedy dual could not prune, and solved their LP exactly:

- the exact LP optimum was on average 1.25 above the greedy dual, and 0.18 above the multiplicative-weights dual with 8m rounds;
- the exact LP would have pruned 773 of the 800 nodes, and R5b prunes 756.

For k = 21–23, adding R5b made the tree 16–21 times smaller and the running time 1.8–2.3 times shorter.

## 4. Proof that the search is exhaustive

**Claim.** If the program reports `INFEASIBLE` for (N, k), then q(N) > k. If it reports `COVERS D`, then D covers P and |D| ≤ k; both the program and the summary script check this point by point.

The search tree is finite: every child has one more chosen element, and a node with r ≤ 0 is a leaf, so the depth is at most k + 1.
By induction from the leaves upward, it is enough to show two things:

- each leaf rule R2–R5 fires only on a dead node;
- R6 has this property: if every child is dead, the parent is dead.

Then the root is dead, which is q(N) > k (Section 2).
The rules use no special fact about small points, but the facts listed in the method note hold and the search rediscovers them.

- 0 = d + m² with d, m² ≥ 0 forces d = 0, so every cover contains 0. Since cand(0) = {0}, the search picks point 0 first and branches with a single child.
- cand(2) = {2, 1} and cand(3) = {3, 2}.
- |cov(d)| = ⌊√(N − d)⌋ + 1 (Section 2) bounds c(d).
- LP duality is the lemma in R5 below.

**R1.** U = ∅ means A covers P, and |A| ≤ k because R2 did not fire at any ancestor.

**R2.** If r ≤ 0, a completion has |E| ≤ 0, so E = ∅, which covers nothing. Since U ≠ ∅, the node is dead.

**R3.** Let x ∈ U with no d ∈ cand(x) such that c(d) > 0. By Section 2 this means cand(x) ⊆ F.
A completion must contain some e with x ∈ cov(e), that is e ∈ cand(x) ⊆ F, which is impossible.

**R4.** Let E be a completion. Each point of U lies in some cov(e) ∩ U, so |U| ≤ Σ_{e∈E} c(e).
E consists of at most r distinct elements of P \ F. So that sum is at most the sum of the r largest values of c over P \ F, where values for d > hi are 0.
The code computes this from a histogram of c(d), d ∈ [0, hi], whose values are between 0 and 20.
If the sum is < |U|, the node is dead.

**R5, LP duality in integers.**
*Lemma.* Let w: U → ℤ≥0 and L ∈ ℤ≥1 satisfy Σ_{x ∈ cov(d) ∩ U} w(x) ≤ L for every d ∈ P \ F. Then every completion E has L·|E| ≥ Σ_{x∈U} w(x).
*Proof.* Every x ∈ U lies in at least one cov(e), e ∈ E, and weights are ≥ 0. So Σ_{x∈U} w(x) ≤ Σ_{e∈E} Σ_{x ∈ cov(e)∩U} w(x) ≤ |E|·L. ∎
So if Σw > r·L, no completion has |E| ≤ r and the node is dead. The comparison is in 64-bit integers.
It remains to show that both constructions satisfy the hypothesis:

- **R5a.** For d ∈ [0, hi] \ F, the slack satisfies s(d) = L − Σ_{x ∈ cov(d) ∩ U, processed} w(x).
  This holds because a point x lowers s(d) exactly when d ∈ cand(x) \ F, that is exactly when x ∈ cov(d) ∩ U.
  Every increment y of a point is at most the current slack of each of its allowed shifts: ⌊2³²/rem⌋ ≤ 2³² gives ⌊s·⌊2³²/rem⌋/2³²⌋ ≤ s, and the second pass uses the minimum slack itself.
  Hence s(d) ≥ 0 throughout, and the hypothesis holds for d ≤ hi. For d > hi it is trivial.
  rem(d) ≥ 1 whenever it is used, since the point being processed is itself an unprocessed point of cov(d) ∩ U.
  Ranges: s ≤ 2²⁰ and ⌊2³²/rem⌋ ≤ 2³², so the product is < 2⁵³. Σw < 2·384·2²⁰ < 2³⁰.
- **R5b.** The rows are all d ≤ hi with c(d) > 0, that is every allowed shift that meets U, and each point's row list is its full list of allowed candidates.
  Each hit on x raises ℓ(d) by one for exactly the allowed d ∋ x, so ℓ(d) = Σ_{x ∈ cov(d)∩U} h(x).
  At least m ≥ 1 hits are made before the first test, so L = max ℓ ≥ 1.
  The augmentation keeps σ(d) = L − ℓ(d) − Σ v(x) ≥ 0, with the sum over the points of cov(d) ∩ U, because v(x) is the minimum of σ over the rows of x.
  So with w = h + v, Σ_{x ∈ cov(d)∩U} w(x) = L − σ(d) ≤ L for every allowed d. The hypothesis holds, and the lemma applies with this L.
  Ranges: hits stop once a load reaches 56, so every term 2^ℓ added to a price is ≤ 2⁵⁵, and a price is < 20·2⁵⁶ < 2⁶¹.

**R6, branching with forbidding and dominance.**
Let ν = (A, F) with U ≠ ∅ and r ≥ 1, and let x ∈ U be any uncovered point. The MRV choice only affects speed.
Let C = cand(x) \ F, which is non-empty because R3 did not fire, and let V(c) = cov(c) ∩ U.

*Dominance is a strict partial order.*
It is irreflexive, since c ≻ c would need c(c) > c(c) or c < c.
It is transitive: if c″ ≻ c′ ≻ c, then V(c) ⊆ V(c′) ⊆ V(c″) and c(c″) ≥ c(c′) ≥ c(c). If either inequality is strict, c(c″) > c(c). Otherwise all three are equal and c″ < c′ < c.
So every c ∈ C has a maximal element above it, or is maximal itself. The maximal elements are exactly K.
So there is a map φ: C → K with V(c) ⊆ V(φ(c)), and φ(c) = c on K. In particular K ≠ ∅.

*Lemma.* If ν has a completion, some child ν_i has a completion.
*Proof.* Let E be a completion of ν, and let E′ = (E \ R) ∪ {φ(e) : e ∈ E ∩ R}.

1. |E′| ≤ |E| ≤ r.
2. E′ ∩ F = ∅: elements of E avoid F, and φ(e) ∈ K ⊆ C avoids F.
3. E′ covers U: if u ∈ U lies in cov(e) with e ∈ E ∩ R, then u ∈ V(e) ⊆ V(φ(e)).
4. E′ ∩ R = ∅.

Some e′ ∈ E′ covers x, so e′ ∈ cand(x) \ F = C, and e′ ∉ R, so e′ ∈ K.
Let i be the least index with c_i ∈ E′, and let E_i = E′ \ {c_i}. Then:

- c_i ∉ A, otherwise x would be covered. So the budget of ν_i is r − 1 ≥ |E_i|.
- E_i avoids F ∪ R ∪ {c_1, …, c_{i−1}}, by (2), (4) and the minimality of i.
- Every u ∈ U \ cov(c_i) is covered by some element of E′ other than c_i, that is by an element of E_i.

So E_i is a completion of ν_i. ∎

Contrapositive: if every child is dead, ν is dead. This covers both forbidding rules: failed siblings are forbidden in later siblings, and dominated candidates are forbidden in all children.

**Splitting does not change the tree.**
The splitter (`sqcover split`) runs the same `evaluate` on the top of the tree.
Nodes with |A| < depth become manifest records: `INTERNAL` (branched by R6), `CLOSED` (R2–R5, with a certificate) or `COVER`.
Each node with |A| = depth becomes a `PIECE` record.
A worker (`sqcover run`) runs the same `dfs` from a piece's (A, F).
So the union of the top tree and the piece subtrees is exactly the single-thread tree.
The control in Section 6.4 confirms this: the total node count is the same for split depths 1, 5, 9 and 12 as for a single-thread run.

**Integers only.** Every verdict uses integer arithmetic: bit sets, counts, 64-bit sums and products with the ranges above. No floating point appears in the program except in timing output.

## 5. Pieces, checkpoints and the summary script

- `sqcover split N K DEPTH manifest.txt` writes the top tree in depth-first pre-order, one record per line.
  It goes to a temporary file, is fsynced, then renamed.
  - Each record carries its path (`r.0.2…`, child indices), D and F.
  - `INTERNAL` records add the branching point, the kept candidates in order and the dominated ones.
  - `CLOSED` records add the rule, and for R5 the integer weights and the scale.
  - `PIECE` records have consecutive ids.
  - An `END` line gives the record, piece and top-node counts.
- `sqcover run manifest.txt piecedir THREADS`: each thread takes the next unfinished piece and writes `piecedir/p<id>.txt` as a `.tmp` file, then renames it.
  The file holds id, N, K, path, D, F, status, node count, seconds and, if found, the cover.
  - On restart, a piece is skipped only if its file is a complete line with the right id, D, F, a status and a node count. Anything else is redone.
  - A cover stops all threads. It is checked point by point before it is written.
  - Pieces are not fsynced one by one: fsync cost about 0.1 s per file on the server. A file cut short by a crash fails the validity test and is recomputed.
- `summary.py manifest.txt piecedir` streams the manifest and checks, with its own Python code (it shares nothing with the C++ program):
  1. **Tree shape, no gaps.** The first record is the root with D = F = ∅. Every later record is exactly the next expected child of the innermost open `INTERNAL` node. At the end no `INTERNAL` node has missing children. Record, piece and top-node counts match `END`.
  2. **Branchings are complete.** The branching point is uncovered. Kept and dominated candidates are disjoint, and together equal cand(x) \ F, recomputed. Every dominated candidate d has a kept one d′ with cov(d) ∩ U ⊆ cov(d′) ∩ U.
  3. **Children follow from the parent.** D_i = D + [c_i] and F_i = F ∪ dominated ∪ {c_1..c_{i−1}}, compared exactly.
  4. **Leaf certificates.**
     - budget: |D| = K and U ≠ ∅.
     - no candidate: cand(x) ⊆ F.
     - capacity: recomputed.
     - LP: for every d ∈ P \ F, the weights over cov(d) ∩ U sum to at most the scale, and the total exceeds (K − |D|)·scale.
  5. **Pieces.** Each piece has |D| = depth and a result file whose id, N, K, path, D and F match. Every reported cover is re-checked point by point.
  6. **Output.** The last line is `RESULT k=K N=N INFEASIBLE nodes=<top + Σ pieces>`, `RESULT … COVERS <set>`, `RESULT … INCOMPLETE missing=<m> of <P>`, or `RESULT INVALID <reason>`.

What the summary cannot re-check is the inside of each piece. That is what the controls and program 2 are for.

## 6. Controls and results

`tests/controls.sh quick|target|full` needs a flat directory holding the binaries and `summary.py`, as in `job/`. `tests/mutants.py` builds the broken versions.
Outputs are in `tests/out/`. All runs were on the server (AMD EPYC 7502P, g++ 13, `-O3 -march=native`), with 6 threads pinned to cores 16–21 at nice 19.

### 6.1 Brute force, N ≤ 40 (passes)
`tests/brute.c` is a separate, plain enumeration. For each N and s = 0, 1, 2, … it tries every subset of [0, N] of size ≤ s with 64-bit masks and no pruning, and stops at the first s that covers.
`sqcover qtable 40` computes q(N) with the branch and bound.
Both give q(0..40) = 1,1,2,2,2,3,3,4,4,4,4,4,5,5,5,6,6,6,6,6,6,7,7,7,7,7,8,8,8,8,8,8,8,8,9,9,9,9,9,9,9, and every set either reports is checked by `summary.py check`.

### 6.2 The 27 known values (passes)
For each k ≤ 27 the program finds a cover of size k of [0, a(k)], checked by both checkers, and proves [0, a(k) + 1] infeasible.
k ≤ 22 runs single-threaded (`solve`); k = 23–27 go through split, run and summary with 6 threads.
Node counts of the infeasibility proofs (`tests/out/controls_full.txt`):

| k | N = a(k)+1 | nodes | k | N = a(k)+1 | nodes |
|---|---|---|---|---|---|
| 1 | 2 | 1 | 15 | 91 | 1 142 |
| 2 | 5 | 1 | 16 | 99 | 1 512 |
| 3 | 7 | 1 | 17 | 114 | 2 725 |
| 4 | 12 | 1 | 18 | 122 | 4 158 |
| 5 | 15 | 2 | 19 | 135 | 14 576 |
| 6 | 21 | 7 | 20 | 145 | 26 420 |
| 7 | 26 | 10 | 21 | 161 | 46 099 |
| 8 | 34 | 7 | 22 | 170 | 100 789 |
| 9 | 41 | 26 | 23 | 188 | 209 751 |
| 10 | 47 | 23 | 24 | 199 | 533 008 |
| 11 | 56 | 71 | 25 | 219 | 762 809 |
| 12 | 62 | 113 | 26 | 230 | 2 215 297 |
| 13 | 71 | 370 | 27 | 248 | 4 034 919 |
| 14 | 79 | 408 |  |  |  |

### 6.3 Witnesses (passes)
The five sets in `witnesses.txt` (k = 27…31) are accepted by `sqcover check` and by `summary.py check`.
For each witness, two variants must fail, and both checkers reject both:

- the set without its last element;
- the set checked against N + 1.

### 6.4 Splitting and summary (passes)
- Split depths 1, 5, 9 and 12 for (N, k) = (161, 21) all give `INFEASIBLE nodes=46099`, the single-thread count. Depth 12 includes 28 949 `CLOSED` records whose certificates the summary verified.
- Tampering that must be detected:

| tampering | result |
|---|---|
| a piece file deleted | `INCOMPLETE missing=1 of 5821` |
| a `PIECE` record removed from the manifest | `INVALID expected child …5, got …1` |
| last kept candidate removed from a branching | `INVALID r.0: candidates of point 3 incomplete` |
| one LP weight inflated | `INVALID lp constraint of shift 7 violated` |
| a dominated candidate moved into the kept list | `INVALID F of … does not follow from its parent` |
| the cover in a `COVERS` piece file shortened | `INVALID … point 194 uncovered` |

  The intact run gives `INFEASIBLE`. k = 26, N = 229 through pieces gives `COVERS`.
- Resume (`tests/out/resume_test.txt`): `job/run.sh` was killed by process group during k = 27, with 7162 of 14 666 pieces done and 5 `.tmp` files left.
  On relaunch it re-split, found the manifest byte-identical, ran only the 7504 missing pieces, and ended with `INFEASIBLE nodes=4034919`, the same count as the uninterrupted run.

### 6.5 Broken builds (all caught)
`tests/mutants.py` makes a copy of `sqcover.cpp` with one textual change, builds it, and runs `controls.sh quick` (brute force N ≤ 40, witnesses, known values k ≤ 20).
The control must fail. Results (`tests/out/mutants.txt`):

| broken build | change | caught by (first failing control; number of failing controls) |
|---|---|---|
| `lp-budget-off-by-one` | multiplicative-weights dual tested against r − 1 instead of r | q(0) = 2 instead of 1 against brute force; 21 |
| `greedy-dual-skips-own-shift` | the greedy dual's second pass leaves out the shift d = x (the first candidate of x) when it takes the minimum slack, so weights can break that shift's constraint | q(0) = 2, q(2) = 5 against brute force; 21 |
| `capacity-off-by-one` | capacity bound prunes when the r largest coverages sum to exactly \|U\| | q table never completes, because feasible instances are cut (timeout); 21 |
| `last-candidate-skipped` | last kept candidate of every branching never tried | q table never completes; 21 |
| `dominance-without-subset` | a candidate is dropped whenever another one covers more uncovered points, without the subset test | q(14) = 6 instead of 5 against brute force; 15 |
| `dominance-ties-drop-all` | candidates with equal uncovered coverage dominate each other, so the whole class is dropped | q table never completes; 3 |
| `forbid-later-siblings` | each child also forbids the candidates after it, not only those before it | q(14) = 6 instead of 5 against brute force; 10 |
| `square-shift-missing` | cand(x) omits the shift x − m² with m² = x | q table never completes; 21 |

One mutation tried first, a dominance test with the subset reversed, was *not* caught.
Inspection shows that it is not a bug. With the subset reversed, strict dominance can never fire: a subset cannot have a larger count.
Only the equal-coverage tie rule remains, which is sound. So that build is correct but prunes less, and it was replaced by the genuinely wrong rule `dominance-without-subset`.

## 7. Rates and cost estimate

Measured with the final binary, 6 threads, split depth 10 (about 14 700 pieces):

| instance | nodes | wall (6 threads) | CPU seconds | nodes/s/thread | largest piece |
|---|---|---|---|---|---|
| k = 26, N = 230 | 2 215 297 | 31.2 s | 175.5 | 12 600 | 3 832 nodes |
| k = 27, N = 248 | 4 034 919 | 63.0 s | 363.6 | 11 100 | 9 864 nodes |

Per-thread speed falls slowly with N, because the dual bounds cost more per node on larger uncovered sets.
Parallel efficiency on 6 threads is 94–96 % (wall time against CPU/6).
The tree grows about 2.05 times per unit of k from k = 20 to 27 (26 420 → 4 034 919 nodes), unevenly: ×1.4 from 24 to 25, ×2.9 from 25 to 26 and ×1.8 from 26 to 27.
The estimates below continue the pattern: ×2.7, ×1.3, ×3.1 and ×1.45 for k = 28, 29, 30 and 31.

**Estimates for the targets.**
For each target the top tree was split at depth 10. 500 pieces chosen uniformly at random (seed 1) were run completely with `sqcover sample`, and `tests/estimate.py` extrapolates the mean to all pieces (finite-population standard error).
The same procedure on k = 26 and 27, whose totals are known, checks the estimator:

| instance | pieces | estimated nodes (± 1 s.e.) | estimated CPU s (± 1 s.e.) | nodes/s/thread | largest sampled piece | wall time, 8 threads |
|---|---|---|---|---|---|---|
| check: k = 26, N = 230 | 14 794 | 2.22e6 ± 0.09e6 (true 2.215e6) | 180 ± 6 (true 175.5) | 12 300 | 1 220 nodes | 0.4 min |
| check: k = 27, N = 248 | 14 666 | 4.36e6 ± 0.21e6 (true 4.035e6) | 389 ± 15 (true 363.6) | 11 200 | 3 127 nodes | 0.9 min |
| **target 1**: k = 28, N = 259 | 14 746 | 1.09e7 ± 0.04e7 | 1 062 ± 36 | 10 300 | 5 588 nodes, 0.5 s | 2.4 min |
| **target 2**: k = 29, N = 281 | 14 649 | 1.41e7 ± 0.06e7 | 1 623 ± 59 | 8 700 | 11 846 nodes, 1.1 s | 3.6 min |
| **target 3**: k = 30, N = 294 | 14 792 | 4.31e7 ± 0.16e7 | 5 320 ± 180 | 8 100 | 21 931 nodes, 2.3 s | 11.8 min |
| target 4: k = 31, N = 318 | 14 630 | 6.24e7 ± 0.24e7 | 8 885 ± 310 | 7 000 | 31 177 nodes, 4.0 s | 19.7 min |

The wall-time column is CPU/8/0.94. The raw samples are in `tests/out/samples/` and the estimator output in `tests/out/estimates.txt`.
No sampled piece of any target found a cover.

A sample is 500 of about 14 700 pieces (3.4 %), so none of the targets was run in full; the samples of targets 1–4 cost about 10 CPU-minutes.
The ± values are one standard error of the sample mean.
On k = 27 the estimate was 1.6 standard errors high.
Piece sizes have a moderate tail: on k = 26 and 27 the largest piece was 25–36 times the mean. A rare large piece that the sample missed could add something, so reading the estimates as accurate to within ±30 % is prudent.

**Cost of targets 1–3 on 8 threads:** about 8 000 CPU-seconds, that is **about 18 minutes of wall time**, plus about 1.5 minutes of controls.
Target 4 would add about 20 minutes.
The largest sampled piece of target 3 took 2.3 s. With about 14 800 pieces per target, load balance and checkpoint granularity are not a concern.

## 8. How to run

Run `bash run.sh` inside a copy of `job/`.

`run.sh` does the following:

1. Compiles `sqcover` and `brute`.
2. Runs `controls.sh target`, about 1.5 minutes. It covers brute force N ≤ 40, witnesses, known values k ≤ 24 (k ≤ 22 single-threaded, 23–24 through pieces), split invariance and the summary tampering tests. If any control fails it stops.
3. For each target in `TARGETS` (default `259:28 281:29 294:30 318:31`, in that order):
   - splits at depth `DEPTH` (default 10);
   - runs the pieces with `THREADS` threads (default 8) in `out/k<k>_n<N>_pieces/`;
   - runs the summary into `out/k<k>_n<N>_summary.txt`;
   - re-checks any cover with both checkers;
   - updates `out/summary.txt`.

   A target already decided is skipped. On a restart an existing manifest must be byte-identical to a fresh split, or the script refuses to resume. A cover found for a target ends that target and moves on to the next.
4. Writes `out/summary.txt`, whose last lines are the `RESULT` lines. `out/progress.log` holds time stamps.

Environment variables: `THREADS`, `DEPTH`, `TARGETS`. To add target 4 later, use `TARGETS="259:28 281:29 294:30 318:31"`.
Running `run.sh` again in the same folder resumes: `out/` is kept.
Memory use is a few megabytes.

## 9. Files

- `src/sqcover.cpp`: the program. Subcommands are `check`, `solve`, `qtable`, `split`, `run` and `sample`.
- `src/summary.py`: the summary and independent checker (`summary.py MANIFEST PIECEDIR`, `summary.py check N K SET`).
- `tests/brute.c`: plain enumeration for q(N), N ≤ 62.
- `tests/controls.sh`: the controls.
- `tests/mutants.py`: broken builds.
- `tests/estimate.py`: sampling estimator.
- `tests/known_values.txt`, `tests/witnesses.txt`: copies of `../data/`.
- `tests/out/`: outputs of the controls, mutants, resume test and estimates.
- `job/`: `run.sh` plus byte-identical copies of `sqcover.cpp`, `summary.py`, `brute.c`, `controls.sh`, `known_values.txt` and `witnesses.txt`.
