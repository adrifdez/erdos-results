# Erdős problem 33, finite square completion: program 2

This directory holds the second of two independently written exhaustive searches for

    q(N) = min { |D| : D ⊆ [0, N], [0, N] ⊆ D + S },   S = {0, 1, 4, 9, ...},
    a(k) = max { N : q(N) ≤ k }.

`a(k) = N` means: some D with |D| ≤ k covers [0, N] (a witness, checked point by point) and no D with
|D| ≤ k covers [0, N + 1] (an exhaustive search). The targets are `q(259) > 28`, `q(281) > 29` and
`q(294) > 30`, which give a(28) = 258, a(29) = 280 and a(30) = 293 together with the known witnesses.

Throughout, `M = N + 1` is the right end of the interval whose covering is searched, `P = [0, M]`, and for
`d ∈ [0, M]` the *shift* of d is `S_d = {d + m² : m ≥ 0} ∩ P`.

Nothing here has been reviewed by a person. The program, the proofs and this text were written by an AI
model; see the report that accompanies the submission for the model and version.

## Layout

| path | content |
|---|---|
| `src/sq2.cpp` | the search (C++17, threads, no floating point in any verdict) |
| `src/summary.py` | independent summary: recomputes the list of pieces, checks every piece file, re-verifies covers, prints `RESULT` |
| `src/check.py` | independent point-by-point checker for covering sets |
| `src/brute.c` | plain enumeration of all subsets, for q(N) with N ≤ 46 |
| `tests/*.sh` | the controls (brute force, known values, witnesses, broken builds) and the measurements (rates, thread scaling); `tests/run_controls.sh` runs all controls |
| `tests/unit_test.cpp` | unit test of the failure cache and of the top-r selection |
| `tests/prefix_estimate.py` | cost estimate from complete runs and from prefixes of the targets |
| `tests/out/` | outputs of the controls and of the measurements quoted below |
| `job/` | `run.sh` plus byte-identical copies of the sources, scripts and data it needs |

## Method

### Search

A state is the set `U ⊆ P` of points not yet covered, together with the remaining budget `r`. The root is
`(P, k)`. At a state with `U ≠ ∅` and `r ≥ 1` the program takes the **smallest uncovered point**
`u = min U` and branches on every `d = u − m²`, `0 ≤ m ≤ ⌊√u⌋`, in **increasing order of d**; the child is
`(U \ S_d, r − 1)`. A child with `U \ S_d = ∅` is a cover. There is no forbidding of failed shifts between
siblings, no dominance rule and no symmetry breaking: every candidate of u is tried in every branch.

The search looks for `|D| ≤ k`. This is equivalent to `|D| = k`: if a set with fewer than k elements covers
`[0, M]`, adding any `k − |D|` further elements of `[0, M]` keeps it covering (and if `M + 1 < k` the whole
interval is such a set). So "no cover with `|D| ≤ k`" is exactly `q(M) > k`.

At each state, before branching, the program applies, in this order:

1. **Counting bound with sorted capacities** (λ ≡ 1 in Lemma 3): `cap(d) = |U ∩ S_d|`, kept incrementally
   with a histogram of capacity values. Prune if the r largest capacities sum to less than `|U|`.
2. **Failure cache** lookup (Lemma 6).
3. **Reciprocal-capacity dual with saturation** (Lemma 4): `y_n = ⌊L / mc(n)⌋` with `L = lcm(1..18)`
   and `mc(n) = max {cap(d) : n ∈ S_d}`, then a greedy pass in decreasing n that raises each `y_n` by the least
   slack of its candidates. Prune if `Σ y_n > r L`.
4. **Weighted counting bound with subgradient weights** (Lemma 3). If the gap `r L − Σ y_n` is below `2L`,
   the program runs up to 25 integer subgradient steps on weights `λ ≥ 0` (Polyak step towards the test
   `Σ λ > T_r`, where `T_r` is the sum of the r largest shift weights) and prunes as soon as one iterate
   satisfies `Σ λ > T_r`. The start is the parent's best weights if the parent ran this step, otherwise the
   weights of step 3. This is a Lagrangian relaxation of the covering constraints with the cardinality
   constraint kept; the weights need not be dual feasible.
