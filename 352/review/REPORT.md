VERDICT: NO REFUTATION FOUND

# Referee report: Erdős #352, Koizumi lattice model, f(N) for N = 1..66

*Published copy (2026-12-29): the run logs are in `logs/runs/` (renamed from the referee's own copy), the work-folder path in the drivers of `src/run/` is replaced by `${REF352_DIR:-.}`, the model version is moved to the submission, and development logs are left out. Nothing else is changed. The claimants' response is in the folder's main README.*


Reviewer: an AI referee (Claude, Anthropic), working only from `review/claims.md` and
`review/claims/witnesses.txt`, the public note of Koizumi, the public erdosproblemaday.com
report page for #352 and the public file listing of `pw/erdosproblemaday-verification/352`.
Nothing else in the claimants' working folder was read. No downloaded code was run. No human has
reviewed this report.

## Summary

| Check | Result |
|---|---|
| Definition in `claims.md` vs Koizumi's note | identical (strict inequality, repetitions allowed, area not twice area) |
| f(1..26) in `claims.md` vs published values | f(8..26) match the erdosproblemaday report exactly; f(1..7) are not listed there, but my own searches give the claimed values |
| 66 witnesses (lower bounds) | all valid: right size, distinct points, every ordered triple with repetition passes, exact integers |
| Own exhaustive search, f(N)+1 impossible | reproduced for every N = 1..60 |
| Own exhaustive search, a set of size f(N) exists | found, verified and re-checked in Python for every N = 2..66 |
| Independent brute force (different normalization) | agrees for N = 1..20 |
| Second search algorithm (pure branch and bound) | agrees for N = 1..36 |
| Local search for larger sets, N = 27..66 | nothing larger than claimed |
| Not reproduced | upper bounds f(N) ≤ claimed for N = 61..66 (out of my compute budget) |

## 1. Definition

Koizumi's note (https://jkoizumi144.com/notes/erdos352.pdf; its robots.txt returns 404,
so no restriction) says: S ⊂ ℤ² is N-avoiding if for any q1, q2, q3 ∈ S,
|μ(△q1q2q3) − N| > diam(△q1q2q3), with μ the area; f(N) is the largest size of an
N-avoiding set, and Theorem 2 states that #352 has a positive answer iff f(N) = O(N).
The note uses the triple (q, q, q′), so repetitions are allowed.

`claims.md` uses A₂ = |det(q − p, r − p)| = 2·area and D₂ = largest squared side, and the
test (A₂ − 2N)² > 4·D₂. Since |A₂/2 − N| > √D₂ ⟺ |A₂ − 2N| > 2√D₂ ⟺ (A₂ − 2N)² > 4D₂
(both sides non-negative), this is exactly Koizumi's condition. The erdosproblemaday
report uses the same integer form, its equation (4), "(A₂−2N)²−4D₂>0". All my programs
implement this test with 64-bit integers; the largest values involved (|A₂| < 2·66², D₂ < 66²)
are far from overflow.

## 2. Published values

The erdosproblemaday report page for #352 (fetched 2026-12-29) lists exact values
f(8..16) = 14, 16, 18, 21, 23, 24, 26, 28, 32; f(17) = 32; f(18) = 34;
f(19..23) = 38, 39, 41, 44, 45; f(24) = 48; f(25) = 52; f(26) = 52. These match
`claims.md`. The page mentions "the posted exact range N≤7" without listing the values,
so f(1..7) could not be matched against a published table; I recomputed them (sections 4
and 5) and they agree with the claims. The page states no value and no witness for
N ≥ 27, and the verification repository's `352/` listing shows folders only up to
`f26-exact` (plus hostile and local-universality bundles).

## 3. Witnesses (lower bounds)

`src/check_witnesses.py` (pure Python, exact integers) checks, for each line `N f x1 y1 …`:
the coordinate count is 2f, the f points are distinct, and every ordered triple (p, q, r)
in S³, repetitions included (f³ triples, 2.8 million for N = 66), satisfies
(A₂ − 2N)² > 4D₂. It also reports the minimum margin (A₂ − 2N)² − 4D₂ over all triples.

Result (`logs/check_witnesses.log`, 37 s): all 66 lines pass, the sizes equal the list in
`claims.md`, and every minimum margin is positive (smallest: 1, for N = 2 and N = 47).
The sets are compact blobs; for N = 66 the bounding box is 13 × 13.

