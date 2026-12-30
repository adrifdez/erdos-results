# Erdős problem 711: program 2 (CRT residue tree, Hall/Berge decisions)

This folder computes, for a given n and window length t, every start a ∈ [0, Λ(n)) whose window
W_t(a) = {a, a+1, …, a+t−1} is deficient, i.e. has no system of distinct representatives (SDR) x_1, …, x_n with
k | x_k. M(n) = (largest deficient t) + 2 (see SPEC.md for the conventions, which are used unchanged).

The program does **not** slide along a. It enumerates a through its residues: a residue c of a modulo the
7-smooth part C of Λ(n), then one residue for each prime p ∈ {11, 13, 17, 19, 23, 29} (those ≤ n), and decides
whole families of windows at once with Hall/Berge arguments. Each deficient window is then decided again from
scratch by an independent exact routine that also produces a Hall obstacle, and the obstacle is checked in plain
Python from the definition.

## Files

| File | Role |
|---|---|
| `sweep711.cpp` | the program: `sweep` (one piece of the residue tree), `check` (fresh exact decision of given windows), `info` |
| `piece.sh`, `sweep.sh` | run all pieces of one (n, t) in parallel (`THREADS`), skipping pieces already finished |
| `summarize.py` | merges the pieces of one (n, t), validates coverage, writes `deficient.txt` and `summary.json` |
| `derive.py` | lemma 9: the deficient list at t + 1 from the list at t, by fresh checks of the candidates |
| `check_witness.py` | independent checker and brute force (plain Python, exact) |
| `controls.py` | all controls, with expected values; logs in `controls/` |
| `production.py` | the target: n = 29 and n = 30 from t = 68 upward |
| `run.sh` | builds, runs the controls, runs the target |
| `MEASURE.md` | measured times and the estimate for n = 29 and 30 |
| `controls/` | logs of the last control run (see Controls) |

## Notation

Moduli are 1, …, n; positions are the offsets i ∈ {0, …, t−1}, position i meaning the integer a + i. M_k(a) is the
set of positions i with k | a + i. The bipartite graph G_t(a) joins modulus k to every position in M_k(a). For a set
S of moduli, N(S) = ∪_{k∈S} M_k(a). A *Hall obstacle* is a set S with |N(S)| < |S|. Positions are handled as 128-bit
masks (t ≤ 127). The offset of a modulus k is o_k = (−a) mod k, the first position of M_k(a); then
M_k(a) = {o_k, o_k + k, o_k + 2k, …} ∩ [0, t).

## Method

### Decomposition of a

C(n) is the product of the largest powers of 2, 3, 5, 7 not exceeding n (C = 75 600 for 27 ≤ n ≤ 31). The *branch
primes* are the primes 11 ≤ p ≤ n. For n ≤ 30 every branch prime satisfies p² > n, so
Λ(n) = C(n) · ∏ p (checked by the program against lcm(1, …, n)). A start a is identified with the tuple
(c, u_11, u_13, …) where c = a mod C and u_p = (−a) mod p, the offset of p.

The moduli split into

- *core moduli*: k | C (all 7-smooth k ≤ n); their masks depend on c only;
- for each branch prime p, the moduli j·p ≤ n (j = 1 or 2 for n ≤ 30); j | C, and
  M_{jp}(a) = {i ≡ u_p (mod p)} ∩ {i ≡ −c (mod j)} ∩ [0, t).

The largest branch prime P (29 for n = 29, 30; 23 for n = 23…28) has 2P > n, so its only modulus is P: this is the
*leaf* level. The other branch primes are *interior* levels, in increasing order; the last interior prime q
(23 for n = 29, 30) is the *penultimate* level.

### Sweep of one core residue c

1. Moduli 1, 2 (in general: the prefix allowed by lemma 3) are set aside.
2. A matching saturating the core moduli is built from scratch (Kuhn augmenting paths, lemma 4). If it fails, all
   Λ/C windows with this c are deficient (lemma 6).
