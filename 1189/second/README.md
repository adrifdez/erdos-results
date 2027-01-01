# Second program: exhaustive search for coverings and irreducibility

An exact search, written from scratch in C++17 (no SAT solver, no external libraries), that decides
whether a finite set of moduli admits a covering system, and whether a covering set is irreducible.
It was written to decide ten specific sets independently of any other program.

## The question

A finite set M of integers > 1 is *covering* if there are residues a_m (m in M) such that every
integer lies in some class a_m mod m. It is *irreducible* if it is covering and no proper subset is
covering. Covering is monotone (a superset of a covering set is covering), so a covering set of size
k is irreducible if and only if none of its k subsets of size k-1 is covering.

W(80) is the set of the 31 divisors of 5040 in [2, 80]:

    2 3 4 5 6 7 8 9 10 12 14 15 16 18 20 21 24 28 30 35 36 40 42 45 48 56 60 63 70 72 80

The ten candidates, each of 28 moduli, are W(80) minus {2,4,6}, and W(80) minus {2,3,z} for
z in {4,5,6,8,9,10,15,18,20} (file `job/candidates.txt`). For each candidate the job decides the full
set and then, if it covers, the 28 subsets obtained by removing one modulus.

## Files

| file | role |
| --- | --- |
| `cover.cpp` | the search (`solve`, `irr`, `count` modes) |
| `verify.py` | independent checker: recomputes the union of the printed classes over Z/L |
| `bruteforce.py` | naive enumeration of all residue tuples, used as ground truth on small sets |
| `controls.py` | the control suite described below |
| `job/` | `run.sh`, `driver.py`, `candidates.txt` and copies of `cover.cpp` and `verify.py` |

## Method

Notation: L = lcm(M). A set of residues covers Z if and only if it covers every x in Z/L, because
every class a mod m with m | L is a union of classes mod L. Everything below works in Z/L.

### 1. Levels

Choose primes q_1 < ... < q_s that divide L exactly once (*split primes*). By default s = 1 and q_1
is the largest such prime; `--split-all` uses all of them, `--no-split` none, `--split p` a given one.
For L = 5040 = 2^4 3^2 5 7 the default is q_1 = 7.

Put N_0 = L / (q_1 ... q_s) and N_j = N_{j-1} q_j, so N_s = L. A modulus has *level* 0 if no split
prime divides it, and otherwise level j = the largest j with q_j | m. Then

