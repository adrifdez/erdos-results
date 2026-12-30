# Erdős problem 711: M(29) and M(30), program 1

Written by an AI (Claude Opus 5.5, Anthropic). No human has reviewed it.

This folder decides, for n = 29 and n = 30, how many windows of t consecutive integers admit no system of distinct
representatives of their multiples of 1, …, n, for t = 68, 69, …, and so M(n). The method is a full-period sweep over the
window start with an incremental bipartite matching. Everything is exact integer arithmetic.

## Files

| File | What it is |
|---|---|
| `sweep711.cpp` | the program (C++17): sweep, single window, single range, extension to longer lengths |
| `run.sh` | builds, runs the controls, runs the target; works from any directory |
| `controls.py` | every control with its expected value; exits non-zero if one fails |
| `production.py` | target driver: n = 29 and 30 from t = 68 upward, with confirmation sweeps |
| `common.py` | helpers shared by the two drivers (run a command, read piece files, read extension files) |
| `check_witness.py` | independent checker in plain Python, written from the definition |
| `MEASURE.md` | measured times and the estimate for n = 29 and 30 |
| `logs/` | logs of the control runs |

## Definitions and conventions

f(n, m) is the least L such that the open interval (m, m + L) contains distinct integers a_1, …, a_n with k | a_k
(Formal Conjectures `HasDivisibleDistinctTuple`). M(n) = max_m f(n, m). W_t(a) = {a, …, a + t − 1}. W_t(a) is *good* if
it has distinct x_1, …, x_n with k | x_k, and *deficient* otherwise. D_n(t) is the set of deficient starts a ∈ [0, Λ(n)),
with Λ(n) = lcm(1, …, n).

## Lemmas

**Lemma 1 (window form).** f(n, m) = 1 + min{t : W_t(m + 1) is good}. Hence M(n) ≥ t + 2 if some W_t(a) with a ≥ 1 is
deficient, and M(n) ≤ t + 1 if every W_t(a) is good.

*Proof.* The integers of (m, m + L) are m + 1, …, m + L − 1, that is W_{L−1}(m + 1). So the tuple exists for L exactly
when W_{L−1}(m + 1) is good, and f(n, m) − 1 is the least good length at m + 1. If W_t(a) is deficient with a ≥ 1, then
with m = a − 1 ≥ 0 no L ≤ t + 1 works, so f(n, m) ≥ t + 2. If every W_t(a) is good, then f(n, m) ≤ t + 1 for every m. ∎

**Lemma 2 (period).** W_t(a) is good if and only if W_t(a + Λ(n)) is good.

*Proof.* x ↦ x + Λ(n) is a bijection from W_t(a) onto W_t(a + Λ(n)) and k | x ⇔ k | x + Λ(n) for every k ≤ n, so it
maps systems of distinct representatives to systems of distinct representatives in both directions. ∎

Every a ≥ 1 is congruent to exactly one a' ∈ [0, Λ(n)), so the sweep over [0, Λ(n)) decides every window of length t
that occurs for some m ≥ 0 (a = 0 stands for a = Λ(n)).

**Lemma 3 (monotonicity).** If W_t(a) is good then W_{t+1}(a) is good. Hence D_n(t + 1) ⊆ D_n(t).

*Proof.* W_t(a) ⊂ W_{t+1}(a), so a system for the smaller window is one for the larger. ∎

Consequence used by the target: after one full sweep at t_0, for every t > t_0,
D_n(t) = {a ∈ D_n(t_0) : g(a) > t}, where g(a) is the least good length at a. The program computes g(a) for each
a ∈ D_n(t_0) by deciding W_t(a) for t = t_0 + 1, t_0 + 2, … from scratch, so the counts for every longer length come
out of one sweep. The largest deficient length is max g(a) − 1 and M(n) = max g(a) + 1 (Lemma 1).

**Lemma 4 (Hall and König; the certificate).** Let G be the bipartite graph between moduli {1, …, n} and positions of
the window, with k joined to its multiples. Let N be a maximum matching, F the set of moduli it leaves free, and R the set
of moduli reachable from F by alternating paths (unmatched edge from a modulus, matched edge back). Then the positions
adjacent to R are all matched, their partners are in R, and |N(R)| = |R| − |F|. In particular the window is good if and
only if F is empty, and when F is not empty R is a Hall obstacle: its multiples occupy fewer than |R| positions.

*Proof.* A position adjacent to a modulus of R is reachable. If it were free, the alternating path to it would be
augmenting and N would not be maximum (Berge). So it is matched, and its partner is reachable, hence in R. Matched
positions and their partners pair up, so N(R) is in bijection with R \ F. If F is empty, N is a system of distinct
representatives. If not, R violates Hall's condition, so no system exists. ∎

**Lemma 5 (canonical obstacle).** Let δ = |F|. Every set S with |S| − |N(S)| = δ contains R. When δ = 1, R is the unique
inclusion-minimal Hall obstacle of the window.