3. Interior levels: for each offset u of the next branch prime p, its moduli are added to a copy of the current
   matching by an augmenting path (lemma 4). If one cannot be added, every window below this node is deficient
   (lemma 6); otherwise descend.
4. Leaf: with all moduli but P matched, compute the set R of *non-essential* positions (lemma 5) and decide all P
   offsets of the leaf at once: offset v is good iff some position v, v+P, v+2P, … < t lies in R. This is a fold of
   one 128-bit mask (`leafMisses`), so P windows cost a handful of word operations.
5. Penultimate fast path (lemma 7): instead of recomputing R for every offset of q, the program keeps the one-step
   part R₁ of R and updates it in O(1) when q is put on a free multiple; only if the fold of R₁ misses some leaf
   offset is the exact R recomputed. If q has no free multiple, it is added by an augmenting path and R is computed
   exactly.

Every window ends in exactly one of: counted good at a leaf (an explicit SDR exists and is materialised in
`--verify` mode), recorded deficient at a leaf, or recorded deficient as part of a subtree (lemma 6).

### Pieces

A sweep of (n, t) is split into 240 pieces; piece j covers the core residues c ∈ [⌊jC/240⌋, ⌊(j+1)C/240⌋), i.e.
all a ∈ [0, Λ) with a mod C in that range (for n = 29, 30: 315 core residues, 9 704 539 845 starts per piece).
Each piece is an independent process that writes `pNNN.txt` (deficient windows with obstacles and a summary line
`S … windows= deficient= confirmed= seconds=`) only when it has finished; `progress.log` records each finished piece
with its range, count and time. Re-running skips finished pieces.

### Fresh exact check of the deficient windows

After a piece, every recorded start a is decided again by `freshDecide`: masks rebuilt directly from a mod k for all
k = 1…n (no CRT, no set-aside moduli), a classic Kuhn matching in the natural order 1…n, and, if some modulus stays
unmatched, the alternating-reachability set of one unmatched modulus (a König set S with |N(S)| = |S| − 1, printed
as `S=` with its positions `P=`), the Dulmage–Mendelsohn set D of all moduli missed by some maximum matching
(`dm=`), and all minimal obstacles inside D (`min=`, lemma 10). A disagreement (the fresh check finds an SDR) is
printed as an `X` line, the piece exits with code 4 and is not accepted. `check_witness.py file` re-verifies every
`S=` and every `min=` set from the definition.

### Several lengths

Lemma 9 gives the deficient set at t + 1 from the one at t: only starts a with a and a + 1 both deficient at t can be
deficient at t + 1, and each candidate is decided by the fresh check. `production.py` runs a full sweep at every
length t = 68, 69, … until a length with no deficient window, and also derives each length from the previous one;
the two lists must coincide or the run stops. With `DERIVE_ONLY=1` only t = 68 is swept and the higher lengths are
derived.

## Lemmas and proofs

**Lemma 1 (Hall, König, Berge).** W_t(a) is good iff G_t(a) has a matching saturating all moduli iff no Hall
obstacle exists. If a matching μ saturating a set V of moduli is given and v ∉ V, then V ∪ {v} has a saturating
matching iff there is an augmenting path from v: v, y_1, k_1, y_2, …, y_r with y_r unmatched, μ(k_i) = y_i and k_i
adjacent to y_{i+1}.

*Proof.* The first equivalence is the definition of an SDR; the second is Hall's theorem. For the third: if such a
path exists, switching its edges gives a matching of V ∪ {v}. Conversely, if ν saturates V ∪ {v}, the symmetric
difference μ Δ ν is a union of alternating paths and cycles; v has ν-degree 1 and μ-degree 0, so the component of v
is a path v, y_1, k_1, y_2, … starting with a ν-edge. It cannot end at a modulus: each k_i ∈ V on it is entered
through its μ-edge (k_i, y_i) ∉ ν and, being saturated by ν through another edge, leaves through that ν-edge. A
position y_i on it is entered through a ν-edge, so if it is μ-matched the path continues through its μ-edge; the
path is finite, so it ends at a position not matched by μ: an augmenting path. ∎