* a level-0 modulus divides N_0;
* a level-j modulus (j >= 1) is m = m' q_j with m' | N_{j-1} and gcd(m', q_j) = 1, and divides N_j.

So whether x in Z/L lies in a + mZ depends only on x mod N_j for a level-j modulus.
For the candidates: N_0 = 720, level 0 holds the moduli prime to 7, level 1 the multiples of 7
(7, 14, 21, 28, 35, 42, 56, 63, 70, i.e. m' = 1, 2, 3, 4, 5, 6, 8, 9, 10).

For S a subset of Z/N_{j-1}, write T_j(S) = { p + k N_{j-1} : p in S, 0 <= k < q_j }, the set of
x in Z/N_j with x mod N_{j-1} in S (all q_j lifts of each p).

**Definition.** For 1 <= j <= s and S a subset of Z/N_{j-1}, F_j(S) holds if residues can be chosen
for all moduli of levels j..s so that every x in Z/L with (x mod N_{j-1}) in S is covered.
F_{s+1}(S) holds iff S is empty.

**Lemma 1 (recursion).**
(a) M is covering iff there are level-0 residues A_0 with F_1(Z/N_0 minus cov(A_0)).
(b) For 1 <= j <= s: F_j(S) iff there are level-j residues A_j with F_{j+1}(T_j(S) minus cov(A_j)).
(c) F_j is monotone: if S is contained in S' and F_j(S') holds, F_j(S) holds.

*Proof.* (b) Take x in Z/L with x mod N_{j-1} in S. Then y = x mod N_j lies in T_j(S). A level-j
modulus covers x iff it covers y. So x is covered by level j iff y is in cov(A_j); otherwise it must
be covered by levels > j, and the set of such y is exactly T_j(S) minus cov(A_j). Residues of
different levels are independent choices. (a) is the same with T_0 = Z/N_0. (c) is clear. ∎

The program follows Lemma 1: a search over level-0 residues; whenever it needs F_1 of some set it
calls the level-1 search, and so on. With s = 0 there is a single level and F_1 is "empty set".

### 2. The absorb bound

**Lemma 2.** Let a_s = 0 and, for 0 <= j < s, a_j = R_{j+1} + a_{j+1}, where R_{j+1} is the
maximum, over all choices of one class r_i mod m'_i for each level-(j+1) modulus m_i = m'_i q_{j+1},
of the number of p in Z/N_j that lie in at least q_{j+1} of these classes. Then F_{j+1}(S) implies
|S| <= a_j.

*Proof.* By downward induction. F_{j+1}(S) gives A_{j+1} with F_{j+2}(X), X = T_{j+1}(S) minus
cov(A_{j+1}), so |X| <= a_{j+1} (for j+1 = s, X is empty). Fix p in S. Its q = q_{j+1} lifts
p + k N_j are pairwise distinct mod q, because gcd(N_j, q) = 1. A level-(j+1) modulus with residue
a covers a lift only if p ≡ a (mod m'), and then it covers exactly one lift (the one ≡ a mod q). So if
fewer than q of the chosen classes mod m' contain p, some lift of p is in X. Lifts of different p are
different, hence |S| <= #{p in >= q classes} + |X| <= R_{j+1} + a_{j+1}. ∎

R is computed by exhaustive enumeration of the class choices, with the first class fixed to 0: shifting
all classes by c shifts the counted set by c, so the maximum is unchanged. (If the product of the m'
exceeds 2·10^8 the program uses instead the weaker bound floor(sum_i (N_j / m'_i) / q), a count of
incidences; this does not happen for the candidates.) For all ten candidates a_0 = 24 (printed as
`absorb=24`); a separate pure-Python computation of R over all class choices of 2, 3, ..., 10 in Z/720
also gives 24.

### 3. Search at one level

A node of the search at level j is (U, C, Q, allowed): U is the set of points (of T_j(S), or of
Z/N_0 at level 0) not yet covered and not yet handed down; C is the set of points *committed*, i.e.
handed to level j+1; Q is the set of level-j moduli without a residue; allowed[i] is a subset of
Z/m_i for i in Q. Define

    Sol(node) = { φ : φ(i) in allowed[i] for i in Q, and F_{j+1}(C ∪ (U minus cov(φ))) }.

At the last level C is always empty and the condition reads "U is contained in cov(φ)".
The root of a level has U = T_j(S) (or the uncovered part of Z/N_0), C empty, Q = all moduli of the
level and nothing forbidden, so by Lemma 1(b) Sol(root) is nonempty iff F_j(S).

**Branching.** Pick a target t in U (the point with fewest allowed options; the choice does not
matter for correctness). For each i in Q the only residue of m_i covering t is t mod m_i. The
candidates are the pairs c = (i, t mod m_i) with t mod m_i allowed that pass the filter P2 below,
in some order c_1, ..., c_r (they involve distinct moduli). Children:

* child k (1 <= k <= r): set φ(i_k) = a_k, remove a_k + m_{i_k}Z from U, and forbid a_l for i_l
  for every l < k;
* commit child (only if level j is not the last): forbid all of c_1, ..., c_r and move t from U to C.

**Lemma 3.** If Sol(node) is nonempty, some child has nonempty Sol.

*Proof.* Take φ in Sol(node). If φ covers t, it does so through some pair (i, t mod m_i), which is
allowed. By P2 no element of Sol(node) uses a filtered pair, so φ uses one of c_1..c_r; let k be the
first. Then φ uses none of c_1..c_{k-1} (they belong to other moduli and k is first), and φ minus
{i_k} lies in Sol(child k) because U minus cov(φ) is the same set in both nodes. If φ does not cover
t, it uses none of the pairs c_l (each covers t), so it respects the commit child's restrictions, and
t is in U minus cov(φ), so C ∪ {t} ∪ ((U minus {t}) minus cov(φ)) = C ∪ (U minus cov(φ)); hence φ is in
Sol(commit child). ∎

**Leaf.** When U is empty the node returns F_{j+1}(C), computed by the search of level j+1 (true at
the last level). If Sol(leaf) is nonempty then F_{j+1}(C) holds.

**Termination.** Along every edge |U| strictly decreases (the class chosen in child k contains t,
the commit child removes t, P3 removes at least one point).

### 4. Pruning rules

Each rule returns "no" only when Sol(node) is empty. Let slack = a_j - |C| (0 at the last level).

* **P1, capacity.** For i in Q let best_i = max over allowed a of |U ∩ (a + m_i Z)|. Any φ covers at
  most sum_i best_i points of U. An element of Sol(node) leaves the set C ∪ (U minus cov φ) to the next
  level, which by Lemma 2 has at most a_j points, so it covers at least |U| - slack points of U.
  Prune if slack < 0 or sum_i best_i + slack < |U|. The same test, with C empty, is applied at every
  node of the symmetry prefix (section 6).
* **P2, candidate filter.** The pair (i, a), a = t mod m_i, is not branched on if
  sum_{i' != i} best_{i'} + |U ∩ (a + m_i Z)| + slack < |U|. By the count in P1, no element of
  Sol(node) has φ(i) = a.
* **P3, points without options.** A point of U that no allowed residue of any i in Q covers is left
  uncovered by every φ. Moving all such points from U to C does not change Sol (at the last level it
  makes Sol empty, and the node returns "no").
* **P4, monotone check.** After C grows (P3 or the commit child), F_{j+1}(C) is evaluated first; if it
  fails, the child has empty Sol by Lemma 1(c), since C is contained in C ∪ (U minus cov φ).
* **P5, fiber matching** (only at levels j >= 1 searched by this routine, i.e. with `--split-all` or
  `--cell-last`; the job's default mode never uses it). The points of U fall into fibers, the sets of
  points with the same value mod N_{j-1}. A level-j modulus covers at most one point of a fiber (two
  points of a fiber agree mod m' and differ mod q_j). So the points of a fiber that φ covers are
  matched injectively to moduli of Q, along edges point x – modulus i with x mod m_i allowed. Hence at
  least |fiber ∩ U| - ν points of the fiber stay uncovered, where ν is the maximum matching size
  (Kuhn's augmenting-path algorithm, which is exact). If the sum of these deficits exceeds slack,
  prune.
* **P6, compatibility** (same scope as P5, when level j+1 is the last level and solved as in
  section 5). Let shared(d) = #{ last-level moduli m = m'q : m' | d }, K the number of last-level
  moduli and q its split prime. *Lemma 4:* if the last level is solvable for input S and x != y are
  in S, then K >= q and shared(x - y) >= 2q - K. *Proof:* x needs q colors, so at least q moduli have
  x in their class mod m', likewise y; a modulus counted for both has m' | x - y. So
  2q - shared(x - y) <= |A_x ∪ A_y| <= K. ∎ A fiber with deficit δ > 0 sends at least δ of its points
  to the input of the last level, where they must be compatible with every point of C; so the fiber
  needs at least δ points compatible with all of C, and two fibers with positive deficit need a
  compatible pair between their candidate points. Otherwise prune.

### 5. The last level as a polychromatic problem

At the last level j = s >= 1 (default: the multiples of 7), with q = q_s, the Chinese remainder
theorem identifies a residue a mod m = m'q with the pair (r, c) = (a mod m', a mod q), and the lift
(p, k) of p is covered iff p ≡ r (mod m') and k = c. So F_s(S) holds iff one can choose for every
modulus a class r_i mod m'_i and a color c_i in Z/q such that for every p in S the colors of the
moduli whose class contains p are all of Z/q.

**Lemma 5.** The routine `solvePolychromatic` decides this exactly.

*Proof.* Only the trace (class ∩ S) of each class matters. For each modulus the routine tries every
distinct nonempty trace and also "unused". This loses nothing: a solution gives traces (an empty
trace is "unused"), and a solution of the trace problem gives residues (any class with the chosen
trace; any residue for an unused modulus, since covering more never hurts). Two prunes in the trace
phase: a point that still needs d incidences cannot get them from fewer than d remaining moduli,
each giving at most one; and the total missing incidences cannot exceed the sum of the largest trace
sizes of the remaining moduli. Both are necessary because p needs at least q incident moduli. The
colors are then assigned to the used moduli in a fixed order as a restricted-growth string (the u-th
color is at most one more than the largest color used before). Permuting Z/q preserves the condition,
and relabelling colors in order of first appearance turns any coloring into a restricted-growth one,
so this loses nothing. The coloring prune requires, for every p, (distinct colors already at p) +
(uncolored used moduli containing p) >= q. ∎

The option `--cell-last` replaces this routine by the generic search of section 3, which is
exhaustive by the same lemmas; the controls compare both.

### 6. Symmetry reduction of a prefix

**Lemma 6.** Let G be the affine group of Z/N_0, g(x) = ux + c with u a unit. Every covering
residue tuple (a_i) for M gives a covering tuple whose level-0 residues are g(a_i) mod m_i.

*Proof.* L/N_0 is the product of the split primes, each dividing L once, so gcd(N_0, L/N_0) = 1. By
the Chinese remainder theorem take U ≡ u, C ≡ c (mod N_0) and U ≡ 1, C ≡ 0 (mod L/N_0). Then
x -> Ux + C is a bijection of Z/L (U is a unit mod L) mapping each class a + mZ (m | L) onto the class
(Ua + C) + mZ, so it maps a covering to a covering. For m | N_0, Ua + C ≡ ua + c (mod m). ∎

**Lemma 7.** Let m_1 < m_2 < ... be the level-0 moduli and P the prefix length (default 13). The
program enumerates prefixes recursively: with G_0 = G, at depth l it tries for m_{l+1} exactly the
residues b that are the smallest element of their orbit under G_l acting on Z/m_{l+1}, and sets
G_{l+1} = the stabilizer of b in G_l. Then for every tuple (a_1, ..., a_P) there is g in G with
(g a_1, ..., g a_P) on an enumerated path.

*Proof.* Build h_0 = id, h_1, ... with h_l a_i = b_i for i <= l along an enumerated path and G_l the
stabilizer of (b_1, ..., b_l). Let v = h_l a_{l+1} and let b_{l+1} = s v be the minimum of the G_l-orbit
of v, for some s in G_l. Then b_{l+1} is the minimum of its own orbit, so it is enumerated;
h_{l+1} = s h_l fixes b_1..b_l because s does, and sends a_{l+1} to b_{l+1}. ∎

So if M is covering, some covering has an enumerated prefix (Lemmas 6 and 7), and below each prefix
leaf the search of sections 3–5 runs with all remaining residues free. The prefix is used only when
|G| = φ(N_0)·N_0 <= 3·10^7 (for N_0 = 720, |G| = 138 240). With `--prefix 0` there is no reduction.

### 7. Caching, recording, verification

The level search `solveLevel(j, S)` resets its state and is a deterministic function of S, so its
boolean answer is stored in a hash table keyed by S; answers cut by the time limit are never stored.
Along the path that leads to a success, the deeper level searches are run without the cache, so that
the residues of every level are recorded; moduli left without a residue get 0.

Every covering the program reports is checked point by point over Z/L before printing
(`verifyCovering`; a failure prints `verify=FAILED` and exits with status 3), and `verify.py` checks
it again in Python. Hence a COVERS verdict is certified by the printed residues and needs no argument
about the search. The proof below is only needed for NOT_COVERING.

### 8. Exhaustiveness

**Theorem.** If M is covering, `cover solve` (without a time limit) answers COVERS.

*Proof.* By induction on s - j and then on |U|, every node with nonempty Sol returns "yes": no rule of
section 4 fires on it, Lemma 3 gives a child with nonempty Sol, the children are tried in turn until
one says yes, each child has smaller |U|, and at a leaf F_{j+1}(C) holds and is evaluated by the
level-(j+1) search, which is exact by the induction on s - j (the last level by Lemma 5 or by the
generic search). If M is covering, Lemma 6 and Lemma 7 give a covering with an enumerated prefix; the
prefix capacity tests pass for it (P1), and at its prefix leaf Sol(root) is nonempty by Lemma 1. ∎

Irreducibility (`irr` mode, and the job): the full set is decided; if it covers, each subset of size
k-1 is decided; the set is IRREDUCIBLE iff all k of them are NOT_COVERING.

### 9. Count mode (a control of the branching)

`cover count` runs the search with one level and no prefix; a leaf adds prod_{i in Q} |allowed[i]|
instead of stopping. At the last level the children of a node partition its Sol (each φ goes to the
child of the first candidate it uses, and there is no commit child), the prunes remove only nodes with
empty Sol, and at a leaf Sol is the set of all allowed tuples. So the output is exactly the number of
residue tuples that cover Z/L. This exercises the same branching code as the decision mode, and the
count is compared with brute force. It is the control that catches an error in the exclusion
bookkeeping that the yes/no answers can hide (see variant 2 below).

## Controls and outcomes

Run with `python3 controls.py --binary ./cover --random 400 --count 80 --irr 80 --cross 60
--cross-limit 30 --witness ../controls/witness_sets_26_27.txt --residues
../controls/jrusakie_upper_26_27.txt --broken ./cover_broken1 ./cover_broken2 ./cover_broken3
./cover_broken5 ./cover_broken6` (4 workers, about two minutes). Every line below is from that run of
the final source.

| control | outcome |
| --- | --- |
| {2,3,4,6,12} | IRREDUCIBLE (expected IRREDUCIBLE) |
| {2,3,4,6} | NOT_COVERING (expected) |
| {2,3,4,6,12,24} | REDUCIBLE (expected) |
| {3,4,6,8,12,24} | NOT_COVERING (expected) |
| brute force, 400 random sets of divisors of 24, 36, 48, 60, 72, 90, 120, 144, 180, 210, 240, 360, 420, 1260 (82 covering, 318 not), in 8 modes: default, `--prefix 13`, `--no-split`, `--split-all`, `--prefix 0`, `--no-split --prefix 0`, `--cell-last`, `--split-all --cell-last --prefix 2` | all 3200 verdicts agree; every COVERS checked by `verify.py` |
| exact counts of covering residue tuples, 80 sets, against brute force | all agree (6408 covering tuples in total) |
| irreducibility against brute force, 80 random sets | all agree (4 IRREDUCIBLE, 60 NOT_COVERING, 16 REDUCIBLE) |
| 60 medium sets (8–16 divisors <= 80 of 360…5040, density 1.0–1.7): plain search (`--no-split --prefix 0`) against default, `--prefix 13`, `--split-all`, `--prefix 0`, `--prefix 6`, 30 s limit | no conflicts (reference decided 48 NOT_COVERING and 9 COVERS) |
| published residues for the 26- and 27-element coverings | both cover Z/L (`verify.py`) |
| jr26 = {4,5,6,7,8,9,10,12,14,15,16,18,20,21,24,28,30,35,40,42,45,48,56,60,63,70} | IRREDUCIBLE (3.6 s, 4 workers) |
| jr27 = {4,5,6,7,8,9,10,14,15,16,18,20,21,24,28,30,35,36,40,42,45,48,56,60,63,70,72} | IRREDUCIBLE (4.9 s, 4 workers) |

The two published sets have lcm 5040 and the same 720 × 7 level structure as the candidates, so they
exercise every part of the default pipeline: 2 COVERS and 53 NOT_COVERING decisions.

Deliberately broken variants, built with `-DBROKEN=k` (each one changes one line):

| variant | change | detected by |
| --- | --- | --- |
| 1 | P1 made strict (prunes when capacity + slack = \|U\|) | 21 brute-force disagreements, 15 wrong counts; e.g. {2,3,4,5,6,12} NOT_COVERING with `--split-all --prefix 2` |
| 2 | drops the last candidate at every branching | 15 wrong counts, e.g. {2,3,4,6,8,12}: 71 instead of 192 (yes/no answers all survived) |
| 3 | drops the largest orbit representative in the prefix | 2 classical controls, 214 brute-force disagreements |
| 5 | trace-phase deficit prune off by one | 2 classical controls, 58 disagreements |
| 6 | colors with q - 1 colors only | 2 classical controls, 62 disagreements |

The job driver was also run end to end on a synthetic base (W(40) of 720 with four test candidates),
including a second run that resumed from the finished files; `verify.py` passed on its outputs.

## Cost

Measured one decision per process at nice 19, at most 4 processes at a time, default options
(`--prefix 13`): the ten full sets take between 0.01 s and 166 s each (median about 18 s); the removal
subsets sampled take at most 26 s each. Peak memory of a 26 s decision is 0.22 GB and grows with
the number of cached level-1 answers, so a few GB in total for 8 processes at worst.

Estimate for the whole job on 8 cores: the first phase (ten full sets in parallel) is bounded by the
slowest full set, about 3 minutes; the second phase has at most 28 removals per covering candidate,
stops a candidate at its first covering removal, and at about 30 s per decision on 8 processes needs
at most a few minutes per candidate. Expected total: under 10 minutes with 8 free cores, under 15 on
a lane that gives about 5.5 effective cores.

## How to run

Build and use the search directly:

    g++ -O2 -march=native -std=c++17 -o cover cover.cpp
    ./cover [--prefix P] [--time SECONDS] [--split p | --split-all | --no-split] [--cell-last] solve|irr|count m1 m2 ...

Moduli must be distinct, between 2 and 127, at most 64 of them, with lcm at most 65535. `solve` prints
one line `solve moduli=... lcm=... levels=720x7 absorb=24 verdict=COVERS|NOT_COVERING|TIMEOUT
nodes=... level_nodes=... level_solves=... prefix_leaves=... seconds=...` followed, for a covering, by
`residues=m:a,...`. Exit status: 0 decided, 2 time limit, 3 a covering failed its own check, 1 bad
input. `irr` decides the full set and then the removals; `count` prints the number of covering
residue tuples.

Broken variants: `g++ -O2 -std=c++17 -DBROKEN=k -o cover_brokenk cover.cpp` for k in 1, 2, 3, 5, 6.

The job: copy `job/` to the machine and run `./run.sh` inside it. It compiles `cover` if needed and
runs `driver.py candidates.txt` at nice 19. Environment variables (defaults): `JOBS` (8),
`SEARCH_OPTIONS` (`--prefix 13`), `TIME_LIMIT` (0, none), `OUT_DIR` (`out`), `BASE_LCM` (5040),
`BASE_MAX` (80), `COVER_BINARY` (`./cover`).

* Phase 1 decides the ten full sets, `JOBS` at a time.
* Phase 2 decides, for each covering candidate, the 28 removals in descending order of the removed
  modulus, `JOBS` at a time; the first covering removal marks the candidate REDUCIBLE, kills its
  removals still running and skips the queued ones.
* Each decision is written atomically to `out/<name>_full.txt` or `out/<name>_minus_<m>.txt`, one line:
  `candidate=<name> full|minus=<m>` followed by the program's output (moduli, verdict, nodes, seconds,
  residues for a covering). Only decided verdicts are written, so running `./run.sh` again after an
  interruption skips finished decisions and redoes the rest.
* `out/summary.txt` has one line per candidate: `NOT_COVERING`, `REDUCIBLE covering_subset_without=<m>
  subset=... residues_in=<file>`, `IRREDUCIBLE`, or `INCOMPLETE ...` if something is undecided.
* At the end `verify.py` rechecks every covering in `out/` (`out/verify.log`); `out/run.log` records
  the start, the SHA-256 of the sources, every decision with its time, and the verification status,
  which is also the exit status of `run.sh`.