Negative controls (`src/checker_controls.py`, `logs/checker_controls.log`): for every
N ≥ 2 the checker rejects the witness with one point moved by 2N (diameter violation),
with a point duplicated, and with the last point dropped (size mismatch); 156 random unit
moves of a single point were all rejected.

## 4. Exhaustive search written from scratch

Code: `src/exact352.cpp` (C++17, threads). One run decides "is there an N-avoiding set of
size ≥ t?" and prints any set it finds after re-checking all triples.

### 4.1 Normalization

Let S be N-avoiding with |S| ≥ 2, D² = max squared distance in S, attained by (P, Q).
The triple (P, P, Q) has area 0, so N > |PQ|, hence D² < N². Translate by −P and apply
the element g of the dihedral group D4 that sends Q − P to (|u|, |v|) or (|v|, |u|),
so that the image is B = (a, b) with a ≥ b ≥ 0, a ≥ 1. Translations and D4 are
isometries of ℤ² that preserve |det| and all distances, so the image S′ is N-avoiding,
has the same size, contains O = (0, 0) and B, and has maximum squared distance D² = a² + b².
Therefore

f(N) = max(1, max over {1 ≤ a, 0 ≤ b ≤ a, a² + b² < N²} of g(a, b)),

where g(a, b) is the largest N-avoiding T with O, B ∈ T and all pairwise squared distances
≤ a² + b². The program enumerates exactly that list of (a, b) and, for each, decides
whether g(a, b) ≥ t. The logs contain one line per (a, b); a script checked that the
number of lines equals the number of pairs (a, b) for every N reported below, so no
diameter was skipped.

### 4.2 Reduction for a fixed diameter

Every X ∈ T lies in the lens |X|² ≤ D², |X − B|² ≤ D² (scanned over the box [−R, R]²
with R² > D²). Candidates are the lens points X ∉ {O, B} with triple (O, B, X) allowed.
For candidates X ≠ Y, the pair is in conflict if |X − Y|² > D², or (O, X, Y) or (B, X, Y)
is forbidden. A triple edge is a forbidden (X, Y, Z) of three distinct candidates.

Every triple from T = {O, B} ∪ I is covered: (Z, Z, Z) has margin 4N² > 0;
(O, O, B), (O, O, X), (X, X, Y) and similar repeated triples have area 0 and need squared
diameter < N², which holds because all squared distances are ≤ D² < N²; (O, B, X) is the
candidate filter; (O, X, Y), (B, X, Y) and the distance bound are pair conflicts;
(X, Y, Z) are triple edges. The test is symmetric in its three arguments, so ordered and
unordered triples give the same answer. Hence g(a, b) ≥ t if and only if the candidates
contain I with |I| ≥ t − 2, no conflicting pair and no triple edge.

### 4.3 Solver M: bitset branch and bound with dynamic conflicts

State: chosen set R, candidate bitset P, and for every u ∈ P a bitset dyn[u] of w with
(r, u, w) forbidden for some r ∈ R. Including v sets P′ = P minus conf[v], dyn[v] and v,
and adds to dyn′ every pair (u, w) of P′ with (v, u, w) forbidden. Every triple of the
final set is therefore tested when its last member is included. Bounds, each shown valid:

- Clique-partition bound (as in MCQ/MCS for maximum clique): P is greedily split into
  classes whose members pairwise conflict (static or dyn). An extension takes at most one
  vertex per class, so at most k more vertices, where k is the number of classes. Vertices
  are branched from the last class backwards; when vertex i is reached, the vertices still
  in P lie in classes 1..color(i), so |R| + color(i) < need allows a cut.
- Degree peeling: in an extension of size need − |R|, each member is compatible with the
  other need − |R| − 1 members, all in P. A vertex with fewer compatible vertices in P
  belongs to no such extension and is removed; repeating this is sound.
- Child pre-check: before building the child's new dyn, the child set P′ is partitioned with
  the parent's conflicts. These are a subset of the child's conflicts, so any valid
  extension is also independent for them, and fewer than need − |R| − 1 classes allows a cut.