5. **Inherited-weights test for children** (Lemma 5): with the best weights of step 4, a child through d is
   discarded without being built when `Σ λ − w(d) > T_{r−1}`.

A state that fails completely, or is pruned by step 4, is stored in the failure cache.

### Pieces and parallelism

The top of the tree is expanded breadth first, with no bound, down to depth `p = 10` (`split`). At every
level, states with the same uncovered set are merged (Lemma 7). The pieces are the distinct states at depth p
(28 410 of them for every target here), plus any state with `U = ∅` met earlier. Each piece keeps the
lexicographically first path that reaches it, used only to report a cover. Pieces are processed in that
lexicographic order by THREADS worker threads; each finished piece is written to
`p_<depth>_<U in hex>.res` through a temporary file and `rename`, so a file is either absent or complete, and
its content is validated again on reading. A restart reads the valid files and skips those pieces.

The failure cache is one table shared by all threads (buckets of four entries, one spin lock per bucket, 2^26
entries of 48 bytes, 3.2 GB by default). Because it is shared, the node counts of a run depend on thread
timing and differ slightly between runs; the verdict does not.

`src/summary.py` does not trust the program's list of pieces: it rebuilds the breadth-first merged
enumeration with Python integers, checks that every expected piece has a well-formed file with matching
`k`, `M`, depth and state, re-verifies any reported cover point by point, reports missing, malformed and
unexpected files, sums the node counts (pieces plus the internal nodes of the enumeration) and prints
`RESULT k=<k> N=<M> INFEASIBLE nodes=<n>`, `RESULT k=<k> N=<M> COVERS <set>` or `RESULT ... INCOMPLETE`.

## Proof that the search is exhaustive

**Lemma 1 (reduction).** `q(M) > k` iff no `D ⊆ [0, M]` with `|D| ≤ k` covers `P`. This is the definition
of q together with the remark on `|D| ≤ k` above. q is non-decreasing (if D covers `[0, N]` then
`D ∩ [0, N−1]` covers `[0, N−1]`, because `d + m² = n ≤ N − 1` forces `d ≤ N − 1`), so `q(M) > k`
together with a witness for `[0, M − 1]` gives `a(k) = M − 1`.

**Lemma 2 (branching).** Let `U ≠ ∅`, `u = min U`, `r ≥ 1`, and let `E ⊆ [0, M]`, `|E| ≤ r`, cover U (that
is, `U ⊆ ∪_{e∈E} S_e`). Some `e ∈ E` has `u ∈ S_e`, so `e = u − m²` with `0 ≤ m ≤ ⌊√u⌋`, which is one of
the candidates; and `E \ {e}`, of size `≤ r − 1`, covers `U \ S_e`. Hence the state `(U, r)` has a cover iff
`U = ∅` or (`r ≥ 1` and some child has one). By induction on r, the recursion that tries every candidate
finds a cover whenever one exists; the order of the candidates plays no role. Elements outside `[0, M]` are
never needed: a negative d is not allowed by the definition and `d > M` covers nothing in P.

**Lemma 3 (weighted counting bound).** Let `λ : U → Z≥0`, `w(d) = Σ_{n ∈ U ∩ S_d} λ(n)` for
`d ∈ [0, M]`, and let `T_r` be the sum of the r largest values of w (r ≤ M + 1). If some E with `|E| ≤ r`
covers U then

    Σ_{n∈U} λ(n) ≤ Σ_{n∈U} λ(n) · |{e ∈ E : n ∈ S_e}| = Σ_{e∈E} w(e) ≤ T_{|E|} ≤ T_r,

