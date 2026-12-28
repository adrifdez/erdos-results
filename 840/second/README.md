# Second program: largest sumset of a k-subset of an interval

This folder computes, for k = 10, 11, 12, 13 and every diameter D from k − 1 to G(k),

    g(k, D) = max { |A + A| : A ⊆ {0, …, D}, |A| = k, 0 ∈ A, D ∈ A },

one witness per D, and the exact number of maximizers for every D (a set and its reflection D − A are
counted separately). It was written from `../SPEC.md` alone, without looking at the first program or
its numbers.

## Files

| file | role |
| --- | --- |
| `sumset_extremal.cpp` | the search (C++17, threads, checkpoints) |
| `brute.py` | independent exhaustive enumeration of all k-subsets, and comparison with the search output |
| `check_published.py` | checks the output against the published values in SPEC.md, saturation at G(k) + 1, every witness and the file layout |
| `run.sh` | the full job: compile, search k = 2..13, check, brute-force comparison |
| `logs/brute_compare/` | brute-force comparison logs of the development run (314 cells) |
| `logs/controls.log` | the two controls that must fail, and did |
| `logs/dev_cells.log` | per-cell log (passes, tasks, nodes, seconds) of the development run: k = 2..12 complete, k = 13 for D = 12..90 |
| `logs/k13_samples.log` | single-cell timings of k = 13 at D = 97, 98, 104, 105, 106 |
| `logs/run_sh_test/` | logs of `LAST_MARKS=12 ./run.sh`, the test of the job script |
| `dev/` | development results with the same search code: `k10.txt`, `k11.txt`, `k12.txt` and their thresholds complete, `k13_D12-90.txt` (D = 12..90) and `k13_sampled.txt` (D = 97, 98, 104, 105, 106). The full run regenerates all of this in `out/` |

## Output

`out/k{k}.txt`, one line per D, sorted by D, in the SPEC format

    D g witness a_1 a_2 … a_k count

where `witness` is the literal word, `a_1 < … < a_k` is the lexicographically smallest maximizer, and
`count` is the number of maximizers with exactly this diameter, both orientations counted. The count
is computed for every D, not only at the thresholds. `summary/thresholds_k{k}.txt` has one line per
value v taken by s(k, ·): `v n count`, with n the least n such that s(k, n) ≥ v and `count` the number
of maximizers at that threshold (sets in {0, …, n − 1} with min 0 and max n − 1; at a threshold every
maximizer has diameter exactly n − 1, because a smaller diameter would give s(k, n − 1) ≥ v).

## Method

Write loss(X) = C(|X| + 1, 2) − |X + X|: the number of pairs {a, b} ⊆ X (a = b allowed) minus the
number of distinct sums. Then |A + A| = C(k + 1, 2) − loss(A), so maximizing |A + A| is minimizing the
loss, and a Sidon set (Golomb ruler) is a set of loss 0. Loss is translation invariant.

### Order of the search: from both ends inwards

With A = {0 = a_1 < a_2 < … < a_k = D}, the marks are chosen in the order
a_2, a_{k−1}, a_3, a_{k−2}, … (left, right, left, …). A node of the search is therefore

* K = L ∪ R, the marks already placed, where L = {a_1, …, a_i} is an initial segment and
  R = {a_{k−j+1}, …, a_k} a final one;
* l = max L, r = min R, and the m = k − i − j marks still to be placed, which all lie in the gap
  (l, r).

A left step chooses the smallest unplaced mark, a right step the largest. Each set A corresponds to
exactly one path from the root, since the order in which its marks are chosen is fixed by A.

Reflection symmetry: A ↦ D − A preserves |A + A|. The search only enumerates sets with
a_2 ≤ D − a_{k−1} (the second step is restricted to a_{k−1} ≤ D − a_2; for k = 3, to a_2 ≤ D/2). A set
with a_2 < D − a_{k−1} is counted with weight 2, since its reflection A' = D − A has
a_2' = D − a_{k−1} and a_{k−1}' = D − a_2, so a_2' > a_2 = D − a_{k−1}', and A' is not enumerated (for
k = 4 the second step is the last one and the restriction is applied there); a set with
a_2 = D − a_{k−1} is counted with weight 1, since its
reflection satisfies the same equality and is enumerated by itself (or is the same set). So the
weighted count is exactly the number of maximizers, both orientations included. The lexicographically
smallest maximizer is always enumerated (if it had a_2 > D − a_{k−1}, its reflection would be
lexicographically smaller), so the witness is the lexicographically smallest maximizer overall.

### Collision counts (the repeated-difference view)

For a node with placed set K and S = K + K, define for each position x in the gap

    c(x) = |((x + K) ∪ {2x}) ∩ S|.

Since x + a = b + d is the same as x − b = d − a, c(x) counts the differences from x to K that repeat
a difference already present inside K (and 2x = b + d, i.e. x − b = d − x, for the diagonal pair).

