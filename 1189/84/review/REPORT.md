# Referee report: Erdős problem 1189 (ii), the set S of 28 moduli with largest modulus 84

Written by an AI referee. No human has reviewed it. I read `review/claims_y84.md`, `review/claims.md`,
`review/data/*`, and the earlier referee's `review/referee/REPORT.md` and `code/`. I opened nothing else
under `problems/1189/`. I also read the Lean file the claims cite: a copy is in `logs/formal_conjectures_1189.lean`,
fetched from the google-deepmind/formal-conjectures repository. All computation ran on the compute
server in `~/ref1189b`, under `nice -n 19 taskset -c 0-7` with at most 8 threads.

S = 3 5 6 7 9 10 14 15 16 18 20 21 24 28 30 35 36 40 42 45 48 56 60 63 70 72 80 84.

## Verdicts

| Claim | Verdict | Basis |
|---|---|---|
| (E) the residues in `data/covering_y84.txt` make S a covering set | **Confirmed** | direct check over Z/5040 and over [−5040, 10080); method 2 finds a covering of S on its own |
| (F) for each of the 28 moduli s, S∖{s} is not a covering set | **Confirmed** | `solver3` (rebuilt, revalidated): NOCOVER for 28 of 28. Method 2 (SAT with my own code): NOCOVER for 8 of 28, agreeing with `solver3`. For S∖{7} every cube refutation is also LRAT-checked |
| (G) S is irreducible, so m(28) ≤ 84 | **Confirmed** | follows from (E) and (F) (§5) |
| (H) with (A)–(D), m(28) = 84 | **Confirmed**, relying on the earlier referee's verdict on (A)–(D) | no gap in how (G) and (D) combine. Remark: (A) and (F) both rest on `solver3` (§5) |

No run of either method, on any S∖{s}, reported a covering.

## 1. Claim (E)

`code/check_E.py` (output `logs/check_E.txt`):

* S recomputed from its definition (the divisors of 5040 in [2, 84] minus {2, 4, 8, 12}) has 28
  elements and matches the listed moduli and the moduli in `data/covering_y84.txt`. They are distinct
  and > 1, and the residues are reduced.
* lcm = 5040. Every point of Z/5040 is covered, each between 1 and 4 times. A direct check of every
  z ∈ [−5040, 10080) against every congruence also passes. Σ 1/m = 991/560.

Two other checks found the same covering of S: cadical on cube 71 of the SAT method found one
(`logs/sat_controls/sat_S_full_cube71.txt`), and `code/canon_check.py` mapped the given covering into
that cube (§3.6). **Confirmed.**

## 2. Method 1: the earlier referee's `solver3`, rebuilt and revalidated

`code/solver3.cpp` is a byte-for-byte copy of `review/referee/code/solver3.cpp`. I did not change it. I
built it on the server with g++ 13.3.0 `-O2 -march=native`. The references `brute.cpp` and `ref_dfs.cpp`
and the comparison script `compare.py` are copies too.

### 2.1 Why a NOCOVER answer is a proof, for these sets

I re-read the proofs in `review/referee/REPORT.md` §1 and checked each against the code. Here is how they
apply to S∖{s}. L = 5040, P = 35, q = 7, P_r = 5 (prime) and Q = 144. Through the CRT, n ↔ (row c′ ∈
Z/5, column x ∈ Z/7, z ∈ Z/144). The moduli of S fall into four types:

* A0, the divisors of 144: 3 6 9 16 18 24 36 48 72;
* row moduli, multiples of 5 and not of 7: 5 10 15 20 30 40 45 60 80. Since gcd(m, 5) = 5, each lies
  in one row;
* pure column moduli: 7 14 21 28 42 56 63 84;
* E-moduli, multiples of 35: 35 and 70. Each lies in one row and one column.

S∖{s} removes one modulus of one type.

1. **A0 first (Lemma A).** S∖{s} covers iff, for some A0 residues, the other moduli cover C0 × Z/5 ×
   Z/7, where C0 ⊆ Z/144 is what A0 leaves open. A0 moduli ignore the row and the column. Identical
   C0 are solved once, and that is only a cache.
2. **Tree symmetry on the A0 residues (Lemmas B, C).** Automorphisms of the 2-adic tree (depth 4) and
   the 3-adic tree (depth 2) send every class mod m (m | 5040) onto a class mod m and fix rows and
   columns. Enumerating only "touched children, or the first untouched child" reaches every orbit, by
   the subtree-swap induction (written out again for my own code in §3.4).