- Root symmetry: the isometries that fix {O, B} form G = {id, σ} with σ(X) = B − X, plus
  the reflection in line OB and its product with σ when b = 0 or a = b; no other lattice
  isometry fixes the segment. G maps candidates, conflicts and triple edges to themselves.
  At the root, after the branch "include v_i" is done, v_i and its whole G-orbit are
  removed. If a solution exists, take the first i with S ∩ G·v_i ≠ ∅ and h ∈ G with
  v_i ∈ h(S). Then h(S) is a solution containing v_i and avoiding the orbits removed
  earlier, so the branch for v_i finds it.

### 4.4 Solver H: minimum transversal

T is valid iff the removed set C \ I meets every conflict pair and every triple edge. So
g(a, b) ≥ t iff the hypergraph has a transversal of size ≤ k = |C| + 2 − t. The search
works on (removed, kept). It picks an unhit edge with the fewest free vertices
x1..xm and branches "remove x1", "keep x1, remove x2", …, which covers every case
(the first removed vertex of the edge). An unhit edge with one free vertex forces its
removal; an unhit edge with none fails. Lower bound: a greedy family of unhit edges whose
free parts are pairwise disjoint needs that many more distinct removals, so
removed + packing > k allows a cut. Used when |C| ≤ 256 and |C| − (t − 2) ≤ 100; solver M
otherwise. Both are exact, so the choice affects only speed.

### 4.5 Controls

- For each N the program is run twice: target f(N) + 1, which must find nothing, and
  target f(N), which must find a set. All 66 claimed values behave this way (N ≤ 60
  for the first run; all N for the second).
- Every set found is re-checked in C++ over all ordered triples. The 65 sets found at
  target f(N) were also rechecked by the Python checker (`logs/own_witnesses.txt`, all OK).
  These are lower-bound witnesses for N = 2..66, independent of the supplied ones.
- Solver M alone (`method=1`) and the hybrid agree on "f(N) + 1 impossible" for
  N = 1..36, and solver H alone (`method=2`, for every diameter with |C| ≤ 256) agrees
  for N = 1..19 (`logs/runs/final_cross_summary.txt`). Solver M alone also finds sets of size
  f(N) for N ≤ 20, and solver H alone for N ≤ 19.

### 4.6 Results

`logs/runs/final_upper_summary.txt` and `logs/runs/final_upper_N*.log`: target f(N) + 1
gives NONE, with every diameter processed, for N = 1..60. Together with the witnesses
this reproduces f(N) exactly for N = 1..60, i.e. the claimed values for
N = 27..60.

Wall time, 3 threads up to N = 57 and 4 threads after: under 3 s per N up to N = 34;
5 to 33 s for N = 35..49; then 50 s (N = 50), 55 (51), 79 (52), 124 (53), 227 (54),
356 (55), 256 (56), 360 (57), 481 (58), 533 (59), 660 (60). The cost grows steeply. Most
of it comes from diameters with D ≈ N/2, where the lens holds both a thin low strip and
large high regions. A sample at N = 66 found single diameters with D² ≈ 1000 taking about
200 s each (~170 000 nodes). There are hundreds of such diameters, so N = 66 would need
several hours with this code.

`logs/runs/final_exists_summary.txt`: target f(N) is reached for all N = 2..66 (diameters in
increasing order; under 3 s per N).

## 5. Independent brute force

`src/brute352.c` (C) uses a different normalization: translate so that the
lexicographically smallest point is the origin, so every other point is lexicographically
larger and within distance < N of it. It adds points in increasing order, keeps only
candidates compatible with every triple already formed, and cuts with |S| + |candidates|
≤ best. It computes the maximum directly, with no target and no diameter argument. It
gives f(N) = 1, 4, 4, 7, 9, 10, 12, 14, 16, 18, 21, 23, 24, 26, 28, 32, 32, 34, 38, 39
for N = 1..20, matching the claims (N = 20 in 129 s; N = 21 did not finish in 300 s).
It checks the diameter normalization of section 4.1 in this range.

## 6. Search for larger sets