*Proof.* A matching matches at most |N(S)| moduli of S, so at least |S| − |N(S)| = δ moduli of S are free; there are
only δ free moduli, so F ⊆ S and every position of N(S) is matched into S. Starting from F and following an unmatched
edge we stay in N(S), and the matched edge back leads into S. So R ⊆ S. Any Hall obstacle S has |S| − |N(S)| ≥ 1 = δ,
and δ is the largest possible value (König), so for δ = 1 every obstacle contains R. ∎

The program reports R (from the plain matcher), so the obstacle it prints does not depend on the matching it found. The
controls use this to reproduce the published obstacle split for n = 28.

**Lemma 6 (one free vertex stays stuck).** If no augmenting path starts at a free modulus u for a matching N, and N' is
obtained from N by augmenting along a path P from another free modulus, then no augmenting path starts at u for N'.

*Proof.* Let Z be the set of vertices reachable from u by N-alternating paths. Positions in Z are matched (no augmenting
path from u) and their partners lie in Z; non-matching edges out of moduli of Z lead into Z. Suppose P meets Z and let
p_j be its last vertex in Z. If p_j is a position, it is not the free end of P (it is matched), so the next vertex of
P is its partner, which is in Z. If p_j is a modulus, the next edge of P is a non-matching edge, whose other end is in Z.
Both contradict the choice of j, so P avoids Z. Augmenting along P changes no edge incident to Z, so the alternating
exploration from u for N' is the same as for N, and it still reaches no free position. ∎

**Lemma 7 (one slide).** Let N be a maximum matching for W_t(a − 1) and pass to W_t(a): position a − 1 leaves and
position a + t − 1 enters. Let N' be N without the edge at a − 1 (if any). Every augmenting path for N' in the new
graph starts at the modulus k freed by the departure or ends at the new position a + t − 1.

*Proof.* An augmenting path that neither starts at k nor ends at the new position lies in the old graph without
a − 1, its endpoints are free for N too, and its edges have the same status for N and N' (they differ only at a − 1).
So it would be augmenting for N, against Berge. ∎

**Algorithm and its correctness.** In each piece the program builds a maximum matching for the first window from scratch
(Kuhn: one augmentation attempt per modulus, which is maximum by Lemma 6 and Berge). Then, for each slide:

1. If the leaving position is matched to k, it tries to give k a new partner: first the free multiple of k with the
   largest offset (an augmenting path of length 1), then a path of length 3 through each occupied multiple of k, then a
   full breadth-first search over alternating paths, which fails only if the alternating-reachable set has no free
   position. If all fail, k joins the free list.
2. If the free list is not empty, it tries a full search from every free modulus.

By Lemma 7 the only possible augmenting paths after a slide start at k or end at the new position, and in either case
start at a free modulus; step 1 and step 2 try every free modulus of the new graph, and by Lemma 6 a modulus whose
attempt failed cannot become augmentable later in the same slide. So after the slide no free modulus has an augmenting
path, and the matching is maximum (Berge). By induction every window of the piece ends with a maximum matching, and by
Lemma 4 it is reported deficient exactly when a modulus is free. When no modulus is free the matching itself, stored in
the program as the partner of every position, is an explicit system of distinct representatives of that window.

No filter is used: every window is decided by the matching. The choice of partner inside step 1 only affects speed.

**Lemma 8 (reflection, used only as a check).** W_t(a) is deficient if and only if W_t(1 − t − a) is.

*Proof.* x ↦ −x maps W_t(a) onto W_t(1 − t − a) and preserves divisibility. With Lemma 2, D_n(t) is closed under
a ↦ (1 − t − a) mod Λ(n). ∎

The sweep covers the whole period; the drivers check that every deficient start's reflection is also listed.

## Completeness

- The period [0, Λ(n)) is split into pieces [iL, min((i + 1)L, Λ)) with L = ⌈Λ/P⌉ and P = 1080 by default; for
  n = 27, …, 30, P divides Λ(n), so every piece has length Λ/1080 (74 364 290 starts for n = 27, 28 and
  2 156 564 410 for n = 29, 30). Each piece restarts the matching from scratch, so pieces are independent.
- Each piece file holds its range, its count and the list of deficient starts, and is written atomically (temporary
  file, fsync, rename). The reader refuses a missing piece, a header that does not match the plan, a start outside its
  piece, a count that differs from the list, or pieces whose lengths do not add up to Λ(n).
- With Lemmas 1–7 the list is exactly D_n(t_0). The extension recomputes every listed window from scratch with a second,
  plain matcher (adjacency lists and depth-first augmentation, no bit masks), refuses a listed window that it finds
  good, and computes g(a). By Lemma 3 this gives D_n(t) for every t ≥ t_0.
- Confirmation: production also sweeps the full period directly at the largest deficient length (when it is above
  t_0) and at the first empty length, and requires the same list.

## Checks inside the program

- `--self-check` verifies, after every slide, that every matched position is a multiple of its modulus, that each
  modulus appears exactly once (matched or free), that nothing lies outside the window, and that the plain matcher
  finds the same deficiency (so the incremental matching is maximum); for deficient windows it verifies the plain
  matcher's obstacle by counting positions.