3. **Columns are bins (Lemma D).** Fix C0 and the row residues, and let T_D be the set left open in one
   column. The covering can be completed iff the column moduli split into 7 pairwise disjoint groups,
   each of which covers T_D by itself. Row and A0 moduli treat all columns alike, and a column modulus
   acts in one column only. The oracle decides this exactly: a complete search for each subset, then a
   packing DP. The answer is monotone in T_D.
4. **Row search (Lemma E).** A first-uncovered-point search over C0 × Z/5 in row-major order. At the
   first open point it tries every unassigned row modulus through that point, forbidding that class in
   the later branches, and last it "commits" the point to T_D and asks the oracle. It is complete: along
   the branch that follows a given covering, every forbidden class is one that covering does not use,
   and every committed point is one it leaves open. So T_D stays inside that covering's T_D, and
   monotonicity applies.
5. **Pruning (Lemma F).** It uses T_D ∩ row y ⊆ V_y, where V_y is the intersection over the columns of
   the unions of the column-moduli classes that reach row y. The bounds in force on every set below:
   * every row has at most ĉ commits;
   * once e rows have more than ĉ0 commits, every other row has at most ĉ0, because a row that holds
     no E-modulus has V_y built from pure moduli only;
   * in the current row, the open points minus the row's allowance are at most the sum, over the
     unassigned moduli, of their best class in that row;
   * the total capacity Σ cap(m) of the unassigned row moduli covers what the current row and the fresh
     rows still need. Each row modulus lies in one row and covers at most cap(m) = max_s |C0 ∩ (s mod
     m0)| points there.

   The Pareto bound is used only where the output line shows a Pareto set.
6. **Row symmetry and row memo (Lemma G).** P_r = 5 is prime, so every permutation of Z/5 is a symmetry,
   and the E-moduli move with it. Rows can therefore be ordered by the smallest modulus index they use.
   At the start of a fresh row, what remains depends only on the row, the set of assigned moduli, the
   previous key and T_D. Row moduli of earlier rows cannot reach later rows, and the forbidden classes
   of earlier rows are classes of earlier rows. Only failures are cached.

**What is different for these sets.** When all ten column moduli are present (s an A0 or a row
modulus), and for s ∈ {7, 14, 35, 70, 21, 28}, the exhaustive enumeration of Pareto vectors exceeds its
work cap of 4·10^7 and the program runs without that bound (`pareto=none`). Dropping a pruning rule cannot
lose a covering. It only costs time, which is why these sets take 10–100 times longer than the (A) sets.
The program still computes ĉ and ĉ0 exactly. Its own cap of 3·10^8 was never hit: if it had been, ĉ
would fall back to Q = 144. For the ten-column sets, ĉ = 26, ĉ0 = 8 and e = 2. The values for each set
are in its output line.

If the program reports a covering, it rebuilds all residues by the CRT and checks them over Z/5040
(`verified=yes`).

### 2.2 Revalidation on the current build (`logs/validation/`, summary in `compare_summary.txt`)