**Lemma 2 (period and residue tree).** Whether W_t(a) is good depends only on a mod Λ(n). The map
a ↦ (a mod C, (−a) mod 11, (−a) mod 13, …) is a bijection from Z/Λ(n) onto Z/C × ∏ Z/p, and the masks are
M_k(a) = progression(k, (−c) mod k) for k | C and M_{jp}(a) = progression(p, u_p) ∩ progression(j, (−c) mod j).

*Proof.* M_k(a) depends on a mod k and k | Λ(n). C and the branch primes are pairwise coprime with product Λ(n)
(each branch prime appears to the first power because p² > n, and every prime ≤ 7 appears in C to its full power in
Λ(n)), so the Chinese remainder theorem gives the bijection; the program reconstructs a with explicit CRT weights.
For k | C, a ≡ c (mod k). For k = jp with gcd(j, p) = 1, k | a + i iff p | a + i and j | a + i, i.e. i ≡ u_p (mod p)
and i ≡ −c (mod j) since j | C. Every k ≤ n is 7-smooth (then k | C) or has a prime factor p ≥ 11, which then
divides k exactly once (p² > n) and k = jp with j ≤ n/11 < 11, so j is 7-smooth and j | C (the program checks
all of this and refuses n where it fails). ∎

**Lemma 3 (moduli with many multiples).** Let V be a set of moduli and k ∈ V with ⌊t/k⌋ ≥ |V|. Then V is
saturable iff V \ {k} is, and a matching of V \ {k} extends by giving k any free multiple. Applying this to
k = 1, 2, 3, … while ⌊t/k⌋ ≥ (number of moduli left) (and while k is a core modulus) removes exactly 1 and 2
when 2n − 2 ≤ t < 3n − 6 (k = 3 needs ⌊t/3⌋ ≥ n − 2), which covers every length used here for n = 27…30.
Such moduli never belong to a minimal obstacle.

*Proof.* Every window of t consecutive integers contains at least ⌊t/k⌋ multiples of k. A matching of V \ {k} uses
|V| − 1 positions, fewer than |M_k(a)|, so some multiple of k is free. Sequentially: when k is removed the remaining
set has the size that was compared, so re-inserting the removed moduli in reverse order always finds a free
multiple. Finally, if S is a minimal obstacle, then by induction S contains no modulus removed earlier, so
S ⊆ V; if k ∈ S then M_k(a) ⊆ N(S) gives |N(S)| ≥ ⌊t/k⌋ ≥ |V| ≥ |S|, contradicting |N(S)| < |S|. ∎

**Lemma 4 (augmenting search).** The routine `augment` (depth-first search from the new modulus, trying free
positions first and marking all untried candidates of a modulus as visited before recursing into their holders)
finds an augmenting path whenever one exists.

*Proof.* Let X be the set of positions marked during a failed search. Every marked position is matched (a free
candidate is taken immediately), and the holder of every marked position is explored, which marks all its unmarked
neighbours. Hence X contains every position reachable from v by an alternating path, all matched, so no augmenting
path exists. If a free position is reachable, the first explored modulus adjacent to it sees it unmarked (it could
only have been marked as a candidate of an earlier modulus, which would have taken it), so the search succeeds. ∎

**Lemma 5 (non-essential positions decide the leaf).** Let μ saturate V and let R be the smallest set of positions
containing the free positions and such that μ(k) ∈ R whenever k ∈ V has a neighbour in R. Then for a new modulus P,
V ∪ {P} is saturable iff M_P(a) ∩ R ≠ ∅. A position of R comes with an explicit alternating path to a free position.