**Lemma 1 (exact increment).** loss(K ∪ {x}) = loss(K) + c(x).

Proof. Adding x adds the |K| + 1 pairs (x, a), a ∈ K, and (x, x). Their sums x + a (a ∈ K) and 2x are
pairwise distinct, so among them there are no new coincidences; each of them is either a new sum or
already in S, and exactly c(x) of them are in S. Hence |(K ∪ {x}) + (K ∪ {x})| = |S| + |K| + 1 − c(x),
and the loss grows by c(x). ∎

**Lemma 2 (main bound).** If A = K ∪ G with G ∩ K = ∅, then

    loss(A) ≥ loss(K) + Σ_{x ∈ G} c(x) + loss(G).

Proof. loss(A) = Σ_s (r(s) − 1) over the sums s of A, where r(s) is the number of pairs of A with sum s.
Equivalently, list the pairs of A in any order and count the pairs whose sum already occurred earlier
in the list: each sum s contributes r(s) − 1. List first the pairs inside K, then the pairs with one
element in K and one in G, then the pairs inside G.

* Pairs inside K contribute loss(K).
* A pair (x, a), x ∈ G, a ∈ K, whose sum lies in S contributes 1. There are
  Σ_{x ∈ G} |(x + K) ∩ S| of them.
* Pairs inside G: for each value t ∈ G + G, let r_G(t) be the number of pairs of G with sum t. The
  first such pair in the list contributes 1 if t ∈ S, and every later one contributes 1. So these
  pairs contribute at least Σ_t (r_G(t) − 1) + |(G + G) ∩ S| = loss(G) + |(G + G) ∩ S|. The map
  x ↦ 2x is injective, so |(G + G) ∩ S| ≥ |{x ∈ G : 2x ∈ S}|.

Adding up gives loss(A) ≥ loss(K) + Σ_{x ∈ G} (|(x + K) ∩ S| + [2x ∈ S]) + loss(G), and the bracket is
c(x). ∎

**Lemma 3 (recursive floor).** Let F(m, d) be the least loss of an m-element subset of {0, …, d}
(F = +∞ if d < m − 1). Then F(m, d) = C(m + 1, 2) − s(m, d + 1) = min_{d' ≤ d} (C(m + 1, 2) − g(m, d')),
it is non-increasing in d, F(m, d) = 0 for m ≤ 2 (d ≥ m − 1) and for d ≥ G(m). If G lies in an interval
of length d, then loss(G) ≥ F(m, d) by translation invariance.

The program processes k = 2, 3, …, 13 in increasing order and, for each k, every D from k − 1 until the
first D with loss 0 (which is G(k)); the table F(k, ·) is built from these results. A search with k
marks only uses F(m, ·) with m ≤ k − 2, which are complete by then. Every value used is itself the
output of an exact search, and the tables for k ≤ 9 are checked against brute force (below).

**Lemma 4 (positions).** Every sum of A not in S has the form x + a with x in the gap and a ∈ K, or
x + y with x, y in the gap. So it lies in U = ((l, r) + K) ∪ [2l + 2, 2r − 2], and

    |A + A| ≤ |S| + |U \ S|,  i.e.  loss(A) ≥ C(k + 1, 2) − |S| − |U \ S|.

This is the bound that matters for small D, where the answer is close to 2D + 1.

### Pruning rules

The search finds every set of loss at most a limit T (see "Passes" below). At a node with m ≥ 2 marks
left, with budget b = T − loss(K) − F(m, r − l − 2):

1. if b < 0, prune (Lemmas 2 and 3 with Σ c ≥ 0);
2. if the sum of the m smallest values of c over the gap exceeds b, prune: G is a set of m distinct
   positions of the gap, so Σ_{x ∈ G} c(x) is at least that sum (Lemma 2 with Lemma 3);
3. if C(k + 1, 2) − |S| − |U \ S| > T, prune (Lemma 4);
4. a left child x (so x = min G and G \ {x} ⊂ (x, r)) is skipped if
   loss(K) + c(x) + (sum of the m − 1 smallest c on (x, r)) + F(m, r − 1 − x) > T,
   which is Lemma 2 for the same G, with loss(G) ≥ F(m, r − 1 − x) since G ⊂ [x, r − 1]. A right
   child y uses (l, y) and F(m, y − l − 1). As x grows, F(m, r − 1 − x) does not decrease, so once
   loss(K) + F(m, r − 1 − x) > T the loop stops.
5. When m = 1, the last mark x gives a complete set of loss exactly loss(K) + c(x) (Lemma 1); every x
   with loss(K) + c(x) ≤ T is recorded.

A child gets loss(K ∪ {x}) = loss(K) + c(x) (Lemma 1), and its S, K and the mask {x : 2x ∈ S} are
updated incrementally.