| Test | Instances | Result |
|---|---|---|
| random small sets (the earlier referee's files), against `brute` (rerun) | 2 706 distinct, 105 covering | 0 disagreements; all witnesses verified |
| random medium sets, against `ref_dfs` (rerun) | 1 198 distinct, 189 covering | 0 disagreements; all witnesses verified |
| the same medium sets with `--nopareto` (the path used by most of the 28 sets) | 1 198 | 0 disagreements |
| k26 control, full set | 1 | COVERS, verified, 19.65 s, 752 983 A0 leaves (same count as in the earlier report) |
| k27 control, full set | 1 | COVERS, verified, 46.71 s, 41 514 315 A0 leaves (same count) |
| k26 minus each modulus | 26 | all NOCOVER, 0.9–30.8 s |
| k27 minus each modulus | 27 | all NOCOVER, 20.4–68.3 s |
| S ∪ {2} (29 moduli; same column structure as S, `pareto=none`, ĉ = 26, ĉ0 = 8) | 1 | COVERS, verified, 545 s |
| S itself | 1 | no answer: I stopped it after about 3 h to free a thread (the search ends at the first covering it meets) |
| S ∪ {4} | 1 | no answer: stopped after 35 min, same reason |

**Deliberately broken variants** (`--break=N`, on the k26 and k27 full controls, which both cover):

| Variant | Bug | k26 | k27 |
|---|---|---|---|
| 2 | forbidden classes never restored on backtrack | NOCOVER (wrong): caught | NOCOVER (wrong): caught |
| 3 | tree symmetry keeps only child 0 | NOCOVER (wrong): caught | NOCOVER (wrong): caught |
| 4 | oracle demands q+1 groups | NOCOVER (wrong): caught | NOCOVER (wrong): caught |
| 5 | ĉ = ĉ0 = 0 | NOCOVER (wrong): caught | NOCOVER (wrong): caught |
| 1 | allowance 1 too small | COVERS: not triggered | COVERS: not triggered |

This matches the earlier report. I did not rerun the earlier referee's slow run with all symmetries off.

### 2.3 A consistency check that came out of the runs

S∖{7} and S∖{14} produce exactly the same row-search statistics: 619 224 983 row nodes, the same oracle
calls, memo hits and row-memo hits. Only the oracle's internal search counts differ. The same holds for
S∖{35} and S∖{70} (1 121 234 081 row nodes). This is what one expects, and here is why. Take S∖{14}. If
the column moduli can be split into 7 groups that cover T_D, then {7} can be one group. The other 8
moduli form 6 groups, so at least 4 of those groups are singletons. Only 3 of those 8 moduli have an odd
m0 (21, 35, 63), so some singleton has an even m0. Then T_D lies in one class mod 2, and {14} alone
covers it. So the oracle gives the same answer with 14 in place of 7, and the converse is trivial. The
argument for 35 ↔ 70 is the same: T_D lies in one class mod 2, so the class of 70 in the right row meets
T_D exactly where the class of 35 does. The bounds ĉ, ĉ0 and e also coincide for each pair, so the two
searches must follow the same path. They do. This is not an independent check of the verdicts. It does
show that the search behaves as its proof says it should.

## 3. Method 2 (mine; no `solver3` code): SAT with symmetry breaking, tree cubes and LRAT checking

Code: `code/sat_cubes.py` (encoder and cube generator), `code/sat_driver.py` (runs cadical 1.7.3 on every
cube, decodes models and verifies them), `code/lrat_check.cpp` (my LRAT proof checker). This method has
no A0/row/column decomposition, no oracle and no pruning bounds. Its only shared idea with `solver3` is
the tree-symmetry lemma, which I proved again and implemented separately.

### 3.1 Encoding

One variable x[m][a] per modulus m and residue a ∈ Z/m. The clauses are:

* at least one residue per modulus, and pairwise "at most one";
* for every n ∈ Z/L, the clause ∨_m x[m][n mod m].

A covering of Z is periodic mod L, so M covers Z iff this CNF is satisfiable. Symmetry breaking (3.3,
3.4) adds clauses, and the problem is split into cubes. By 3.5, M is a covering set iff at least one cube
is satisfiable.

### 3.2 Lemma S1 (symmetries)

Z/5040 ≅ Z/16 × Z/9 × Z/5 × Z/7. For each p^e ∥ L let T_p be the rooted p-ary tree of depth e whose
depth-d nodes are the classes mod p^d. A class mod m (m | L) is, in each coordinate, the set of leaves
below one node of depth v_p(m). Take an automorphism σ_p of each T_p (for e = 1, any permutation of Z/p)
and let g act coordinatewise. Then g maps every class mod m onto a class mod m, because automorphisms
send nodes of depth d to nodes of depth d. So g maps coverings to coverings with the same moduli. ∎

### 3.3 Lemma S2 (value symmetry for p = 5 and p = 7)

Let p ∥ L and let c_1 < … < c_t be the moduli divisible by p. If M covers, it has a covering, equal to
the given one modulo every other prime power, in which for all i and all v ≥ 1: a_{c_i} ≡ v (mod p)
implies a_{c_j} ≡ v−1 (mod p) for some j < i.

*Proof.* Relabel Z/p so that the values a_{c_1}, a_{c_2}, … mod p, taken in order of first appearance,
become 0, 1, 2, …. By S1 the result still covers, and only the p-coordinate changes. After the
relabelling, v first appears after v−1. ∎

Clauses: ¬x[c_i][a] ∨ ∨_{j<i, b ≡ v−1} x[c_j][b], for every a with v = a mod p ≥ 1.

### 3.4 Lemma S3 (tree cubes)

Fix cube moduli m_1, …, m_K: the K = 5 smallest divisors of 144 in the set. For example, 3, 6, 9, 16,
18 for most S∖{s}, and 6, 9, 16, 18, 24 for S∖{3}. In each tree, the node of m_i (depth v_p(m_i)) is
chosen by walking down from the root. At each level a child is *touched* if a node of an earlier m_j lies
in its closed subtree. The walk may go to any touched child, or to the first untouched child only. A cube
is one such choice for all K moduli in both trees, imposed by unit clauses.

*Claim.* Every covering α has an image g·α, with g = σ_2 × σ_3, that lies in some cube.

*Proof.* Induction on i. The automorphism that swaps the subtrees of two untouched siblings fixes the
nodes of m_1, …, m_{i−1}: none of them lies in those subtrees, and nothing outside them moves. Follow the
path of m_i's node. At the first level where it enters an untouched child other than the first untouched
one, swap that child with the first untouched one. Below that point every node is untouched, so further
swaps move the path to child 0 at each level. Earlier choices stay fixed. Do this in both trees. ∎

### 3.5 Putting them together

Take any covering. Apply S3; this changes only the 2- and 3-coordinates. Then apply S2 for p = 7 and
then for p = 5; each changes only its own coordinate, so the cube and the earlier condition are kept. The
result satisfies every clause of its cube's CNF. **Hence: all cubes UNSAT ⇒ M is not a covering set.**
For a SAT answer, the driver reads the model, checks that each modulus has exactly one residue, and
checks the covering over all of Z/L.

### 3.6 Validation of method 2

*Controls that must pass:*

| Test | Result |
|---|---|
| random small sets (same 2 706 as in 2.2), K = 3, against `brute` | 0 disagreements. All 144 COVERS lines (105 distinct sets) have verified models (`logs/validation/sat_small.txt`) |
| constructive check of S2 + S3 (`code/canon_check.py`). I apply the canonicalization of the proofs to every known covering in `data/`: S, k26, k27, the 12 witnesses and the 129 Beltran coverings. Each image must still cover, satisfy the RGS clauses, and lie in an enumerated cube | 144 of 144 pass (`logs/validation/canon_check.txt`) |
| k26 full control, all cubes in order | COVERS, model verified (73 cubes UNSAT before the satisfiable one) |
| k27 full control | COVERS, model verified (39 UNSAT first) |
| S full: cube 71, the cube that `canon_check` puts the given covering in | SAT in 3.2 s, model verified, and it is a covering of S |
| k26 minus 4: all 30 cubes at K = 4 | all UNSAT, and every one of the 30 UNSAT proofs checked by my LRAT checker (below) |
| k26 minus each modulus (26 sets, K = 5) | all 26 NOCOVER, every cube UNSAT, 1 525 s of cadical time in total (`logs/sat_controls/sat_k26_del_part*.txt`; the 26 sets are exactly those of `logs/inst/ctl_k26_del.txt`) |

*Deliberately broken variants (must fail):*

| Variant | Bug | Outcome |
|---|---|---|
| `--break 1` | tree cubes keep only child 0 (drop touched children) | k26 full: NOCOVER (wrong). k27 full: NOCOVER (wrong). **Caught** |
| `--break 4` | RGS off by one (value v requires v−2 earlier) | k26 full: NOCOVER (wrong). **Caught** |
| `--break 2` | RGS compares only with the previous modulus (an over-restriction) | k26 full: still COVERS. Not triggered (a covering in that stricter form exists) |
| `--break 3` / `--break 5` | drop the point clauses of one column / one row (weakens the formula, so a false SAT would be expected and caught by the model check) | k26∖{4}: still NOCOVER in both. Not triggered: that set cannot cover even the reduced target |

### 3.7 LRAT certificates

`code/lrat_check.cpp` is a strict LRAT checker. Each added clause must be derived by unit propagation
along its hints, every hint clause must be unit or falsified, and the empty clause must be reached. It
is fed the same cube CNF that cadical solved (`cadical --lrat --no-binary`).

* Tests that must fail (`code/lrat_tamper.sh`, output in `logs/sat_controls/lrat_tamper.txt`, on cube 0
  of k26∖{4}): a truncated proof (`FAIL no empty clause`), a proof with one changed hint (`FAIL step
  19860 not justified by its hints`), and the correct proof against the same CNF with two clauses swapped
  (`FAIL step 20295 not justified by its hints`). All three were rejected. The intact proof was accepted.
* k26∖{4}: all 30 cubes VERIFIED (824 MB of proofs in total; 126 s solving, 32 s checking).
* S∖{7}: all 76 cubes VERIFIED (`logs/sat_controls/lrat_Sm7_all_part0.txt` and `part1.txt`; an earlier
  3-cube sample is in `lrat_Sm7_sample.txt`). The 76 CNFs given to cadical and the checker are
  byte-identical to the ones the driver generated for the S∖{7} run: `code/cnf_regen_check.py`
  regenerates them through the driver's own code path and compares MD5 sums (`logs/sat_controls/
  cnf_regen_check.txt`: 76 identical), and the cube list matches `logs/sat_deletions/run2_i0_cubes.txt`.
  30.1 GB of proofs in total (largest 763 MB, each deleted after checking), 4 725 s solving, 750 s
  checking. So "S∖{7} is not a covering set" holds without trusting either cadical or `solver3`.

So for the sets whose cubes are LRAT-checked, the verdict depends only on three things: the encoding,
the proofs of S1–S3, and the 119 lines of my own checker. cadical's answers do not need to be trusted.

## 4. Results for claim (F), set by set

"solver3 time" is the program's own wall-clock time for one single-threaded process. Several ran at once
on the same 8 cores, so these are not clean single-core times. S∖{14} was paused for about 3.5 minutes,
and that pause is included. From about 11:00 server time another job, not mine, ran at normal priority
pinned to the same cores 0–7 and took about 4 of them. My processes, at nice 19, then got about half a
core each (seen in `top`). The last eight sets (30, 36, 40, 45, 48, 60, 72, 80) ran entirely under that
load, so their times are roughly doubled.

SAT "CPU" is the sum of cadical times over all cubes. "wall" is with 4 parallel cadical processes
(S∖{5}: 6; S∖{42} and S∖{56}: 3). For S∖{3} the first version of the driver did not sum CPU time; it is
at most 4 × wall ≈ 6 890 s. For S∖{3}, `solver3` shows 0 row nodes because every one of its 507 105
distinct C0 was rejected at the root, before any row search (`calls = rootRejected`). Complete lines are
in `logs/probe/s3_*.txt`,
`logs/solver3_deletions/s3_*.txt` (the set is at the end of each line; index i = 1-based position of s in
S) and `logs/sat_deletions/`.

| s | type | solver3 | solver3 time | A0 leaves | row nodes | Pareto bound | SAT (method 2) | cubes | SAT CPU | SAT wall |
|---|---|---|---|---|---|---|---|---|---|---|
| 3 | A0 | NOCOVER | 43.85s | 2446912 | 0 | no | NOCOVER | 304 | - | 1722.6s |
| 5 | row | NOCOVER | 1192.86s | 7315984 | 1187690628 | no | NOCOVER | 76 | 3873.5s | ~900s |
| 6 | A0 | NOCOVER | 293.88s | 1223456 | 260022099 | no | not run | - | - | - |
| 7 | column | NOCOVER | 490.79s | 7315984 | 619224983 | no | NOCOVER | 76 | 3108.4s | 803.4s |
| 9 | A0 | NOCOVER | 5582.57s | 1364896 | 6334268004 | no | not run | - | - | - |
| 10 | row | NOCOVER | 2883.19s | 7315984 | 2941786231 | no | not run | - | - | - |
| 14 | column | NOCOVER | 714.72s | 7315984 | 619224983 | no | not run | - | - | - |
| 15 | row | NOCOVER | 2926.80s | 7315984 | 3078056048 | no | not run | - | - | - |
| 16 | A0 | NOCOVER | 8131.40s | 1092432 | 7134186641 | no | NOCOVER | 220 | 19110.3s | 4794.7s |
| 18 | A0 | NOCOVER | 4621.13s | 682448 | 4917476262 | no | not run | - | - | - |
| 20 | row | NOCOVER | 6377.15s | 7315984 | 5103195853 | no | not run | - | - | - |
| 21 | column | NOCOVER | 612.84s | 7315984 | 665862771 | no | not run | - | - | - |
| 24 | A0 | NOCOVER | 3734.37s | 437344 | 3580501927 | no | not run | - | - | - |
| 28 | column | NOCOVER | 4154.00s | 7315984 | 4211528235 | no | not run | - | - | - |
| 30 | row | NOCOVER | 7029.04s | 7315984 | 4331813531 | no | not run | - | - | - |
| 35 | E | NOCOVER | 964.23s | 7315984 | 1121234081 | no | NOCOVER | 76 | 6007.3s | 1526.7s |
| 36 | A0 | NOCOVER | 6851.81s | 376736 | 3361500896 | no | not run | - | - | - |
| 40 | row | NOCOVER | 8381.02s | 7315984 | 5267892529 | no | not run | - | - | - |
| 42 | column | NOCOVER | 80.61s | 7315984 | 8447432 | yes | NOCOVER | 76 | 5984.3s | 2012.2s |
| 45 | row | NOCOVER | 7741.85s | 7315984 | 4978823220 | no | not run | - | - | - |
| 48 | A0 | NOCOVER | 5359.74s | 365376 | 3797005098 | no | not run | - | - | - |
| 56 | column | NOCOVER | 415.59s | 7315984 | 297358998 | yes | NOCOVER | 76 | 6017.3s | 2027.9s |
| 60 | row | NOCOVER | 8783.10s | 7315984 | 5316395974 | no | not run | - | - | - |
| 63 | column | NOCOVER | 1042.85s | 7315984 | 645266741 | yes | not run | - | - | - |
| 70 | E | NOCOVER | 1163.62s | 7315984 | 1121234081 | no | not run | - | - | - |
| 72 | A0 | NOCOVER | 5775.55s | 243952 | 2729619563 | no | not run | - | - | - |
| 80 | row | NOCOVER | 7583.80s | 7315984 | 5141118671 | no | not run | - | - | - |
| 84 | column | NOCOVER | 42.30s | 7315984 | 13562058 | yes | NOCOVER | 76 | 4142.4s | 1089.1s |

**(F): confirmed.** `solver3` answers NOCOVER for all 28 sets S∖{s}. I checked that the 28 output lines
are for 28 distinct sets, each S minus exactly one modulus, and that together they cover every s ∈ S.
For 8 of them (s = 3, 16: A0; s = 5: row; s = 7, 42, 56, 84: column; s = 35: E) method 2 also answers
NOCOVER, with every cube UNSAT. Method 2 shares no search code with `solver3`. For S∖{7} all 76 cube
refutations are also LRAT-checked (§3.7). For the other 20 sets the verdict rests on `solver3` alone: on
the proofs in §2.1, which I re-read against the code, and on its revalidation in §2.2. That revalidation
includes 53 single-deletion controls of the same kind (k26 and k27), all correct, and four of five
deliberately broken builds were caught.

## 5. Claims (G) and (H)

**(G).** If (E) and (F) hold, S is irreducible. Let N ⊊ S. Then N ⊆ S∖{s} for some s. If N covered Z
with residues (a_m), then S∖{s} would cover Z with the same residues on N and arbitrary residues on the
other moduli, contradicting (F). Also ∅ is not a covering set. So every m ∈ S exceeds 1, S is a covering
set (E), and no proper subset is. So S is irreducible, |S| = 28 and max S = 84, hence m(28) ≤ 84.
(E) and (F) are confirmed (§1, §4), so **(G) is confirmed.**

Consistency check: S meets the necessary condition of Lemma 1 for irreducibility, |S_p| ≥ p for every
p^e ∥ 5040. S_2 = {16, 48, 80} (3 ≥ 2), S_3 = {9, 18, 36, 45, 63, 72} (6 ≥ 3), S_5 has 11 elements and
S_7 has 10.

**(H).** The definitions in the claims files agree with the Lean file:

* `IsCoveringSet M`: every m ∈ M has 1 < m, and there are residues a with ∀ z ∈ ℤ, ∃ m ∈ M, z ≡ a m
  (mod m).
* `IsIrreducibleCoveringSet M`: covering, and ∀ N ⊂ M, ¬ IsCoveringSet N. The residues are chosen
  afresh for N.
* The "minimum" in `erdos_1189.parts.ii` is the least element of `largestModulus k`, which is m(k) as
  defined in the claims.

(D) says that no irreducible 28-set has maximum ≤ 83. (G) gives one with maximum 84. Both use the same
definitions, so m(28) = 84 follows. I see no gap in how (G) and (D) combine. Two remarks:

1. (D) rests on (A), and (A) was proved only by `solver3`, the same program I use for (F). So a
   systematic false "no covering" bug in `solver3` would affect (A) and (F) together. For (F) my SAT
   method is an independent check on 8 of the 28 sets (s = 3, 5, 7, 16, 35, 42, 56, 84). For (A) no
   independent check exists, neither in the earlier review nor here. I did not run my SAT method on the
   six (A) sets: judging by the deletion sets it would cost several CPU-hours per set, and (A) was outside
   this brief.
2. (H) also needs (B) and (C). I relied on the earlier referee's verdict for them and did not redo them.

**(H): confirmed, conditional on (A)–(D) as accepted by the earlier referee.** (G) and (D) combine
without a gap.

## 6. Time used

Server wall clock: from about 07:35 to 14:52 (server time), about 7.3 hours. My processes never used more
than 8 threads, except once: a race in a launcher script started a 9th cadical for a short time, and I
killed it. From about 11:00 another job, not mine, shared the same 8 cores (§4).

| Work | Time |
|---|---|
| `solver3` on the 28 sets | 102 975 s ≈ 28.6 thread-hours (42 s to 8 783 s per set; §4) |
| `solver3` revalidation (§2.2) | ≈ 0.8 thread-hours, plus ≈ 3.6 thread-hours on two controls I stopped (S: ≈ 3 h; S ∪ {4}: 35 min) |
| method 2 on 8 deletion sets | ≈ 55 100 s ≈ 15.3 CPU-hours (S∖{3} counted as 4 × wall) |
| method 2 validation and controls (§3.6) | ≈ 8 100 s ≈ 2.2 CPU-hours, including partial runs I stopped |
| LRAT | k26∖{4}: 158 s. S∖{7}: 4 725 s solving with proof output, 750 s checking |
| local machine | only light scripts: `check_E.py`, `canon_check.py`, `compare.py`, `summarize.py` |

Memory: at most about 1.3 GB per `solver3` process, so at most about 11 GB in total. Disk in
`~/ref1189b`: under 2 GB at all times (each LRAT proof was deleted after checking, at most two were on
disk at once, and the largest was 763 MB); about 0.2 GB at the end.

## 7. Files

Everything is under `problems/1189/review/referee_y84/`.

* `REPORT.md`: this report.
* `code/`:
  * copies, unchanged, of the earlier referee's `solver3.cpp`, `brute.cpp`, `ref_dfs.cpp`, `compare.py`
    and `gen_random.py`;
  * mine: `check_E.py` (claim E), `make_sets.py` (the 28 sets), `make_controls.py` (control sets),
    `sat_cubes.py` (encoder, symmetry breaking and cubes, with the broken variants), `sat_driver.py`,
    `sat_one_cube.py`, `canon_check.py`, `cnf_regen_check.py`, `lrat_check.cpp`, `lrat_seq.sh`,
    `lrat_tamper.sh`, `summarize.py` (the table in §4);
  * the shell scripts that launched the runs on the server: `run_s3_deletions.sh`, `s3_worker.sh`,
    `s3_extra_then_worker.sh`, `run_s3_validation.sh`, `val_streamA.sh`, `val_streamB.sh`,
    `run_cubes.sh`, `run_sat_controls.sh`, `sat_ctl_stream1.sh`, `sat_ctl_stream2.sh`,
    `sat_ctl_stream3.sh`, `stop_sat_after3.sh`, `fill_sat_k26.sh`, `fill_lrat_sm7.sh` (stopped before it
    started; the S∖{7} LRAT run was launched by hand with `lrat_seq.sh`), `run_sat_more.sh`,
    `stop_sat_more.sh`.
* `logs/`:
  * `check_E.txt`, `deletion_sets.txt`, `formal_conjectures_1189.lean`;
  * `inst/`: every instance file given to the programs;
  * `probe/` and `solver3_deletions/`: the `solver3` output (`s3_i.txt`), its progress lines
    (`s3_i.err`) and the set (`seti.txt`) for all 28 sets;
  * `sat_deletions/`: method 2 on the deletion sets, with per-cube times and cube lists;
  * `validation/`: the revalidation of `solver3` and method 2 (`compare_summary.txt` is the summary),
    `canon_check.txt` and its input;
  * `sat_controls/`: method 2 controls, broken variants, and the LRAT results.

The server directory `~/ref1189b` holds the same code, the built binaries and the raw outputs.

OVERALL: NO REFUTATION FOUND
