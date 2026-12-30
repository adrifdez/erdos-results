# Program 2 for M(16), Erdős problem 32: parity split

This folder decides whether some set of k shifts A ⊆ Z≥0 covers [2, N], that is, every integer
2 ≤ n ≤ N is n = p + a with p prime and a ∈ A. The target is k = 16, N = 1272: if no such set
exists, M(16) = 1271, because {0,1,5,7,8,14,16,17,21,25,45,60,144,206,208,279} covers [2, 1271].

The method splits a cover by the parity of its shifts. Each parity class is searched as a separate,
smaller covering problem, and the two are joined through the integers that each side leaves to the
prime 2 ("holes").

## Files

| File | Role |
|---|---|
| `src/split32.cpp` | the search (C++17, integer arithmetic only, exact sieve) |
| `driver.py` | cuts each search into pieces, runs them on `THREADS` workers, records each finished piece, resumes |
| `check_witness.py` | checker written from the definition (plain Python, own sieve) |
| `controls.py` | the controls, each with its expected result; writes `controls_report.json` |
| `measure.py` | timings (k = 13, 14, 15 at M(k)+1) and the sampled estimate for k = 16 |
| `measure.json`, `measure_sample.json`, `controls_report.json`, `controls_measures.json`, `controls.log` | recorded measurements and control results |
| `run.sh` | build, controls, target |
| `MEASURE.md` | measured times and the estimate for k = 16, N = 1272 |

## How to run

```
THREADS=8 ./run.sh                 # build, check the 1271 witness, controls, then the target
SKIP_CONTROLS=1 THREADS=28 ./run.sh  # resume the target after the controls have passed
```

The driver restarts a worker process that dies (for example if it is killed) and retries its piece,
up to three times, before giving up.

`run.sh` compiles `split32`, checks the published 16-shift witness for [2, 1271] with
`check_witness.py`, runs `controls.py` (stops if any control fails), then
`driver.py target --N 1272 --k 16`. The target state lives in `state/target_1272_16/`:

- `N1272/pieces_j<j>.txt`: the pieces of split j (one path per line);
- `N1272/done.txt`: one line per finished piece, with its outer and inner node counts, number of
  outer leaves, result and time; written and flushed as each piece finishes (fsync every 5 s);
- `N1272/summary.json`, `N1272/per_split.txt`: totals;
- `RESULT.txt`: the conclusion.

Stopping the run (Ctrl-C or kill) loses only the pieces that were running; running `run.sh` again
(or the same `driver.py` line) skips every piece already in `done.txt`. If N = 1272 turns out to be
covered, the driver prints and checks the cover, then continues with N = (reach of that cover) + 1
until some N has no cover; `RESULT.txt` then gives M(16).

Direct use of the binary:

```
./split32 decide N k            # all splits in one process, stops at the first cover
./split32 pieces N k j depth    # list the pieces of split j
./split32 run N k j path        # run one piece ("." is the whole split)
./split32 serve N k             # read "j path" lines on stdin, print one result line per piece
flags: --broken (deliberately wrong mod-3 bound, for the must-fail control),
       --no-exclusion, --no-cross (switch off two pruning rules, for agreement controls)
```

Every cover the program reports is first rechecked inside `split32` from the definition (exact
sieve, all n in [2, N]) and then again by `check_witness.py` in the driver and in the controls.

## The decomposition

Let A be a cover of [2, N], E = A ∩ 2Z (j shifts) and O = A ∩ (2Z + 1) (k − j shifts).

**Lemma 1 (parity).** Let n = p + a with p prime. If p is odd, n and a have opposite parity. If
p = 2, then a = n − 2 has the parity of n.

*Proof.* n − a = p, and p is odd unless p = 2. ∎

Hence an odd n is covered exactly when n − e is an odd prime for some e ∈ E, or n − 2 ∈ O; an even
n is covered exactly when n − o is an odd prime for some o ∈ O, or n − 2 ∈ E. For n = 2, n − o ≥ 3
is impossible, so 2 is covered exactly when 0 ∈ E. In particular every cover has 0 ∈ E and j ≥ 1.

**Normalised sides.** Both parity classes become the same kind of problem: even shifts s ≥ 0,
odd targets m ≥ 3, and "s covers m" when m − s is an odd prime.

- Side A: shifts E, targets the odd n in [3, N].
- Side B: shifts S = O − 1 = {o − 1 : o ∈ O}, targets m = n − 1 for the even n in [4, N], i.e. the
  odd m in [3, N − 1]. Then n − o = m − s, so o covers n through an odd prime exactly when s covers m.

