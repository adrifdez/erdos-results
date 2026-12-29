# Erdős #352, Koizumi's lattice model: f(N) with checkable certificates (program 1)

## Question

A set S of lattice points is *N-avoiding* if every triple (p, q, r) of points of S, repetitions allowed,
satisfies |area(p, q, r) − N| > diam(p, q, r) (Koizumi, note `erdos352.pdf`). With A₂ = |det(q − p, r − p)|
(twice the area) and D₂ the largest squared side, this is the integer test (A₂ − 2N)² − 4·D₂ > 0.
f(N) is the largest size of an N-avoiding set. The triple (p, p, q) forces |p − q| < N, so f(N) is finite.

## Files

| File | Role |
|---|---|
| `p352.cpp` | prover: finds a largest set and writes a certificate for every branch of the upper bound |
| `check352.cpp` | checker: separate code, shares no function with the prover; re-derives every case from the definition |
| `controls.sh`, `tamper.py` | controls that must fail, and the intact cases that must pass |
| `run.sh` | batch driver: one N after another, resumable, runs the checker after each N |

Build: `g++ -O3 -march=native -std=c++17 -pthread -o p352 p352.cpp` (same for `check352.cpp`). Both need `zstd` on the path.

Use: `p352 N T0 full|compact THREADS OUTDIR` then `check352 OUTDIR/result.txt OUTDIR/parts THREADS`.
The checker prints `VERIFIED N=… f=…` (exit 0) or `REJECTED: reason` (exit 1).

## Case split (prover and checker derive it the same way, from the definition)

Let S be N-avoiding with |S| ≥ 2 (|S| = 1 is always possible and is the whole answer for N = 1).

1. **Diameter pair.** Pick p, q ∈ S with |p − q|² = D₂ maximal. Translate p to (0, 0) and apply the symmetry of
   the square that sends q − p to B = (max(|x|,|y|), min(|x|,|y|)). Lattice isometries keep areas and lengths,
   so the image is N-avoiding, has the same size, contains A = (0, 0) and B with bx ≥ by ≥ 0, bx ≥ 1, and
   |B|² < N² (triple (A, A, B)). The checker builds this list of B by mapping every nonzero vector of norm
   below N to its representative; it does not trust a loop with hand-written bounds.
2. **Candidates.** Every other point r of S lies in the lens |r|² ≤ D₂, |r − B|² ≤ D₂ (D₂ is maximal) and
   {A, B, r} must be N-avoiding. So S \ {A, B} ⊆ C(B), the lattice points of the lens passing those triples.
   r is *low* if A₂(A, B, r) < 2N and *high* if > 2N; equality is impossible (the test would fail).
   C(B) is ordered lexicographically by (x, y); that order is the vertex order used everywhere below.
3. **Branches.** Either S has no high point (branch L, fixed points {A, B}, pool = all low candidates), or it
   has one, and h is its lexicographically smallest high point (branch H(h), fixed points {A, B, h}, pool =
   candidates r ≠ h, low or lexicographically after h, with |r − h|² ≤ D₂ and {A, h, r}, {B, h, r}
   N-avoiding). Exactly one branch applies to S, and S minus its fixed points lies in that branch's pool.
   So the branches of all B cover every N-avoiding set with at least two points.

Only necessary conditions of N-avoidance are used to cut pools and to separate colour classes, so the upper
bound never excludes a real set. The triples with repetition are checked in full only on the witness.

## Search and certificate

Inside a branch with fixed points F and target t (prove: no set of size ≥ t in this branch), a node has
chosen points Y, a pool P and m = t − |F| − |Y| ≥ 1 points still missing. The node is closed by a colouring of
P into classes in which no two vertices can both join F ∪ Y (they are farther apart than √D₂, or a triple
with A, B, h or a point of Y fails). Order P by (colour, vertex order). Every vertex of colour ≥ m is expanded,
from last to first: the child adds v to Y and keeps the vertices before v that can join F ∪ Y ∪ {v}.

Why this proves the bound: if Z ⊆ P could complete F ∪ Y with |Z| ≥ m, let v be its last element in the order.
If colour(v) < m, all of Z lies in colours 1 … colour(v), one point per class at most, so |Z| ≤ m − 1. Otherwise
v was expanded and Z \ {v} lies in that child's pool with m − 1 points missing, which the child excludes.
The checker requires m ≥ 1 at every node.

Certificate stream (zstd, one pair of files `L_bx_by.zst`, `H_bx_by.zst` per B, read as one stream):
`"P352" N 'B' bx by`, then `'L' t node`, then `'H' hx hy t node` for every high candidate in lexicographic
order, then `'E' number_of_high_branches`. A node is `|P|`, `k`, then (if k > 0) one colour per vertex of P
in vertex order (1 byte, 2 if k > 255), then the number of expanded vertices, then the children in the order
of expansion. Integers are LEB128 varints (coordinates zigzag).

The checker recomputes C(B), the low/high split, every root pool and every child pool from the definition,
and for each node checks: |P| equals its own pool; every pair of vertices in a class cannot coexist (audited
pair by pair); the number of expanded vertices equals its own count; then it descends. Per B it takes the
largest t; f(N) ≤ max(1, max t − 1). It accepts only if this equals the claimed f and the witness has f
distinct points and passes every triple with repetition. Missing files, a missing or extra branch, a wrong
high point, a short stream or trailing bytes are rejections.

`k = 0` means *canonical colouring*: the checker builds the colouring itself, greedily in vertex order on its
own compatibility graph (d² ≤ D₂ and the triples with A and B), and then audits it like any other.

## Two certificate modes

* `full`: the prover writes every colouring. Size grows fast: 84 MB at N = 40, 433 MB at 50, 1.1 GB at 55,
  12.9 GB at 60 (zstd). Used by `run.sh` up to N = 40 (543 MB for N = 1 … 40).