using `λ ≥ 0`, the distinctness of the elements of E and `w ≥ 0`. So `Σ λ > T_r` proves that `(U, r)` has no
cover. With `λ ≡ 1`, `w = cap` and this is bound 1. The weights may be arbitrary non-negative integers, so
the way step 4 chooses them (subgradient steps, clamping to `[0, 2^26]`, the starting point, the choice of the
best iterate) has no effect on validity; only the exact computation of `Σ λ` and `T_r` matters.
`T_r` is computed by `topSelect`: it collects all d with `w(d) ≥ g` for a guess g, lowering g until at least r
are collected (it terminates because `w ≥ 0` and g eventually becomes negative), and takes the r largest of
those with `nth_element` on keys `w·2^16 + d`. Every d left out has `w(d) < g ≤` every collected value, so the
r largest collected values are r largest values overall and their sum is `T_r`. The unit test checks this
against a full sort on 20 000 random inputs.

**Lemma 4 (dual feasibility of step 3).** For `n ∈ U`, `d = n` is a candidate with `n ∈ S_n`, so
`cap(n) ≥ 1` and `1 ≤ mc(n) ≤ ⌊√M⌋ + 1 ≤ 18` (M ≤ 319). For every d and every `n ∈ U ∩ S_d`,
`mc(n) ≥ cap(d)`, hence

    w(d) = Σ_{n ∈ U∩S_d} ⌊L / mc(n)⌋ ≤ |U ∩ S_d| · L / cap(d) = L.

The saturation pass keeps `slack(d) = L − w(d) ≥ 0` because each increase of `y_n` is the minimum slack over
the shifts containing n and is subtracted from all of them. So `w(d) ≤ L` for every d, the r largest values sum
to at most `rL`, and Lemma 3 proves infeasibility when `Σ y > rL`. The test is also applied during the pass,
which is valid because `Σ y` only grows.

**Lemma 5 (inherited weights).** Let λ be weights for `(U, r)` with `S = Σ λ`, shift weights w, and
`T_{r−1} = T_r − τ` where τ is the r-th largest value (the sum of the r − 1 largest). The child through d is
`(U', r − 1)` with `U' = U \ S_d`. Restrict λ to U'. Then `Σ_{U'} λ = S − w(d)` exactly (the removed points
are exactly `U ∩ S_d`), each child shift weight satisfies `w'(e) ≤ w(e)`, and `w'(d) = 0`. So the r − 1 largest
child weights sum to at most `T_{r−1}`, and Lemma 3 for the child proves it infeasible when
`S − w(d) > T_{r−1}`. The stored λ, w, S and `T_{r−1}` come from the same iterate.

**Lemma 6 (failure cache).** The answer at a state depends only on `(U, r)`, and if `(U, ρ)` has no cover
then neither has `(U, r)` for `r ≤ ρ`. An entry `(U, ρ)` is written only after `(U, ρ)` has been proved to have
no cover: either every child was proved infeasible (by recursion, bounds, the child test or the cache), or
step 4 proved it. A lookup with key U and budget r succeeds only when the stored key equals U in all 320 bits
and `ρ ≥ r`. Entries are read and written under the bucket lock, so a reader never sees a half-written
entry. Replacing entries loses information but never creates any. Nothing is stored when a search is aborted
(another thread found a cover). By induction on the time at which entries are written, every entry is a true
statement, whichever thread or piece wrote it. The unit test checks hits, the monotone rule and misses on a
neighbouring set.

**Lemma 7 (pieces cover the space).** At depth j the budget is `k − j` for every node, so two nodes at the
same depth with the same U are the same subproblem (Lemma 6's first sentence) and one representative
suffices. The breadth-first enumeration applies Lemma 2 with no pruning, so every path of the full search tree
either ends at a cover (`U = ∅`) before depth `p' = min(p, k)`, or passes through a node at depth p'; both
kinds are pieces. Each piece is then searched with budget `k − depth` using Lemmas 2–6. Hence if every
piece is infeasible, the root is. `summary.py` recomputes the set of pieces independently and requires a valid
file for each.

**Lemma 8 (integer ranges).** Capacities are at most 18 (`uint8_t`, histogram of 19 entries). `L = 12 252 240`
`< 2^24`; `y_n ≤ L`, slacks stay in `[0, L]` (`uint32_t`), sums are `uint64_t`. In step 4, `λ ∈ [0, 2^26]`,
so `w(d) ≤ 18 · 2^26 < 2^31` (`int32_t`), `S ≤ 320 · 2^26 < 2^35` and `T_r ≤ 31 · 2^31` (`int64_t`), the
key `w · 2^16 + d < 2^47`, the step size is computed in 128-bit arithmetic and clamped to `[1, 2^26]`, and
`λ + α(1 − cov)` with `|1 − cov| ≤ 31` is formed in `int64_t` before clamping. The only floating-point value in
the program is the elapsed time printed in the log.