For a side with shift set S and target range [3, X], the **holes** H(S) are the targets that no
shift of S covers. By Lemma 1, (E, O) is a cover exactly when

1. 0 ∈ E;
2. every hole n of side A has n − 2 ∈ O, i.e. H_A(E) − 3 ⊆ S;
3. every hole m of side B (even n = m + 1) has n − 2 = m − 1 ∈ E, i.e. H_B(S) − 1 ⊆ E.

So the two sides interact only through their holes: a hole of one side is one prescribed shift of the
other side.

**Coordinates used by the program.** Target t = (m − 3)/2, shift u = s/2. Then u covers t exactly
when t − u ∈ Q = {(p − 3)/2 : p odd prime ≤ X}. Each side is a bitset problem on T = (X − 1)/2
targets and the shifts u = 0 … T − 1 (a larger shift covers no target of its side).

## Pruning lemmas (one side)

At a search node of one side: U is the set of targets still to be covered, r the number of shifts
still allowed, b the number of holes still allowed, and Λ the set of shifts still allowed (not
forbidden, see below). A *completion* is a set R ⊆ Λ with |R| ≤ r and |U \ cov(R)| ≤ b. For u ∈ Λ,
gT(u) = |U ∩ cov(u)|.

**Lemma 2 (classes mod 3).** For an odd prime p and q = (p − 3)/2: q = 0 iff p = 3; q ≡ 1 (mod 3)
iff p ≡ 2 (mod 3); q ≡ 2 (mod 3) iff p ≡ 1 (mod 3); no q > 0 is ≡ 0 (mod 3).

*Proof.* p = 2q + 3 ≡ 2q (mod 3), and p ≡ 0 (mod 3) only for p = 3. ∎

So a shift u of class d = u mod 3 covers targets of class d + 1 only through primes p ≡ 2 (mod 3),
of class d + 2 only through primes p ≡ 1 (mod 3), and in its own class d only the single target
t = u (p = 3). This is the mod-6 lemma of Txena's SUBMISSION_DRAFT.md restricted to one parity (on
one side all shifts have one parity, so only the residue mod 3 remains). For u of class d let
g1(u) = |U_{d+1} ∩ cov(u)|, g2(u) = |U_{d+2} ∩ cov(u)|, g3(u) = [t = u is in U], where U_c are the
targets of U of class c; gT = g1 + g2 + g3. Let K1_d(n), K2_d(n), K3_d(n), KT_d(n) be the sums of
the n largest values of g1, g2, g3, gT over the shifts of Λ of class d (missing terms count 0).

**Lemma 3 (bound).** If a completion exists, there are n_0 + n_1 + n_2 = r with

- (i) Σ_c max(0, |U_c| − K1_{c−1}(n_{c−1}) − K2_{c−2}(n_{c−2}) − K3_c(n_c)) ≤ b, and
- (ii) |U| − Σ_d KT_d(n_d) ≤ b.

*Proof.* Let R be a completion and n_d the number of its shifts of class d, then raise any n_d until
the sum is r (all K are non-decreasing in n). By Lemma 2 the targets of class c covered by R are
covered by class-(c − 1) shifts through g1, by class-(c − 2) shifts through g2, or by class-c shifts
through p = 3, so at most K1_{c−1} + K2_{c−2} + K3_c of them are covered; the rest of U_c are holes,
and in total at most b targets of U are holes. For (ii), |U ∩ cov(R)| ≤ Σ_{u∈R} gT(u) ≤ Σ_d KT_d(n_d). ∎

The program checks every (n_0, n_1, n_2) and cuts the node when none satisfies both.

**Lemma 4 (exclusion).** If gT(u) + (sum of the r − 1 largest gT over Λ) < |U| − b, no completion
contains u, and u is removed from Λ for the whole subtree.

*Proof.* If u ∈ R, |U| − b ≤ |U ∩ cov(R)| ≤ gT(u) + Σ_{v∈R, v≠u} gT(v), and the last sum is at most
the r − 1 largest values over Λ. Below this node U only shrinks, so gains only drop. ∎

**Lemma 5 (dead targets).** A target of U covered by no shift of Λ is a hole in every completion.
If more than b such targets are found (the program looks at the 32 smallest targets of U, or all of
them when |U| ≤ 64), the node has no completion. Shifts with gT(u) = 0 are dropped from Λ: they
cover nothing in U now or below.