c(x) is computed for all x of the gap at once with bit-sliced counters over 128-bit masks: for each
a ∈ K the mask {x : x + a ∈ S} is S shifted down by a, and one more mask is {x : 2x ∈ S}. When the
budget b is at most 3, the counters saturate at b + 1 (masks "c ≥ 1", …, "c ≥ b + 1"); this changes no
decision, because every test above compares a sum of c-values with a number at most b: a value
capped at b + 1 is only capped when it alone already exceeds b, and then the true sum exceeds b too;
children and leaves are only taken with c(x) ≤ b, where the value is exact. Otherwise four binary
planes hold c exactly (c ≤ k ≤ 13 < 16).

### Passes, exact counts and witnesses

For a cell (k, D) the search runs with a limit T and keeps, per thread, the least loss found, the
weighted number of sets with that loss and the lexicographically smallest of them. When a set of
loss λ < T is found the shared limit is lowered to λ. Every set of loss ≤ T' (T' the final limit) is
reached, because the limit is never below the loss of a set already found and every pruning rule is
a valid lower bound. So the final limit is the minimum loss, and the count of sets with that loss is
exact. If no set has loss ≤ T, the pass proves g(k, D) < C(k + 1, 2) − T and the next pass uses T + 1.

The first limit is T = C(k + 1, 2) − s(k, D) − 1 (is D a new threshold?), but never below
C(k + 1, 2) − (2D + 1). The result does not depend on the first limit or on the number of threads;
runs with 1 and 8 threads give identical files.

Work is split by expanding the first levels of the tree into about 256 tasks per thread, taken
dynamically by the threads. After each cell, its line is written atomically to
`state/k{k}/D{D}.txt`; a restarted run reads these files and continues with the first missing cell.
Each loaded or computed witness is checked again (size, endpoints and |A + A| recomputed from
scratch). With `--verify`, every recorded set is recomputed from scratch and every incremental
collision count is compared with a direct count.

## Validation

* Brute force (`brute.py`): enumerates every k-subset of {0, …, D} with 0 and D, computes |A + A| with
  Python integers as bit sets, and compares g, the lexicographically smallest witness and the count
  with the search output. Done on 314 cells, all equal: k = 2..7 with D ≤ 30 (including diameters
  beyond G(k), where it counts Golomb rulers), k = 8 with D ≤ 40, k = 9 with D ≤ 38, k = 10 with
  D ≤ 32, k = 11 with D ≤ 31, k = 12 with D ≤ 30, k = 13 with D ≤ 29. Logs:
  `logs/brute_compare/`.
* Controls that must fail: the brute-force comparison flags a corrupted count (exit 1), and a copy of
  the search with one entry of the floor table raised by 1 gives 18 mismatches on k = 6..8.
* Published values (`check_published.py`): k = 10 gives s(10, n) = 2n − 1 for n ≤ 21, 52 for 40–46,
  53 for 47–50, 54 for 51–55 and 55 from 56, with 2 maximizers at n = 40, 47, 51, 56;
  s(11, 37) = 59, s(12, 37) = 64, s(13, 37) = 69; saturation exactly at n = G(k) + 1 for k ≤ 12
  (k = 13 after the full run).
* The counts at D = G(k) agree with the known numbers of optimal Golomb rulers: 2 for k = 9, 10, 12
  and 13 (one ruler and its reflection; for k = 13 the sampled cell D = 106 gives
  0 2 5 25 37 43 59 70 85 89 98 99 106) and 4 for k = 11 (the two optimal 11-mark rulers).
* `--verify` runs for k ≤ 11 and 1-thread runs for k ≤ 11 give files identical to the normal run; a
  run killed after 30 s and restarted gives identical files for k ≤ 12.

## Running

    ./run.sh

compiles, runs k = 2..13 with 8 threads from this folder, writes `out/`, `summary/`, `state/` and
`logs/`, checks the published values and runs the brute-force comparison (k = 2..9 through a separate
small run in `validation/`). It resumes from `state/` and exits non-zero on any failure.
`LAST_MARKS=12 ./run.sh` stops at k = 12 (used to test the script: about 2 minutes).

Timing (8 threads on a shared server, about 6 to 7 cores' worth): k ≤ 12 takes about 80 s; k = 13 took
12 minutes for D = 12..90 (the hardest cells there, D = 83 and 90, took 63 and 74 s), and the cells
D = 97, 98, 104, 105, 106 took 71, 72, 44, 49 and 7 s, each started one below its optimal loss (so
including the failed pass that a full run makes at a diameter that is not a new threshold; D = 106
starts at loss 0 and needs one pass). The 16
cells D = 91..106 should take about 15 minutes, so the full run should take 30 to 45 minutes, plus
about 2 minutes of brute-force comparison.