- `--greedy-only` is the deliberately broken rule for the must-fail control: it keeps only augmenting paths of length 1.

## The checker

`check_witness.py` is plain Python and does not share code with the program. From the definition it lists the multiples
of each modulus in the window.

- `obstacle N T A S` confirms that the multiples of the moduli in S occupy fewer than |S| positions of W_T(A).
- `system N T A x1,…,xN` confirms distinct x_k in the window with k | x_k.
- `brute LOW HIGH --lists` computes, for each n, the least good length of every start over a full period by searching
  for a system with augmenting paths (lengths below n are skipped: they cannot hold n distinct numbers), and prints M(n)
  and the deficient starts at t = M − 2.
- `extend N T0 FILE` checks an extension file: obstacles at t_0 and at the last deficient length, the system at the
  least good length, and the summary counts.

## Controls (`controls.py`)

| Group | Content | Expected |
|---|---|---|
| checker | accepts a real system and a published obstacle; rejects a repeated element, a non-multiple, an element outside the window, a non-obstacle subset, the same set on a good window and a modulus above n | as stated |
| brute | Python brute force for n = 1…12: M(n) and the count at t = M − 2; the self-checked sweep gives the same list of starts, and 0 at t = M − 1 | M = 2, 3, 5, …, 23; counts 1, 2, 1, 1, 3, 2, 10, 15, 35, 28, 254, 210 |
| small | self-checked full periods for n = 13…16 at M − 2 and M − 1; self-checked ranges for n = 20, 24, 28, 29, 30 | 2312, 2000, 1716, 3021 and 0 |
| table | full sweeps n = 17…26 at M − 2 and M − 1, reflection closure | the published table and 0 |
| big | n = 27, 28 at M − 2 and M − 1: counts, the 8-range counts, first and last start for n = 27, the published windows, the obstacle split, the checker on every window | 1292 and 41 344; 161, 162, 162, 161, 161, 162, 162, 161 and 5168 × 8; {21,…,27} × 1292; {22,24,25,26,27,28} × 29 716 and {22,23,24,25,26,28} × 11 628; 0 |
| derive | sweep at t = M − 3 for n = 17…28 and derive M − 2 and M − 1 through the extension | the published counts and 0 |
| witness | published windows decided by the program and confirmed by the checker; local sweeps around the n = 29, 30 witnesses find them | W_68(21 348 171 603) deficient and W_69 good for n = 29, W_68(3 298 730) deficient for n = 29, 30, and the n = 17, 27, 28 windows |
| mustfail | the greedy-only rule changes the counts for n = 16 (t = 29, 30) and n = 20 (t = 41) | a different count |

## How to run

| Command | What it does |
|---|---|
| `./run.sh` | build, controls, then n = 29 and 30 from t = 68 (8 threads) |
| `THREADS=28 ./run.sh` | the same with 28 threads |
| `THREADS=28 SKIP_CONTROLS=1 ./run.sh` | production only |
| `THREADS=2 ONLY_CONTROLS=1 ./run.sh` | controls only |
| `CONTROL_GROUPS=checker,brute,small ./run.sh` | only some control groups |
| `DERIVE_BIG=1 ./run.sh` | also derive n = 27, 28 from t = M − 3 |
| `CONFIRM=0 ./run.sh` | skip the direct confirmation sweeps |
| `TARGET_N=29 ./run.sh` | only n = 29 |
| `OUT=/some/dir ./run.sh` | output elsewhere (default: `out/` next to `run.sh`) |

The run can be stopped and restarted: finished pieces are kept and skipped. Results:

- `out/production/nNN_tTTT/pNNNNN.txt`: one file per piece (range, count, wall and CPU seconds, deficient starts).
- `out/production/nNN_tTTT/progress.log`: one line per finished piece, in finishing order.
- `out/production/extend_nNN_t068.txt`: counts for every length from 68 up, the obstacle histogram at t = 68, and one
  line per deficient start with its obstacle at 68, its last deficient length with obstacle and offsets, its least
  good length and a system there.
- `out/production/result_nNN.txt`: summary, including every window at the largest deficient length with its obstacle.

Single windows: `./sweep711 window 29 68 21348171603`. Single ranges: `./sweep711 range 29 68 LO HI [--self-check]`.

The program needs x86-64 with BMI1 (`tzcnt`) and t ≤ 126, n ≤ 32.

## Measured times and logs

About 8 ns per window for n = 27…29 and 9 ns for n = 30 on the compute VM; a full sweep for n = 29 or 30 is 5–6 CPU
hours, and the default production (t = 68 plus one confirmation length, both n) about 22 CPU hours. Details in
`MEASURE.md`.

- `logs/controls_20261230T183057Z_2threads.log`: the full control run (144 checks passed, 0 failed, 3148 s with 2
  threads). Absolute paths in it were shortened to `.`.
- `logs/extend_summaries/`: the summary part of every extension file produced by the controls.
- `logs/measure_n29_n30.log`: the sample timing runs of `MEASURE.md`.