## The side search and why it is complete

The search branches on one target t ∈ U (the one with the fewest shifts of Λ that cover it, among
the 32 smallest targets of U, or among all of U when |U| ≤ 64). Let c_1, c_2, … be the shifts of Λ covering t, in decreasing gT. Child i
adds c_i to the set and forbids c_1 … c_{i−1} in its subtree; the last child (when b > 0) declares t
a hole and forbids all c_i. These children partition the completions of the node: in a completion,
either some c_i is used (then exactly child i, for the first such i, keeps it), or none is, and then
t is a hole. With one shift left the program lists every u ∈ Λ with gT(u) ≥ max(1, |U| − b), plus
"no further shift" when |U| ≤ b; with two left it does the same for each child of the last branching
without building the child node.

**Lemma 6 (path).** Let S* be a set of at most `budget` shifts of the side (containing 0 on side A)
with |H(S*)| ≤ hole budget. Then the search reaches a leaf (S, H) with S ⊆ S* and H = H(S) = H(S*).

*Proof.* Walk down from the root keeping the invariant "no element of S* is forbidden, the chosen
shifts are in S*, the declared holes are in H(S*)". At a branching on t: if some allowed shift of S*
covers t, take the child of the first such c_i (c_1 … c_{i−1} are not in S*, so the invariant holds);
otherwise no shift of S* covers t at all (none was forbidden or dropped: dropped shifts cover nothing
of U), so t ∈ H(S*) and we take the hole child, which exists because the declared holes stay within
H(S*). The elements of S* not yet chosen that still cover something form a completion of every node
on the way, so Lemmas 3 to 5 never cut the walk (they only remove nodes or shifts that are in no
completion). The walk ends at a listed leaf: when one shift is left, S* has at most one more element
covering something in U, and it is listed (its holes in U are holes of S*, so they fit in b). At the
leaf every target is covered by S or declared a hole, and each declared hole is in H(S*); hence
H(S) ⊆ H(S*), while S ⊆ S* gives H(S*) ⊆ H(S). ∎

## Joining the sides

For each split j = |E| ∈ [1, k] the program searches one side completely (the *outer* side) and, at
each outer leaf, searches the other side (the *inner* side) with everything the leaf fixes. The outer
side is A when j ≤ k − j (the side with fewer shifts), otherwise B.

**Outer A** (budget j shifts with 0 forced, hole budget k − j): at a leaf (S_A, H_A), the inner side
B gets the forced shifts F = H_A − 3, budget k − j − |F| further shifts, target set
{side-B targets} \ cov(F) \ ((S_A \ {0}) + 1), and hole budget j − |S_A|.
**Outer B** (budget k − j shifts, hole budget j − 1): at a leaf (S_B, H_B), the inner side A gets the
forced shifts F = {0} ∪ (H_B − 1), budget j − |F|, targets {side-A targets} \ cov(F) \ (S_B + 3),
and hole budget k − j − |S_B|.

**Lemma 7 (join).** For each split j, a cover with |E| = j, |O| = k − j exists if and only if some
outer leaf has an inner solution; the cover is then E′ = S_A ∪ {inner holes − 1},
O′ = (F ∪ inner shifts) + 1 for outer A, and the mirror image for outer B.

*Proof (outer A; outer B is symmetric).* Only if: take the cover, S* = E. Lemma 6 gives a leaf
(S_A, H_A) with S_A ⊆ E, 0 ∈ S_A, H_A = H_A(E). Condition 2 gives F = H_A − 3 ⊆ S, so |F| ≤ k − j and
S \ F has at most k − j − |F| elements. A side-B target not covered by F and not in (S_A \ {0}) + 1 is
covered by S \ F or is a hole of S; such a hole m has m − 1 ∈ E \ S_A by condition 3, and there are
at most j − |S_A| of those. So S \ F is a solution of the inner problem, and by Lemma 6 (inner side,
no forced shift 0) the inner search finds one. The hole budget k − j of the outer search is right
because the holes of side A map injectively into S, which has k − j elements; the hole budget j − 1
of outer B is right because the holes m of side B map injectively into E \ {0} (m − 1 ≥ 2).
If: with E′, O′ as stated, |E′| ≤ j and |O′| ≤ k − j. Side A: E′ ⊇ S_A so H_A(E′) ⊆ H_A, and each
h ∈ H_A has h − 2 = (h − 3) + 1 ∈ O′. Side B: each target is covered by F ∪ inner shifts, or is
m = s + 1 with s ∈ S_A ⊆ E′ (covered by s + 2), or is an inner hole m with m − 1 ∈ E′. And 0 ∈ E′
covers n = 2. ∎