**Theorem.** If `summary.py` prints `RESULT k=<k> N=<M> INFEASIBLE`, then `q(M) > k`. If it prints `COVERS`,
the printed set has at most k elements, lies in `[0, M]` and covers every point of `[0, M]`; this is
checked point by point by `verifyCover` in the program before the piece file is written, again when a piece
file is read back, and by `summary.py`.

## How program 2 differs from program 1

Both programs follow the same specification (`../spec/method.md`) but were written separately; program 2's
author has not seen program 1. By that specification they differ in:

| | program 1 (specification) | program 2 |
|---|---|---|
| branching point | uncovered point with fewest candidates | smallest uncovered point |
| candidate order | by coverage, dominated shifts removed | increasing d, all candidates |
| failed siblings | forbidden in later branches | never forbidden |
| bounds | LP dual with integer weights, capacity bound | sorted-capacity counting bound; reciprocal-capacity dual with saturation; subgradient-weighted counting bound with exact top-r (not dual feasible); inherited-weights child test |
| memory | — | exact failure cache shared by all threads; frontier merged by state |

## Controls and results

All controls were run on a shared compute server (AMD EPYC 7502P; 6 threads pinned to 6 cores, `nice 19`, other jobs on the remaining cores) with
`tests/run_controls.sh`; outputs are in `tests/out/`.

**Unit test** (`tests/unit_test.cpp`, output `tests/out/unit_test.txt`): `failures=0`. It stores 2000 random
states `(a, ρ)` in a small cache and checks `fails(a, r) == (r ≤ ρ)` for `r = 2..14` and that a set differing
from a in one bit never hits; and it compares `topSelect` (T, τ, distinct indices) with a full sort on 20 000
random inputs.

**Brute force** (`tests/brute_control.sh`, output `tests/out/brute_vs_sq2.txt`): `src/brute.c` enumerates all
j-subsets of `[0, N]` for j = 1, 2, ... and stops at the first cover; program 2 is run with k = 1, 2, ... until
it reports a cover. For N = 0..46 both give the same q(N) in all 47 rows (0 mismatches), which includes the
values a(1..10) = 1, 4, 6, 11, 14, 20, 25, 33, 40, 46 as the last N with each q.

**Witnesses** (`tests/witness_control.sh`, output `tests/out/witnesses.txt`): the five witnesses of
`../data/witnesses.txt` (k = 27..31, N = 247, 258, 280, 293, 317) are `VALID` both for `sq2 verify` and for
`src/check.py`. Four corrupted versions of each (last element dropped; N raised by one; k lowered by one; first
element moved from 0 to 1) are `INVALID` for both checkers: 25 lines, 0 failures.

**Known values** (`tests/known_control.sh`, output `tests/out/known_values.txt`): for every k = 1..27 the full
pipeline (program in file mode, then `summary.py`) reports `COVERS` at N = a(k), with a set that both
re-verify, and `INFEASIBLE` at N = a(k) + 1; the program's own line and the summary agree in all 54 runs
(0 failures, 595 s in total on 6 threads with a 2^24-entry cache). The larger cases:

| k | N = a(k) | time | N = a(k) + 1 | time | nodes |
|---|---|---|---|---|---|
| 22 | 169 COVERS | 1.5 s | 170 INFEASIBLE | 2.1 s | 802 648 |
| 23 | 187 COVERS | 3.9 s | 188 INFEASIBLE | 5.9 s | 3 225 325 |
| 24 | 198 COVERS | 6.3 s | 199 INFEASIBLE | 10.2 s | 5 022 379 |
| 25 | 218 COVERS | 19.9 s | 219 INFEASIBLE | 26.6 s | 14 078 390 |
| 26 | 229 COVERS | 36.3 s | 230 INFEASIBLE | 58.2 s | 27 175 269 |
| 27 | 247 COVERS | 143.2 s | 248 INFEASIBLE | 221.4 s | 112 191 351 |