* `compact`: every node says `k = 0`; the certificate keeps t per branch and the shape of the tree (|P| and
  the number of children at every node): 31.7 MB at N = 60.

Compact is still a real check. The bound rests on four facts and the checker establishes all of them itself:
the case split is exhaustive (derived above, recomputed by the checker); every pool contains every possible
completion (computed by the checker from necessary conditions); every colouring used is proper (audited
pair by pair, whoever produced it); and the expand-or-prune rule of the lemma above. In compact mode the only
thing the prover no longer supplies is the colouring, and a wrong colouring cannot be accepted because the
audit runs either way. An explicit colouring saves no time: auditing it costs about as much as building the
greedy one. The prover's tree must still match the checker's node by node, so any divergence is visible.

## Controls (`controls.sh`, N = 20, all pass)

Intact full and compact certificates are accepted. Rejected, each for the expected reason: witness with one
extra point and witness with one point moved (bad triple); claim f − 1 with a witness of f − 1 points
(certificates give f); the branch that holds the witness rewritten to claim no set of size f, in full and in
compact form (children count mismatch); one colour changed so that a class holds two compatible points; one
high branch removed; a truncated stream, full and compact; a missing diameter case. The prover asked to
certify f − 1 finds a set of size f and stops (exit 3).

## Published copy (2026-12-29)

The batch was run to N = 66 and stopped during N = 67. Every N = 1 … 66 ended with `VERIFIED` from the checker:
`../logs/first/results/N<N>/result.txt` (claim, witness, prover statistics) and `check.txt` (verdict). N ≤ 40 used
full certificates, N = 41 … 66 compact ones. The certificates themselves (1.42 GB of zstd files) are not included;
`../logs/first/certificates.sha256.xz` lists the SHA-256 of every file that was checked. `run.sh` regenerates and
checks them; a regenerated file need not be byte-identical, because the targets of the branches depend on when the
threads find their sets. The controls were run again for this copy (`../logs/first/controls.log`, 13 of 13 pass).

| N | f | prover CPU | nodes | compact certificate | checker wall time (28 threads) |
|---|---|---|---|---|---|
| 60 | 128 | 849 s | 21.6 M | 31.8 MB | 173 s |
| 61 | 129 | 2,702 s | 92.1 M | 54.9 MB | 855 s |
| 62 | 132 | 2,552 s | 55.3 M | 73.4 MB | 518 s |
| 63 | 134 | 3,304 s | 63.9 M | 102.3 MB | 410 s |
| 64 | 137 | 6,779 s | 181.6 M | 135.9 MB | 1,741 s |
| 65 | 139 | 10,726 s | 290.9 M | 193.1 MB | 2,790 s |
| 66 | 141 | 26,207 s | 878.8 M | 276.0 MB | 11,870 s |

The rest of this README is the text written when the program was finished, on 28 December.

## Results (2026-12-28)

f(1 … 40), all checked by `check352` (full certificates for N ≤ 40): 1 4 4 7 9 10 12 14 16 18 21 23 24 26
28 32 32 34 38 39 41 44 45 48 52 52 54 56 60 61 63 65 69 69 72 74 76 78 80 82. N = 1 … 7 equal Kitamura's
exact values, N = 8 … 26 equal the EPAD report (285 diameter cases, 71 135 branches and 24 804 witness triples
at N = 26, as there), N = 27 … 40 equal Kitamura's lower bounds, now with matching upper bounds.
Also checked (compact): f(50) = 104, f(55) = 116. Prover only, checker not run to the end: f(60) = 128.
Sampled run: f(65) ≥ 139 and no set of size 140 in a 10 % sample of the high branches.

## Cost (8 threads on a shared machine, CPU seconds summed over threads)

| N | f | prover CPU | nodes | compact | full | checker CPU (compact) |
|---|---|---|---|---|---|---|
| 30 | 61 | 1.0 s | 0.14 M | — | 9.2 MB | 3 s |
| 40 | 82 | 6.7 s | 0.50 M | 1.8 MB | 84 MB | 11 s |
| 50 | 104 | 43 s | 2.4 M | 4.7 MB | 433 MB | 64 s |
| 55 | 116 | 68 s | 2.6 M | 7.6 MB | 1.1 GB | 135 s |
| 60 | 128 | 688 s | 16.7 M | 31.7 MB | 12.9 GB | > 1070 s (stopped at 10 min) |
| 65 | ≥ 139 | ≈ 7 000–8 000 s (sampled) | ≈ 135 M | ≈ 0.25 GB | — | — |

From N = 55 the cost grows about tenfold every five steps of N. Almost all of it is in the fixed-high
branches of long diameters (|B|² close to N²), whose greedy colouring bound is far above the real maximum,
so their trees deepen. Extrapolating ×1.6 per step of N and a checker at twice the prover, on 28 free cores:
N ≤ 70 about 6–7 h, N ≤ 72 about 16 h, N ≤ 73 about 26 h; compact certificates about 4 GB up to N = 70.
N = 100 is out of reach with this method (centuries). `run.sh` stops at 70 by default.

## Running the batch

`THREADS=28 ./run.sh` (variables: `NMIN` = 1, `NMAX` = 70, `FULL_UPTO` = 40, `OUT` = `results`). For each N it
skips a finished `results/N<N>/result.txt` with status EXACT, otherwise starts or resumes the prover (per-B
parts are written to a temporary name and renamed; the result file is written the same way and synced),
then runs the checker into `check.txt`. The first target is f(N − 1) − 1; if no set beats it the prover says
NO_WITNESS and `run.sh` lowers the target and starts that N again. `results/summary.txt` lists the verdicts.