*Proof.* Order R by the round in which each position enters (free positions first). If y = μ(k) enters because k
has a neighbour y' ∈ R that entered earlier, prepend y, k to the path of y'; positions along the path strictly
decrease in entry order, so the path is simple and ends at a free position. Hence M_P ∩ R ≠ ∅ gives an augmenting
path P, y, k, y', …. Conversely an augmenting path P, y_1, k_1, …, y_r (lemma 1) has y_r ∈ R and, backwards, each
y_i = μ(k_i) with k_i adjacent to y_{i+1} ∈ R, so y_1 ∈ R. The program computes R by iterating this rule to a fixed
point (`nonEssential`). ∎

**Lemma 6 (subtrees).** If the moduli present at a node of the tree (or the core moduli) have no saturating
matching, every window below the node is deficient.

*Proof.* The node's moduli and their masks are the same for every window below it (lemma 2); a Hall obstacle among
them is a Hall obstacle of each such window. ∎

**Lemma 7 (penultimate fast path).** At a penultimate node with matching μ (free set F) let
R₁ = F ∪ {μ(k) : M_k ∩ F ≠ ∅} and, for a free position f, L(f) = {μ(k) : M_k ∩ F = {f}}. If q is put on a free
multiple f, the one-step set of the new matching is R₁' = (R₁ \ L(f) \ {f}) ∪ ({f} if q has another free
multiple), and R₁' ⊆ R' (the set of lemma 5 for the new matching). Therefore, if every leaf offset meets R₁', all
P windows are good; otherwise the program computes R' exactly and decides by lemma 5.

*Proof.* After placing q on f the free set is F \ {f}. A matched k keeps a free neighbour iff M_k ∩ F ⊄ {f}; those
with M_k ∩ F = {f} are exactly L(f); positions held by moduli without free neighbours were not in R₁ and stay out;
f itself is now held by q and is in the one-step set iff q has a free multiple other than f. R₁' consists of free
positions and positions whose holder has a free neighbour, which are in R' by its definition. ∎

**Lemma 8 (reflection, used only as a check).** W_t(a) is deficient iff W_t(1 − t − a) is.

*Proof.* x ↦ −x maps W_t(a) onto W_t(1 − t − a) and preserves divisibility by every k, so it maps SDRs to SDRs;
reduce mod Λ(n) by lemma 2. ∎ (`summarize.py` checks that every deficient list is invariant.)

**Lemma 9 (from t to t + 1, and from n to n + 1).** If W_{t+1}(a) is deficient then W_t(a) and W_t(a + 1) are
deficient. A window deficient for the moduli 1…n is deficient for 1…n+1.

*Proof.* W_t(a) and W_t(a + 1) are subsets of W_{t+1}(a), so an SDR of either is an SDR of W_{t+1}(a). An obstacle
for moduli 1…n is an obstacle for 1…n+1. ∎ Hence M(n) = (largest deficient t) + 2 needs only the first t with no
deficient window, and the lists at t + 1 are contained in {a : a, a+1 ∈ D(t)}; `production.py` checks
D_29(t) ⊆ D_30(t).

**Lemma 10 (minimal obstacles lie in the Dulmage–Mendelsohn set).** Let D be the set of moduli missed by at least
one maximum matching (equivalently, reachable by alternating paths from the moduli unmatched in one maximum
matching). Every minimal Hall obstacle S satisfies S ⊆ D.

*Proof.* Minimality gives |N(S)| = |S| − 1 and, for each k ∈ S, a matching ν of S \ {k} onto N(S). Let μ be a
maximum matching. At most |N(S)| edges of μ end in N(S), and all edges of μ at moduli of S do. Then
ν ∪ {edges of μ from moduli outside S to positions outside N(S)} is a matching of size at least
|S| − 1 + |μ| − (|S| − 1) = |μ| that misses k. ∎ Hence `min=` lists all minimal obstacles (subsets of D, |D| ≤ 16).