The cover found for k = 27, N = 247 is `0,2,4,6,7,8,10,12,13,14,15,16,17,18,19,20,21,22,24,26,28,86,105,128,155,174,185`,
different from the one in `../data/witnesses.txt`.

**Broken builds** (`tests/broken_builds.sh`, output `tests/out/broken_builds.txt`). Each variant is the clean
source with one deliberate error, applied by a textual patch whose presence is checked; every control above
(unit test, brute force to N = 40, witnesses, known values to k = 22) is run against it and a variant counts as
caught when at least one control fails.

| variant | error introduced | result |
|---|---|---|
| `dual_bound_off_by_one` | step 3 prunes on `Σ y ≥ rL` | caught: brute force (29 mismatches, first at N = 12), known values (14 runs) |
| `capacity_bound_off_by_one` | step 1 can prune a state whose r largest capacities sum exactly to `|U|` | caught: brute force (29), known values (14) |
| `candidate_d_equals_u_skipped` | the last candidate `d = u` is never tried | caught: brute force (12, first at N = 14), known values (13) |
| `cache_monotonicity_reversed` | a cached failure at ρ is used for budgets `r ≥ ρ` | caught by the unit test only (24 000 failures); brute force, witnesses and known values to k = 22 pass |
| `child_test_off_by_one` | the inherited-weights test prunes on `≥` | caught: brute force (5, first at N = 19), known values (7) |
| `weighted_bound_5_percent_too_strong` | step 4 prunes on `Σ λ > 0.95 T_r` | caught: brute force (16), known values (13) |
| `last_piece_dropped` | the program omits the last piece of the frontier | caught: brute force (9), known values (24 runs: the program claims `INFEASIBLE` at N = a(k), the summary reports `INCOMPLETE` because a piece file is missing) |
| `checker_tests_point_zero_only` | the program's cover checker only rejects a missing point 0 | caught: witness control (10 lines: `sq2 verify` says `VALID`, `check.py` says `INVALID`) |

Seven of the eight are caught end to end. The reversed cache rule is not: a wrong hit needs the same uncovered
set to be met with two different budgets, which is rare at these sizes, and up to k = 22 it changed no
verdict. This is why the cache has its own unit test, which `job/run.sh` runs before anything else.

## Rates and cost estimate

Measured with `tests/rates.sh` and `tests/scaling.sh` (outputs `tests/out/rates.txt` and
`tests/out/scaling.txt`) on the same server: 6 threads, 2^26-entry cache, split depth 10. A node is one call
of the search at a state; the counts include the internal nodes of the frontier.

**Thread scaling** (k = 24, N = 199, all `INFEASIBLE`):

| threads | 1 | 2 | 3 | 6 |
|---|---|---|---|---|
| time | 55.2 s | 27.8 s | 18.5 s | 9.4 s |
| nodes | 4 965 777 | 4 977 531 | 4 989 578 | 5 024 032 |

The speed-up on 6 threads is 5.9. The node counts differ by about 1 % because the cache is shared.

**What each part is worth** (k = 24, N = 199, all `INFEASIBLE`):

| configuration | time | nodes |
|---|---|---|
| default | 9.9 s | 5 022 387 |
| without steps 4 and 5 (`lagrange=0`) | 23.0 s | 95 848 118 |
| without the cache (`cachebits=0`) | 21.0 s | 10 413 214 |

**Complete runs:**

| run | time | nodes | rate |
|---|---|---|---|
| k = 26, N = 230 | 58.0 s | 27 070 408 | 466 000 nodes/s |
| k = 27, N = 248 | 207.4 s | 104 478 352 | 504 000 nodes/s |

From k = 26 to k = 27 the time grows by a factor 3.57.

**Prefixes of targets 1 and 3.** Pieces are handed to the threads in the lexicographic order of their paths. In
the two complete runs, the share of all nodes that falls in the first x % of the pieces is nearly the same:

| first pieces | 1 % | 5 % | 10 % | 25 % | 50 % |
|---|---|---|---|---|---|
| node share, k = 26 | 0.005 | 0.035 | 0.069 | 0.198 | 0.396 |
| node share, k = 27 | 0.005 | 0.034 | 0.069 | 0.206 | 0.429 |

So a run of the first pieces of a target, divided by the mean share of the same pieces in the two reference
runs, estimates the whole (`tests/prefix_estimate.py`).

| prefix | pieces done | nodes | reference share | rate | estimated whole |
|---|---|---|---|---|---|
| target 1 (k = 28, N = 259), stopped at 180 s | 15 124 of 28 410 | 76 364 819 | 0.44 | 426 000/s | 1.7 · 10^8 nodes, 0.11 h on 6 threads |
| target 3 (k = 30, N = 294), stopped at 1200 s | 16 775 of 28 410 | 462 969 415 | 0.49 | 385 000/s | 9.5 · 10^8 nodes, 0.69 h on 6 threads |

An earlier prefix of target 1 was started with a 1200 s limit and stopped by hand after about 234 s, at 18 823
pieces, so as not to finish the target; its estimate was the same (first `k28_prefix` line of `rates.txt`).
Neither target was run to the end.

**Estimate on 8 threads** (the 6-thread figures times 6/8, which the scaling above supports):

| target | from the prefixes | from the growth factor 3.57 per k |
|---|---|---|
| 1: q(259) > 28 | 0.09 h | 0.15 h |
| 2: q(281) > 29 | about 0.2 h (geometric mean of targets 1 and 3) | 0.55 h |
| 3: q(294) > 30 | 0.52 h | 1.97 h |
| targets 1–3 | about 0.8 h | about 2.7 h |
| 4: q(318) > 31 | about 1.3 h (factor 2.5 per k, from targets 1 and 3) | 7.0 h |

The growth column is the one to plan with. The prefix estimates assume that the nodes are spread over the
pieces as at k = 26 and 27, and that the cache works as well in a run ten times longer; a 2^26-entry table may
be full in the second half of target 3, and the k = 24 run without any cache took 2.1 times as long. If the 8
threads get only about 5.5 cores' worth of CPU, multiply by 8/5.5 ≈ 1.45, which gives about 4 h for targets
1–3 in the growth column. `CACHEBITS=27` doubles the table (6.4 GB); its effect on long runs was not measured.
The controls at the start of `job/run.sh` take about 12 s.

## Running the job

`job/run.sh` compiles, runs short controls (unit test, brute force up to N = 30, witnesses, all known values up
to k = 21), then targets 1, 2 and 3 in that order and writes `job/out/summary.txt`:

    cd job && THREADS=8 bash run.sh

Environment variables: `THREADS` (default 8), `CACHEBITS` (default 26: 2^26 cache entries, 3.2 GB),
`SPLIT` (default 10), `TARGETS` (default `"28:259 29:281 30:294"`; append `31:318` for target 4). Progress
goes to `job/out/sq2_k<k>.log` (one line a minute), piece files to `job/out/k<k>_n<N>/`, the summary of each
target to `job/out/summary_k<k>.txt`, and a log to `job/out/run.log`. Running `run.sh` again resumes: the
controls are repeated (about 12 s), finished targets are skipped, and in an unfinished target every piece with
a valid file is skipped. If a target finds a cover, the run stops that target, the summary prints the verified
set, and the next target starts. If a target ends `INCOMPLETE` (the program was stopped), `run.sh` exits with
status 1 and must be run again. The program needs about 3.2 GB of memory with the default cache (measured
maximum resident size 3 158 476 kB), independent of THREADS.

This was tried on a copy of `job/` with 6 threads and small targets: `TARGETS="22:170 24:199"` gave
`INFEASIBLE` for both; a second run skipped both; after 14 000 piece files of k = 24 were deleted, a third run
reported `already=14410` and `INFEASIBLE` again; with `TARGETS="25:219"`, stopping the program after 3254
pieces gave `INCOMPLETE` and exit status 1, and the next run resumed from `already=3254` and ended
`INFEASIBLE`, with the summary finding all 28 410 piece files.