`src/local352.cpp`: iterated local search in the witness's bounding box widened by 3. Each
round removes 2 to 10 points near a random member, or 1 time in 10 restarts from the lattice
points of a random ellipse, then fills greedily in random order. It then makes up to 30
plateau swaps: a point is added and the one member present in all its violations is
removed. Every improvement is re-checked over all triples. 12 s per N for N = 27..66
(466 to 8 437 rounds per N): nothing larger than claimed (`logs/runs/final_local_summary.txt`).
Positive control: started from the witnesses with 6 points deleted (N = 30, 35, …, 65),
it got back to the claimed size within 5 s in 7 of 8 cases, and reached 138 of 139 for
N = 65 (`logs/runs/local_control_summary.txt`). It never exceeded a claimed value.

The exhaustive runs at target f(N) + 1 for N ≤ 60 are themselves a complete search
for larger sets in that range.

## 7. Compute used

All heavy runs on a separate compute machine, in a work folder of their own, under `taskset -c 0-7 nice -n 10`
with at most 4 threads at a time. Development and calibration runs took about 35 minutes of
wall time. The final runs (upper sweep, existence runs, cross-checks, brute force, local
search, partly in parallel within the 4-thread limit) took 63 minutes, from 02:29 to 03:32 by the server clock. Total
about 98 minutes, and at most 112 even if every idle gap during development is counted.
This is under the 2-hour limit. I stopped after N = 60 because N = 61 would probably have
gone over it. Earlier development versions of the same program also returned NONE at
f(N) + 1 for every N = 17..45; some of those logs are in `logs/dev/` but are not offered
as evidence.

## 8. Scope defects and caveats (none refutes a claim)

1. **Upper bounds for N = 61..66 were not independently reproduced.** For those N
   I confirm only the lower bounds (the supplied witnesses and the sets my own search found)
   and that local search finds nothing larger. The claims for N = 61..66 rest on the claimants' two
   programs, which I did not see.
2. **The normalization is the standard one.** My main program normalizes by a diameter
   pair, as the public erdosproblemaday method does. A flaw shared by every diameter-pair
   search would not be caught by it. The brute force in section 5 does not use this step
   and agrees up to N = 20, and the proof in 4.1 is short. I see no gap.
3. **Integer N only.** Koizumi defines f for real N > 0, and Theorem 2 is about f(N) = O(N)
   over all N > 0. The claims cover integer N = 1..66. Finitely many values say nothing about
   O(N), and f is not monotone (f(16) = f(17) = 32, f(25) = f(26) = 52, f(33) = f(34) = 69,
   f(44) = f(45) = 93), so integer values do not bound the real-N function in between
   without an argument. This is a framing remark, not an error.
4. **Wording in the note.** Koizumi writes that an N-avoiding set has diameter "at most N";
   the triple (q, q, q′) actually gives strictly less than N. This does not affect f.
5. **f(1..7) provenance.** `claims.md` calls f(N ≤ 26) "already published", but the
   erdosproblemaday page shows values only from N = 8 on. The values f(1..7) are correct
   (sections 4 and 5), but a citation for them should point to the actual posting.

## 9. Files

- `src/check_witnesses.py`, `src/checker_controls.py`: witness checker and its negative controls.
- `src/exact352.cpp`: exhaustive search (solvers M and H). Usage:
  `exact352 N target threads [stopAtFirst] [method 0|1|2] [threshold] [minD2] [maxD2] [ascending] [lowCapacity]`.
  The final runs used `method=0`, `threshold=100`, `lowCapacity=0`; the `lowCapacity` option, an extra
  bound tried during development, did not help and was off in all reported runs.
- `src/brute352.c`: independent brute force.
- `src/local352.cpp`: local search.
- `src/run/final_*.sh`: the exact shell drivers of the final runs, as executed on the remote
  machine (`final_upper.sh` up to N = 57, then `final_upper2.sh` for N = 58 and 59, and N = 60
  launched by hand with the same command and a 1150 s limit). Build:
  `g++ -O2 -march=native -std=c++17 -pthread -o exact352_final exact352.cpp`,
  `gcc -O2 -march=native -o brute352 brute352.c`,
  `g++ -O2 -march=native -std=c++17 -o local352 local352.cpp`. The final binary was built
  from `src/exact352.cpp` with SHA-256 ee65cfcd8dc4593523a0e69575885810c7c1b15b5967d4f276f6364f8d460aa5.
- `logs/check_witnesses.log`, `logs/checker_controls.log`, `logs/own_witnesses.txt`,
  `logs/local_control_witnesses.txt`, `logs/runs/` (all final run logs; `final_*_summary.txt`
  are the summaries).
