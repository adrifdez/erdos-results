# Erdős #840: s(k, n) for k = 10..13 — first program

## Quantity computed

For k ≥ 1 and n ≥ k,

    s(k, n) = max { |A + A| : A ⊆ {1, …, n}, |A| = k },   A + A = {a + b : a, b ∈ A} (a = b allowed),

and, for every diameter D,

    g(k, D) = max { |A + A| : A ⊆ {0, …, D}, |A| = k, 0 ∈ A, D ∈ A },

so that s(k, n) = max over D ≤ n − 1 of g(k, D). Write C = C(k+1, 2) and loss(A) = C − |A + A|.
The program computes, for every k = 3..13 and every D from k − 1 until the first D with
g(k, D) = C (that D is the optimal Golomb ruler length G(k); it is an output, not an input),
the exact g(k, D), one witness, and the number of sets attaining it with diameter exactly D,
counting a set and its reflection D − A separately (a symmetric set counts once).

## Files

| file | what |
|---|---|
| `s840.c` | exact branch and bound (C, pthreads), resumable checkpoint per (k, D, loss threshold) |
| `check_witness.py` | recomputes every witness from the definition, rebuilds s(k, n), thresholds, least diameter per loss; `--validate` compares with the published values |
| `brute_small.py` | plain enumeration of all sets for small (k, D); compares g and counts with the out files |
| `cnf840.py` | CNF generator from the definition (whole box, fixed diameter, cubes), decoder, brute-force self-test |
| `certify_thresholds.py` | for each threshold: CNF → CaDiCaL with DRAT → drat-trim, optionally split into cubes |
| `controls.sh` | controls that must pass and controls that must fail; prints PASS/FAIL per control |
| `run.sh` | full run (short lane, ≤ 8 threads, resumable): B&B, checker, controls, DRAT certificates |
| `out/k{k}.txt` | `D g a_1 … a_k count`, one line per D (written by the run) |
| `out/stats_k{k}.txt` | `D loss g count nodes cpu_seconds wall_seconds` |
| `ckpt/k{k}.ckpt` | checkpoint: `R D L nodes cpu wall` (no set with loss ≤ L) and `S D L nodes cpu wall g count a_1 … a_k` |

The out format is `D g a_1 … a_k count`: the witness is the k numbers between g and count (no
literal word "witness"). `count` is always computed.

## Branch and bound

### Search space and symmetry

A set is written 0 = a_1 < a_2 < … < a_k = D. The search fixes 0 and D and chooses the interior
elements a_2 < a_3 < … < a_{k−1} in increasing order. Reflection ρ(A) = D − A preserves 0, D ∈ A,
|A| and |A + A|. The search is restricted to sets with a_2 ≤ D − a_{k−1}, which is the same as
"every interior element lies in [a_2, D − a_2]". If a_2 < D − a_{k−1}, then ρ(A) has second
element D − a_{k−1} > a_2 = D − (second largest of ρ(A)), so ρ(A) is outside the restricted space
and A is counted with weight 2 (ρ(A) ≠ A). If a_2 = D − a_{k−1}, both A and ρ(A) satisfy the
condition and are each visited (once, if ρ(A) = A) with weight 1. So the weighted count is the
number of maximizers with both orientations. The witness reported is the lexicographically
smallest set of the restricted space with minimal loss (deterministic, independent of threads).

### Exact loss increment

For a set P and x ∉ P define

    c_P(x) = #{ p ∈ P : x + p ∈ P + P } + [2x ∈ P + P].