**Lemma 8 (cross bound, prunes the outer search).** At an outer node with chosen shifts C, declared
holes D and r outer shifts left, in any cover below it the partner (inner) side contains the forced
shifts F_P (F0 = ∅ for outer A, {0} for outer B, plus the image of D), has at most
partnerBudget − |F_P| further shifts, and every partner target not covered by F_P and not at a
position of C is covered by those shifts or sits at the position of one of the at most r other outer
shifts. So Lemma 3, applied to the partner with U_P = (partner targets) \ cov(F_P) \ pos(C),
r_P = partnerBudget − |F_P|, b_P = r and Λ = all partner shifts, must hold. The program applies it at
nodes where a hole was just declared and at nodes with r ≤ 2.

*Proof.* As in Lemma 7, the partner's set contains F_P and the partner's holes sit at positions of the
outer final set, which is C plus at most r further shifts (the pads included). Lemma 3 is then a
necessary condition for the partner. ∎

**Completeness.** M(k) ≥ N iff some split j ∈ [1, k] has a cover with |E| = j, |O| = k − j (pad a
smaller cover with unused shifts; Lemma 7 allows fewer). Every split is searched; within a split the
outer search reaches every leaf of Lemma 6, Lemma 8 cuts only nodes below which no cover exists, and
the inner search is complete by Lemma 6. So `result=none` for all splits means no set of at most k
shifts covers [2, N].

**Pieces.** `split32 pieces N k j d` lists every node of the outer search of split j that survives the
cuts at depth d, plus every surviving node above depth d that is handled without further branching
(at most two shifts left, or a leaf). The node is named by its path of child indices (`h` for the hole
child). `split32 run`/`serve` replay the path (recomputing the same order and forbidding the same
earlier siblings) and search the subtree. The listed subtrees are disjoint and together form the
whole outer tree, so a split is finished when all its pieces are; the driver checks this before it
writes `result=none`. For each split the driver uses the first depth that gives at least 2000 pieces
(depth at most 9), and keeps the list in `pieces_j<j>.txt` so that a resumed run uses the same pieces.

## Controls (run by `controls.py`, all must pass)

| Control | Expected |
|---|---|
| checker accepts the 1271 witness, rejects it at N = 1272, rejects it with any one shift removed and with 279, 60 or 0 increased by 1; CLI exit code 1 | as stated |
| brute force from the definition (all sets of min(k, N − 1) shifts in [0, N − 2]) for k ≤ 4 and every N in [2, M(k) + 3], and k = 5 for N in [36, 41] | same answer as `split32 decide` |
| M(k) for k ≤ 13 (`decide`, one process) | cover at M(k) (checked), none at M(k) + 1 |
| M(14), M(15) with the driver and `THREADS` workers | cover at M(k), none at M(k) + 1 |
| `--no-exclusion` and `--no-cross` (two pruning rules switched off), k = 6 … 13 at M(k) and M(k) + 1 | same answers |
| pieces against one whole run, k = 13, N = 592 | same number of outer leaves in every split |
| planted: 12 random sets (0 plus k − 1 values in [1, 3k], kept if they reach ≥ 4k), a random single-shift change of the cover found for each k = 9 … 15, and for k = 16 three changes of the 1271 witness (each the one with the largest reach among 150 random single-shift changes) | a cover at the reach of the planted set |
| k = 16 at N = 1210, 1270, 1271 | a cover (checked) |
| `--broken` swaps the two class offsets in Lemma 3 (i), k = 6 … 13 at M(k), M(k) + 1 | at least one disagreement |

## Results of the controls and measured times

All controls pass (`controls_report.json`, `controls.log`): among them, the program reproduces
M(k) for every k ≤ 15 (a checked cover at M(k), no cover at M(k) + 1) and finds a cover with k = 16
at N = 1210, 1270 and 1271 (at 1271 it returns the published witness). With 2 threads,
k = 13, 14, 15 at M(k) + 1 take 0.33, 8.8 and 13.4 CPU seconds. The estimate for the target
(k = 16, N = 1272), from random samples of its pieces, is about 300 CPU seconds; details in
`MEASURE.md`. The target itself has not been run.