**Lemma 11 (Kuhn).** Processing the moduli once each, with a fresh visited set and a depth-first augmenting search,
yields a maximum matching (if no augmenting path exists from k at its turn, none appears later), and the
alternating-reachability set of an unmatched modulus k₀ is a set S with |N(S)| = |S| − 1.

*Proof.* Standard (Berge's lemma applied to each step). For the second claim, every reached position is matched
(else an augmenting path exists), its holder is added to S, holders are distinct and are not k₀; every element of
S other than k₀ was added as the holder of one reached position. ∎

## Completeness

By lemma 2 the residue tree visits every a ∈ [0, Λ(n)) exactly once: the 240 pieces partition the core residues,
and below each core residue all ∏ p offset tuples are enumerated (interior levels in loops, the leaf level as the
P bits of one mask, recorded subtrees by explicit enumeration). `summarize.py` checks that the pieces are contiguous,
cover [0, C) and that their window counts sum to Λ(n). Each window is classified by lemmas 1, 3–7 exactly:

- *good*: the node matching plus a leaf position of R (explicit path, lemma 5) plus the set-aside moduli (lemma 3)
  is an explicit SDR. With `--verify` the program materialises this SDR for every good window and checks
  0 ≤ x_k − a < t, distinctness and k | x_k with the real a; it also checks that every leaf offset rejected by
  lemma 5 indeed has no augmenting path;
- *deficient*: no augmenting path (lemmas 1, 4, 5, 6), confirmed by the fresh check (lemma 11) and by
  `check_witness.py` on the printed obstacle.

All arithmetic is on integers: 64-bit starts (Λ(30) < 2^42), 128-bit CRT products and position masks.

## How to run

```
./run.sh                                  # build, controls, then n = 29 and 30 from t = 68
THREADS=28 SKIP_CONTROLS=1 ./run.sh       # production only
THREADS=2 ONLY_CONTROLS=1 ./run.sh        # controls only
```

Environment: `THREADS` (default 8), `PIECES` (240), `PROD_N` ("29 30"), `PROD_T0` (68), `DERIVE_ONLY` (0),
`RESULTS_DIR` (`results/`), `CONTROLS_DIR` (`controls/`), `CONTROL_GROUPS` (brute, verify, table, derivation,
witness, sample, mustfail), `TABLE_RANGE` (17-28), `PROD_TMAX` (120). It works from any directory (paths are taken from the script location) and is
resumable: finished pieces are kept in `results/n{n}_t{t}/pNNN.txt` and skipped; `progress.log` there lists the
finished pieces. `results/final_n{n}.json` holds every length swept, M(n) and the deficient windows at the largest
deficient length with their obstacles.

Single windows: `build/sweep711 check N T A…` prints `D a S=… P=… min=…` or `G a x_1 … x_n`;
`python3 check_witness.py obstacle N T A k1,k2,…` and `python3 check_witness.py system N T A x_1 … x_n` check them
from the definition; `python3 check_witness.py brute N T` brute-forces a full period.

## Controls

`controls.py` (groups `brute`, `verify`, `table`, `derivation`, `witness`, `sample`, `mustfail`) runs every
check with its expected value and stops `run.sh` if one fails. Last run on the compute machine with `THREADS=2`:
**107 passed, 0 failed** (`controls/controls.log`, `controls/results_*.json`; per-sweep `summary.json` and
`progress.log` under `controls/sweeps/`, the deficient lists at t = M − 2 for n = 13…28 included).

| Group | What is checked | Result |
|---|---|---|
| brute | plain-Python brute force over a full period (`check_witness.py`): M(n) for n = 1…12 = 2, 3, 5, …, 23 and the counts 1, 2, 1, 1, 3, 2, 10, 15, 35, 28, 254, 210 at t = M − 2; for n = 2…12 the program's deficient list equals the brute-force list at **every** t = 1…M − 1; for n = 13…16 at t = M − 2 (2312, 2000, 1716, 3021) and t = M − 1 (0) the lists are identical | all pass |
| verify | `--verify` for n = 13…22 at t = M − 2 and M − 1: an explicit SDR built and checked for every good window (k ∣ x_k with the real a, distinct, inside the window), lemma 5 checked against an augmenting search at every leaf offset, verified + deficient = Λ; and `--generic` (no fast path) against the fast path for n = 13…26 at t = M − 2: identical lists | all pass |
| table | full 240-piece sweeps for n = 17…28 at t = M − 2 and t = M − 1: 32, 40 252, 264, 286, 286, 624, 1664, 11 596, 2652, 19 380, 1292, 41 344 and 0 everywhere at M − 1; the t = M − 1 list derived by lemma 9 is also empty; every list is reflection-symmetric (lemma 8) and every obstacle passes `check_witness.py file` | all pass |
| fine | n = 27, t = 62: first a = 4 686 508, last a = 80 308 746 631, eighths 161, 162, 162, 161, 161, 162, 162, 161, all 1292 with the single minimal obstacle {21, …, 27}; n = 28, t = 65: eighths 5168 × 8, minimal obstacles {22, 24, 25, 26, 27, 28} in 29 716 windows and {22, 23, 24, 25, 26, 28} in 11 628 | pass |
| derivation | lemma 9 with non-empty lists: n = 18, t = 32 (81 084 deficient, 40 358 candidates) gives exactly the 40 252 of the full sweep at t = 33; n = 24, t = 49 (23 426) gives exactly the 11 596 at t = 50 | pass |
| witness | fresh check + Python obstacle check: W_32(485 750), n = 17; W_62(37 550 594 908), W_62(4 686 508), W_62(80 308 746 631), n = 27; W_65(421 829) and W_65(57 399 520 707), n = 28, all also present in the sweep lists; W_68(21 348 171 603) deficient with S = {23, 24, 25, 26, 27, 29} at offsets 18, 21, 22, 45, 47 and W_69(21 348 171 603) good with an SDR accepted by the checker, so f(29, 21 348 171 602) = 70; W_68(3 298 730) deficient for n = 29 and n = 30 | all pass |
| sample | 2 of the 240 production pieces (53 and 152) for n = 29, 30 and t = 68, 69, fast against `--generic`: identical lists; piece 53 contains 21 348 171 603 and piece 152 contains 3 298 730 at t = 68 for the n where they are deficient; timings for MEASURE.md | all pass |
| mustfail | `--broken=1` (drops the moduli 2p of interior primes, i.e. 22) changes n = 22, t = 47 from 624 to 0; `--broken=2` (leaf decided by free positions only instead of lemma 5) changes n = 17, t = 32 from 32 to 2 027 259, and the fresh check rejects all 2000 listed windows; the checker rejects {23, …, 27} for W_68(21 348 171 603) (5 moduli, 5 positions), the true obstacle on the shifted window W_68(21 348 171 604) (6 positions), an SDR with two entries swapped, one with a repeated entry, and the t = 69 SDR offered for the deficient t = 68 window | all pass |

The sample pieces are timing and consistency samples only; the counts they show are not results for n = 29, 30.

## Production

On the compute machine, from this folder (or any copy of it):

```
THREADS=28 SKIP_CONTROLS=1 ./run.sh
```

(`./run.sh` with `THREADS=28` also re-runs the controls first, a few minutes.) It sweeps n = 29 at t = 68, 69, …
until a length with no deficient window, then the same for n = 30, writing `results/n{n}_t{t}/` (pieces, progress,
`deficient.txt`, `summary.json`), `results/n{n}_t{t}_derived.txt`, `results/production.log` and
`results/final_n{n}.json`. If interrupted, run the same command again: finished pieces are kept. See MEASURE.md for
the expected cost (about 0.45 CPU-h per n and per length).