The sums x + p (p ∈ P ∪ {x}) are |P| + 1 distinct numbers; each one already in P + P adds one to
the loss and each new one adds nothing, so loss(P ∪ {x}) = loss(P) + c_P(x) exactly. If P ⊆ P'
then P + P ⊆ P' + P', hence c_{P'}(x) ≥ c_P(x) (monotonicity).

### Lower bound (all of it is proved here)

Let A = P ⊔ F. For a sum t let α = number of pairs {a, b} ⊆ P with a + b = t (a = b allowed),
γ the same for F, and β = #{(p, f) ∈ P × F : p + f = t}. Then loss(A) = Σ_t (α + β + γ − 1)⁺ and,
checking the four cases α ≥ 1 or 0, γ ≥ 1 or 0,

    (α + β + γ − 1)⁺ = (α − 1)⁺ + (γ − 1)⁺ + β·[α + γ ≥ 1] + (β − 1)⁺·[α + γ = 0] + [α ≥ 1]·[γ ≥ 1].

Summing over t and dropping non-negative terms,

    loss(A) ≥ loss(P) + loss(F) + Σ_{t ∈ P+P} β(t) + |(P + P) ∩ (F + F)|.

Here Σ_{t ∈ P+P} β(t) = Σ_{f ∈ F} #{p ∈ P : f + p ∈ P + P}, and |(P + P) ∩ (F + F)| ≥
#{f ∈ F : 2f ∈ P + P} because f ↦ 2f is injective. Therefore

    (★)  loss(A) ≥ loss(P) + loss(F) + Σ_{f ∈ F} c_P(f).

At a search node, P = {0, D, a_2, …, a_m} is what has been placed and F is the set of the r
interior elements still to be chosen; all of F lies in the interval I = (a_m, hi], where
hi = D − a_2 (the symmetry condition; before a_2 is chosen, hi = D − 1). Two consequences of (★):

1. Σ_{f ∈ F} c_P(f) ≥ the sum of the r smallest values of c_P over I (F is r distinct points of I).
2. loss(F) ≥ λ(r, |I|), where λ(r, m) = C(r+1, 2) − s(r, m) (F is an r-set inside |I| consecutive
   integers; translation does not change |F + F|).

So every completion has loss ≥ loss(P) + λ(r, |I|) + (sum of the r smallest c_P on I), and the node
is cut when this exceeds the threshold L. Before descending into a child x, the program uses the
same bound for P ∪ {x}: loss(P) + c_P(x) + λ(r − 1, hi' − x) + (sum of the r − 1 smallest c_P on
(x, hi']), which is valid because c_{P ∪ {x}} ≥ c_P pointwise. As x grows, the interval (x, hi']
shrinks, so λ(r − 1, ·) (s is non-decreasing in m) and the sum of the smallest values can only grow;
when loss(P) + λ + (smallest sum) already exceeds L, the loop over x stops. At the last level
(r = 1) the final loss is exactly loss(P) + c_P(x), so the leaves are counted without error.

λ(0, m) = λ(1, m) = λ(2, m) = 0 for m ≥ r (two distinct numbers have three distinct pairwise sums);
λ(r, m) = ∞ for m < r. For r ≥ 3, λ(r, ·) is taken from column r of the same run: s(r, m) = max of
g(r, D') over D' ≤ m − 1, and 0 is used past the computed range of an unsaturated column. Column k
only uses λ(r, ·) with r ≤ k − 3, so the columns are computed in order k = 3, 4, …, 13, and the
bound is valid by induction. The second program, written separately, checks all values.

c_P on I is computed for all points at once with bit-parallel counters: for each p ∈ P the window
of P + P shifted by p is added into four bit planes, plus the set {y : 2y ∈ P + P}.

### Exact minimum and counts

For each (k, D) the program runs the search with thresholds L = L₀, L₀ + 1, … where
L₀ = max(0, C − (2D + 1), last refuted threshold + 1) (|A + A| ≤ 2D + 1 since A + A ⊆ [0, 2D]).
A threshold with no solution is recorded as refuted (`R` line). The first threshold with solutions
is the minimum loss, and the weighted count at that threshold is exactly the number of minimizers.

### Parallelism and checkpoints

The tree is cut at depth min(3, k − 3) interior elements; the prefixes are generated in order and
taken by up to 8 threads from an atomic counter; per-prefix results are merged in prefix order.
Each finished threshold appends one flushed line to `ckpt/k{k}.ckpt`. On restart, a last line
without its newline is dropped, `S` lines are re-verified (witness sorted, endpoints, |A + A|, loss),
and every D resumes after its last refuted threshold. Tested: a run killed during k = 12 and a
checkpoint with a truncated last line both resume to byte-identical out files.

## CNF certificates

For a value v taken by s(k, ·) with threshold T (least n with s(k, n) ≥ v), the certificate is
that s(k, T − 1) < s(k, T − 1) + 1 ≤ v, i.e. that there is no A ⊆ {0, …, T − 2} with |A| = k and
|A + A| ≥ s(k, T − 1) + 1. Together with the witness of g(k, T − 1) = s(k, T) this fixes T.

`cnf840.py` encodes, for a box {0, …, N − 1}: variables x_i (i ∈ A), x_0 = 1 (translation), pair
variables p_ij → x_i, p_ij → x_j (i < j), sum variables y_t → ∨ p_ij (i + j = t) ∨ x_{t/2}, exactly k
of the x_i (two Sinz sequential counters, ≤ k on x and ≤ N − k on ¬x), and at least v of the y_t
(sequential counter on ¬y). If A exists, x = 1_A, p_ij = x_i x_j, y_t = [t ∈ A + A] satisfies it;
conversely any model gives a set with |A| = k and |A + A| ≥ #{t : y_t} ≥ v. So the formula is
satisfiable iff such an A exists.

Reflection breaking (whole box): with M_w meaning "w is the largest element" (clause
¬x_w ∨ x_{w+1} ∨ … ∨ M_w) and q_g → x_1 ∨ … ∨ x_g, the clauses ¬M_w ∨ ¬x_i ∨ q_{w−i} (w − i < i < w)
say a_2 ≤ w − a_{k−1}. Any A or its reflection max(A) − A satisfies this, and then M_w = [w = max A],
q_g = [A ∩ [1, g] ≠ ∅] satisfy every added clause, so satisfiability is unchanged.

Split by cubes (`--split second`): an A with min 0 has a largest element D ≤ N − 1 and, after a
possible reflection, a_2 ≤ D − a_{k−1}. The cube (D, a_2) fixes x_D = 1, x_i = 0 for i > D (the box
is {0, …, D}), x_1 = … = x_{a_2 − 1} = 0, x_{a_2} = 1 and x_i = 0 for D − a_2 < i < D. These cubes,
for D = k − 1, …, N − 1 and a_2 = 1, …, ⌊D/2⌋, cover every case; diameters with 2D + 1 < v are
impossible because A + A ⊆ [0, 2D] and are not sent to the solver. `--split pair` also fixes
a_{k−1}. The self-test (`cnf840.py selftest`) checks every formula type, and that the cubes of each
diameter together are SAT exactly when the brute force says so, on all k = 3..5 with boxes ≤ 10.

Every UNSAT formula is solved by CaDiCaL with a DRAT proof and checked with drat-trim; a cube
that hits the time limit leaves its threshold NOT-CERTIFIED.

## Running

    bash run.sh                       # full run: k = 3..13, then checker, controls, DRAT certificates
    KMAX=12 bash run.sh               # stop after column 12
    DIAMETER_LIMITS="13:90" bash run.sh   # cut column 13 at D = 90 (the checker then skips its saturation test)
    CERTIFY=0 bash run.sh             # skip the CNF/DRAT part
    bash controls.sh                  # controls only (uses ckpt/ and out/ of the run when present)

`run.sh` compiles `s840.c` with gcc, uses at most `THREADS` (default 8) threads and 8 solver
processes, and needs only `CADICAL` and `DRAT_TRIM` (default `cadical`
and `drat-trim` on the PATH). It resumes the branch and bound from `ckpt/` and the
certificates from `logs/drat_k{k}.summary`. It exits non-zero if the checker, a control or a proof
check fails, or if a cube that the branch and bound says is impossible comes out SAT. A cube that
reaches the time limit (`CERTIFY_LIMIT`, default 900 s) only leaves its threshold NOT-CERTIFIED.
Proofs are deleted after drat-trim accepts them (they are large: about 0.4 to 1.2 GB per hard
threshold); `logs/drat_k{k}.detail` keeps, for every cube, the SHA-256 of the CNF and of the
verified proof, so they can be regenerated (CaDiCaL 1.9.5 is deterministic) and compared.
`CERTIFY_ARCHIVE=1` keeps them gzipped in `certificates/`.

## Controls

`controls.sh` recomputes k = 3..10 in `controls_work/` and prints one PASS/FAIL line per control:

- the checker accepts the genuine columns and the published k = 10 values;
- the checker rejects four altered out files (a_3 of the D = 55 Golomb ruler set to 2; a_4 of the
  D = 39 threshold witness moved from 8 to 9; the largest element of the D = 46 witness set to 45;
  the D = 50 row claiming g = 55);
- at the k = 10 thresholds D = 39, 46, 50 the B&B finds nothing with |A + A| ≥ g + 1 and finds
  exactly 2 sets with |A + A| ≥ g, the first being the out-file witness; at D = 55 it finds the 2
  Golomb rulers, at D = 54 none;
- with the run's `ckpt/` and `out/`, the same two probes at the last threshold below saturation of
  k = 11, 12, 13;
- brute force agrees on g and counts (`brute_small.py`);
- `cnf840.py selftest`: 831 formulas (whole box with and without reflection breaking, fixed
  diameter, both cube splits) agree with brute force on k = 3..5, boxes up to 10;
- k = 10, box [0, 29], |A + A| ≥ 50 = s(10, 30) + 1 is UNSAT and drat-trim verifies the proof;
  box [0, 30] with |A + A| ≥ 51 = s(10, 31) is SAT and the decoded set is accepted; box [0, 29]
  with 49 is SAT;
- drat-trim rejects the proof truncated to half its length, an empty proof, and the proof checked
  against the satisfiable box [0, 30] formula.

Output of the last development run: every line PASS, `CONTROLS PASS`.

## Results of the development runs (before the full run)

Branch and bound, k = 3..12 complete and k = 13 for D ≤ 52, plus single diameters of k = 13.
The full k = 13 column is produced by `run.sh`.

- Saturation found by the program itself: G(k) = 3, 6, 11, 17, 25, 34, 44, 55, 72, 85 for
  k = 3..12, and g(13, 106) = 91 with 2 sets (the known ruler 0 2 5 25 37 43 59 70 85 89 98 99 106
  and its mirror); g(13, 105) = 90 (no 13-mark Golomb ruler of length 105).
- k = 10 reproduces the published column and the counts 2 at n = 40, 47, 51, 56.
- s(11, 37) = 59, s(12, 37) = 64, s(13, 37) = 69.
- Brute force agrees on g and counts for every D of k ≤ 7 and the small D of k = 8..10.

Thresholds (value v → least n with s(k, n) ≥ v; count = maximizers with diameter n − 1, both
orientations), for n ≥ 38:

| k | thresholds |
|---|---|
| 10 | 52 → 40 (2), 53 → 47 (2), 54 → 51 (2), 55 → 56 (2) |
| 11 | 61 → 39 (1), 62 → 45 (2), 63 → 53 (2), 64 → 58 (2), 65 → 66 (2), 66 → 73 (4) |
| 12 | 65 → 38 (2), 67 → 39 (1), 69 → 41 (1), 71 → 46 (2), 73 → 49 (8), 74 → 60 (6), 75 → 69 (4), 76 → 76 (6), 77 → 83 (2), 78 → 86 (2) |
| 13 (n ≤ 53) | 71 → 39 (4), 73 → 41 (5), 74 → 42 (2), 75 → 44 (6), 77 → 46 (2), 79 → 47 (2), 80 → 50 (2), 81 → 53 (18) |

Least diameter with loss ≤ L (|A + A| ≥ C(k+1, 2) − L):

| k | L=0 | L=1 | L=2 | L=3 | L=4 | L=5 | L=6 |
|---|---|---|---|---|---|---|---|
| 10 | 55 | 50 | 46 | 39 | 30 | 30 | 29 |
| 11 | 72 | 65 | 57 | 52 | 44 | 38 | 38 |
| 12 | 85 | 82 | 75 | 68 | 59 | 48 | 48 |

Cost of the branch and bound (CPU seconds, AMD EPYC 7502P cores, shared with other jobs):
k = 10: 2.3; k = 11: 33; k = 12: 437 (largest single D: 36 s at D = 81); k = 13, D ≤ 52: 151.
k = 13 single diameters: D = 40: 6, 50: 10, 60: 8, 75: 51, 80: 144, 85: 135, 90: 332, 95: 229,
98: 364, 100: 508, 102: 133, 105: 224, and D = 106 at loss 0: 25. Interpolating gives about
7 400 CPU seconds for the whole k = 13 column (uncertainty about ±50 %), i.e. 15 to 30 minutes
of wall time on 8 dedicated threads, roughly double that if the 8 cores are shared.

DRAT certificates (cubes by (D, a_2), each solve limited to 600 s in these tests; "solve" and
"check" are sums of CPU seconds over the cubes):

| k | thresholds T | result |
|---|---|---|
| 10 | ≤ 31 | certified (T ≤ 21 by the counting bound: A+A lies in [0, 2D]; the others under 4 s) |
| 10 | 40 | certified: 205 cubes, solve 780 s (largest 205 s), check 885 s, proofs 0.44 GB |
| 10 | 47 | not certified: cubes (D = 45, a_2 = 1, 2, 3) exceed 600 s; a_2 = 4..8 take 328, 177, 143, 65, 32 s |
| 10 | 51, 56 | not certified: the whole-box formula exceeds 600 s; cubes not tried |
| 11 | ≤ 39 | certified (T = 39: solve 30 s) |
| 11 | 45 | certified: 237 cubes, solve 1865 s (largest 468 s), check 1881 s, proofs 1.0 GB |
| 11 | 53, 58, 66, 73 | not tried (expected beyond 10 minutes per cube) |
| 12 | ≤ 41 | certified (T = 41: solve 27 s) |
| 12 | 46 | certified: 195 cubes, solve 613 s (largest 177 s), check 531 s |
| 12 | 49 | certified: 246 cubes, solve 1267 s (largest 447 s), check 1697 s, proofs 1.2 GB |
| 12 | 60 and above | not tried |
| 13 | ≤ 47 | certified (T = 44: 23 s, 46: 104 s, 47: 77 s) |
| 13 | 50 | certified: 196 cubes, solve 350 s (largest 114 s), check 417 s |
| 13 | 53 | not certified: cube (D = 51, a_2 = 1) exceeds 600 s |
| 13 | above 53 | not tried |

The hardest cube roughly doubles with each extra unit of box length near the top of what is
reachable. `--split pair` (also fixing a_{k−1}) is implemented and self-tested but was not timed;
it is the natural next step for k = 10, T = 47 and k = 13, T = 53.
