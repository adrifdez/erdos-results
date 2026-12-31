# Referee report: Erdős problem 1191, claim ρ_35 = 1290/961

Written by an AI referee (Claude, Anthropic). No human has reviewed it.

The claim under review is in `../claims.md`. Following the independence rules, I read only that file. All code here is my own and was written from scratch. I used the published values only as controls, and I recomputed independently every one that was cheap enough to recompute.

## 0. Result in one paragraph

Part (a) holds: the witness is a Golomb ruler with 36 marks. Its maximum of b_k/k² is exactly 1290/961, attained only at k = 31.

Part (b) holds as far as exhaustive search can show. Two programs, written separately, explored the strict problem in full: no Golomb ruler with 36 marks has max_k b_k/k² < 1290/961. The main program visited 80,605,501,967 nodes in 1024 parts, using 3,540 CPU-seconds and about 10 minutes of wall time on 6 processes. A full non-strict enumeration at ≤ 1290/961 found exactly one ruler, the witness. That ruler is therefore the unique optimum. A second search program, written separately with different data structures and a different formula for the bound, explored the same strict tree. It agrees exactly: 80,605,501,967 nodes, the same count at every depth, and 0 solutions.

I found no reason to think the claim is false.

## 1. Part (a): the witness

Script: `code/check_witness.py`. It uses exact arithmetic with `fractions.Fraction` and works straight from the definition.

```
marks 36 differences 630 distinct 630
max ratio 1290/961 1.3423517169614985 attained at k = [31]
PART_A PASS
```

The script checks that b_0 = 0, that the marks strictly increase, and that all C(36,2) = 630 positive differences are distinct. It also checks that max_{1≤k≤35} b_k/k² = 1290/961 and that the only maximising index is k = 31.

## 2. Part (b): reformulation

Let V = N/D with N, D positive integers, and take integers b ≥ 0 and k ≥ 1. Put x = Nk²/D.

- **Strict bound.** b/k² < V ⇔ b < x ⇔ b ≤ ⌈x⌉ − 1. If x is an integer, b < x ⇔ b ≤ x − 1 = ⌈x⌉ − 1. Otherwise b < x ⇔ b ≤ ⌊x⌋ = ⌈x⌉ − 1. The main program computes ⌈x⌉ as (Nk² + D − 1) div D. The second program uses the equivalent form ⌊(Nk² − 1)/D⌋, from bD < Nk² ⇔ bD ≤ Nk² − 1.
- **Non-strict bound.** b/k² ≤ V ⇔ b ≤ ⌊x⌋ = Nk² div D.

So claim (b) holds exactly when no sequence 0 = b_0 < b_1 < … < b_35 with all differences distinct satisfies b_k ≤ U_k for k = 1..35. Here U_k = ⌈1290k²/961⌉ − 1:

```
U = 1 5 12 21 33 48 65 85 108 134 162 193 226 263 302 343 387 434 484 536 591 649 710 773 838 907 978 1052 1128 1208 1289 1374 1461 1551 1644
```

Since 961 = 31² and gcd(1290, 961) = 1 (1290 = 2·3·5·43), 1290k²/961 is an integer only when 31 | k. So for n = 35 the strict and non-strict bounds differ only at k = 31, where they are 1289 and 1290. The same holds for each published control: the bounds differ only at k = √(denominator), namely k = 28, 26, 29 and 30 for n = 31, 32, 33 and 34.

## 3. Main search program (`code/gsearch.c`) and proofs

### 3.1 Enumeration

The program runs a depth-first search on k. At depth k it holds a *valid prefix* (b_0, …, b_k): a Golomb ruler with b_i ≤ U_i for every i ≤ k. It tries every b_{k+1} = b_k + s with 1 ≤ s ≤ U_{k+1} − b_k, in increasing order of s. It accepts a candidate exactly when the extended prefix is a Golomb ruler, and a valid prefix of length n + 1 is reported as a solution.

**Completeness.** Any prefix of a valid ruler is itself a valid prefix, because a prefix of a Golomb ruler is a Golomb ruler and the bounds are per index. By induction on k, the search reaches every prefix of every valid ruler, and therefore every valid ruler.

**Soundness.** A reported sequence is a valid prefix of full length, so it is a valid ruler.

The search uses **no pruning** other than the bounds b_k ≤ U_k and the Golomb condition. During development I tried a lookahead bound: the remaining gaps must be distinct values outside the current difference set, so their sum is at least the sum of the smallest such values. It removed less than 0.01 % of nodes, so I left it out of the final code.

### 3.2 Golomb test with bitsets

At depth k let P_k = {b_0, …, b_k} and D_k = {b_j − b_i : i < j ≤ k}. The program keeps three sets as bitsets:

- L_k = {b_k − b_i : 0 ≤ i ≤ k}. This includes 0.
- D_k, the differences used so far.
- C_k = {g ≥ 1 : ∃ i ≤ k with g + (b_k − b_i) ∈ D_k}.

**Lemma 1.** Let s ≥ 1. The prefix extended by q = b_k + s is a Golomb ruler if and only if s ∉ C_k.

*Proof.* The new differences are q − b_i = s + (b_k − b_i) for i ≤ k. They are pairwise distinct because the b_i are distinct. The old differences D_k are pairwise distinct by assumption. So all the differences are distinct exactly when no new difference lies in D_k, which is the condition s ∉ C_k. ∎

**Lemma 2 (update).** Suppose s is accepted. Then:

- D_{k+1} = D_k ∪ (L_k + s)
- L_{k+1} = (L_k + s) ∪ {0}
- for g ≥ 1, g ∈ C_{k+1} ⇔ (g + s ∈ C_k) or (g ∈ D_{k+1})

*Proof.* The first two identities follow directly from the definitions. For the third, g ∈ C_{k+1} means g + (q − b_i) ∈ D_{k+1} for some i ≤ k + 1.

- When i = k + 1, the condition reads g ∈ D_{k+1}.
- When i ≤ k, it reads g + s + (b_k − b_i) ∈ D_k ∪ (L_k + s). The D_k part is exactly g + s ∈ C_k.
- The remaining case is g + s + (b_k − b_i) = s + (b_k − b_j) for some j ≤ k. Then g = b_i − b_j > 0, so g ∈ D_k ⊆ D_{k+1}, which is already covered by the case i = k + 1. ∎

In code, with bit v of a bitset standing for the value v:

- L ← (L << s) | 1
- D ← D | (L << s)
- C ← (C >> s) | D

**Range.** Every element of L_k, D_k and C_k lies in [0, b_k] ⊆ [0, U_n]. For C_k, g ∈ C_k implies g + (b_k − b_i) ∈ D_k ⊆ [1, b_k]. Bitsets have 48 words, and U_35 = 1644 needs 26, so no bit is ever lost in a shift.

Two further implementation invariants hold:

- Every bitset has zero padding of 50 words below and above, so shifts read zeros outside the live range.
- When a depth is rewritten with fewer words, the stale words above are cleared. So all words above the live range are always zero.

### 3.3 Leaf skip (an optimisation, not pruning)

Take a candidate q at depth k + 1 < n. Before building the full state, the program uses the formula of Lemma 2 to compute the words of C_{k+1} that cover the gaps [1, U_{k+2} − q]. It skips the recursive call when none of those gaps is free. By Lemma 1 that call would accept no candidate, so it would produce no node. The node itself is still counted.

This was checked as follows: in all 288 brute-force comparisons, node counts and solution counts are identical with the leaf skip on and off (§5.1). Mutant M2 shows the controls detect a faulty leaf skip (§5.6).

### 3.4 Splitting into parts

At the split depth d, the j-th node in depth-first order that enters the recursion gets id j. Part p explores only the subtrees whose id ≡ p (mod P). Every part runs the same deterministic code on the same tree above depth d, so the ids agree across parts.

Each run checks this. All parts must report the same total number of prefixes, those totals must add up, and the depth profile above d must be identical in every part. A further control (§5.5) compares split runs against a single unsplit run.

## 4. Second program (`code/simple.c`)

The second program shares no code or data structures with the first:

- It stores used differences in a byte array.
- It tests each candidate x by looking up x − b_i for i = k, k−1, …, 0 directly.
- It computes the bounds as ⌊(Nk² − 1)/D⌋ (strict) and ⌊Nk²/D⌋ (non-strict).
- It has no leaf skip, and splits on its own prefix ids, which include leaves.

Both programs enumerate the same set of valid prefixes, so the number of nodes at each depth must agree exactly.

Agreement observed:

| Case | Main program | Second program |
|---|---|---|
| n = 28 strict | 85,415,930 nodes | 85,415,930 nodes, identical depth profile |
| n = 29 non-strict | 341,376,157 nodes | 341,376,157 nodes |
| n = 35 strict | 80,605,501,967 nodes | 80,605,501,967 nodes, identical depth profile, 0 solutions |

## 5. Controls

### 5.1 Brute force with no shared code (`code/brute.py`)

The brute force is pure Python with sets and exact fractions. It enumerates rulers straight from the definition, comparing each mark with `Fraction(x, k*k) < V` or `<= V`, and has no bitsets and no formula for U_k.

- **Counts.** For n = 1..12, twelve values of V (1, 145/144, 65/64, 51/49, 53/50, 52/49, 119/108, 10/9, 9/8, 8/7, 7/6, 6/5), and both the strict and the non-strict case, the number of rulers equals the main program's count in full-enumeration mode, with the leaf skip on and off. Every ruler the main program printed was re-verified and none was repeated. **288 / 288 PASS** (`logs/controls/brute_suite_gs.out`).
- **ρ_n.** An exact-fraction branch and bound computed ρ_n for n = 1..26 (`logs/controls/brute_rho_all.txt`):

  | n | ρ_n |
  |---|---|
  | 1–12 | 1 |
  | 13 | 145/144 |
  | 14 | 65/64 |
  | 15 | 51/49 |
  | 16 | 53/50 |
  | 17 | 52/49 |
  | 18 | 119/108 |
  | 19 | 10/9 |
  | 20 | 451/400 |
  | 21 | 147/128 |
  | 22 | 147/128 |
  | 23 | 94/81 |
  | 24 | 341/288 |
  | 25 | 695/576 |
  | 26 | 206/169 |

  These agree with the published values for n ≤ 12 and for n = 21..26. For every n = 1..26 the main program finds no ruler strictly below ρ_n, and finds a ruler at ≤ ρ_n that attains exactly ρ_n. **52 / 52 PASS** (`logs/controls/rhofile_gs.out`).

### 5.2 Published values, n = 21..30 (unsplit runs)

For each n, the program found NONE at strict ρ_n, and FOUND a ruler at ≤ ρ_n. Each found ruler was re-verified in Python and has max ratio exactly ρ_n. **20 / 20 PASS** (`logs/controls/published_21_30_gs.out`).

| n | strict nodes |
|---|---|
| 21 | 350,809 |
| 23 | 675,612 |
| 25 | 8,249,957 |
| 26 | 16,236,205 |
| 27 | 40,119,673 |
| 28 | 85,415,930 |
| 29 | 341,376,155 |
| 30 | 1,478,610,157 |

### 5.3 Published values, n = 31..34 (split runs, full enumeration both ways)

| n | V | strict nodes | strict solutions | non-strict nodes | non-strict solutions |
|---|---|---|---|---|---|
| 31 | 1013/784 | 2,390,773,375 | 0 | 2,390,773,501 | 1 (max = V at k = 28) |
| 32 | 885/676 | 7,506,935,350 | 0 | 7,507,033,384 | 1 (max = V at k = 26) |
| 33 | 1112/841 | 19,082,533,372 | 0 | 19,082,535,237 | 1 (max = V at k = 29) |
| 34 | 1201/900 | 49,671,234,462 | 0 | 49,671,236,031 | 1 (max = V at k = 30) |

All parts finished and were consistent (`logs/runs/n3*_*.summary`). **8 / 8 PASS.**

The unique optimal rulers found are:

```
n=31: 0 1 5 7 15 24 42 45 76 102 122 138 185 196 228 250 309 358 397 425 450 560 615 644 694 797 853 886 1013 1085 1158 1224
n=32: 0 1 4 9 11 30 43 55 70 103 126 150 178 200 214 263 279 368 406 426 504 510 591 628 747 792 885 902 920 1036 1136 1222 1331
n=33: 0 1 4 6 17 24 32 54 83 93 129 138 150 223 248 281 295 322 408 457 509 547 618 662 722 765 829 929 1010 1112 1180 1260 1348 1439
n=34: 0 1 4 9 19 21 32 46 75 108 132 138 185 211 250 294 332 372 420 427 487 521 571 641 734 786 877 946 1018 1103 1201 1262 1326 1453 1534
```

### 5.4 Cross-version check

An earlier development version of the main program did its bitset work with bounds-checked word access and had no leaf skip; its source was superseded during development. It ran unsplit for strict n = 28..32 (`logs/estimates/`), and its node counts equal the final program's exactly:

| n | nodes |
|---|---|
| 28 | 85,415,930 |
| 29 | 341,376,155 |
| 30 | 1,478,610,157 |
| 31 | 2,390,773,375 |
| 32 | 7,506,935,350 |

### 5.5 Split versus unsplit

The split runs were compared with one unsplit run. The two must give the same solutions, the same depth profile below the split, and the same profile above it in every part, and the prefix ids must partition. **3 / 3 PASS** (`logs/controls/split29_*.out`, and the `gs` split line in `logs/controls/mutants.out`):

- n = 26, V = 206/169, non-strict, split depth 8, 8 parts
- n = 29, V = 495/392, strict, split depth 9, 16 parts
- n = 29, V = 495/392, non-strict, split depth 9, 16 parts

### 5.6 Mutants

Each mutant is the main program built with `-DMUT=m`. Each one was run against three suites: the brute-force counts for n ≤ 6, the published values for n = 21..27, and the n = 26 split check. All results are in `logs/controls/mutants.out`.

| Mutant | Change | Result |
|---|---|---|
| M1 | strict bound uses ⌊Vk²⌋ (off by one) | **fails**: 16 brute counts, and all 7 published "none below" checks (it finds the optimal ruler) |
| M2 | leaf skip ignores a gap exactly equal to the bound | **fails**: 2 brute counts (n = 6, V = 51/49: 119 instead of 120), and all 7 published "found at" checks |
| M3 | C update omits D (C ← C >> s) | **fails**: 115 brute counts, 14/14 published (accepts 0 1 2 3 …) |
| M4 | L update omits the new mark's 0 | **fails**: 92 brute counts, 14/14 published |
| M5 | candidate scan starts at gap 2 | **fails**: 138 brute counts, all 7 published "found at" checks (nothing found) |
| M6 | split drops the last part | **fails**: the split check (prefix ids and depth profile inconsistent) |
| (none) | unmodified program on the same suites | 144 / 144, 14 / 14, 1 / 1 PASS |

Every mutant fails at least one control. The split check was not run for M3 and M4, because they accept non-Golomb sequences and a full count does not finish in reasonable time. Both already fail the other two suites. Two earlier mutant runs were stopped by hand and restarted with a smaller brute-force range, because M3 and M4 printed millions of invalid "rulers"; their partial logs are kept as `mutants_attempt*.out`.

## 6. The n = 35 runs

| Run | Program | Parts | Nodes (unique) | Solutions | CPU s | Wall |
|---|---|---|---|---|---|---|
| strict 1290/961, stop at first | main | 1024 (split depth 10, 4,667,697 prefixes) | 80,605,501,967 | **0** | 3,540 | ≈ 10 min on 6 processes |
| non-strict 1290/961, all solutions | main | 1024 (same split) | 80,605,502,482 | **1**: the witness | 3,602 | ≈ 9 min on 7 processes |
| strict 1290/961 | second | 512 (split depth 9, 899,725 prefixes) | 80,605,501,967 | **0** | 33,248 | ≈ 80 min on 7 processes |

Strict depth profile (nodes at depths 1..35) from the main program:

```
1 3 15 89 584 4057 25722 158468 899725 4680704 21275497 86203668 288696756 858918018 2198908349 4561671587 7782693393 11314020885 13888415451 13711368631 11139445985 7607405222 4273494662 1914260012 688379635 205173315 48516939 9272046 1416566 177424 17092 1364 96 6 0
```

The second program produced exactly the same profile, depth by depth (`logs/runs/simple_n35_strict.summary`, `MATCHES_MAIN_PROGRAM_DEPTH_PROFILE True`).

The run is internally consistent in two ways:

- **Strict and non-strict profiles.** The non-strict profile is identical for depths 1–30, as it must be, because the bounds differ only at k = 31. From depth 31 on it has 480, 31, 2, 1 and 1 extra nodes at depths 31 to 35. Those 515 extra nodes are exactly the difference in totals.
- **The unique non-strict solution is the witness.** Its marks are `0 1 4 10 … 1541 1619`; it is a Golomb ruler and its maximum ratio is 1290/961, attained only at k = 31. So no other ruler reaches ≤ 1290/961, and none at all falls strictly below.

Six prefixes of length 35 (b_0..b_34) satisfy the strict bounds, but none extends to b_35 ≤ 1644.

Rates on the server: about 25–28 million nodes per second per process for the main program, and about 3.6 million for the second.

## 7. Limitations and what I could not settle

- These are computer results; nobody has checked a formal certificate. Several pieces of evidence support correctness:
  - the proofs in §3;
  - exact agreement with a brute force that shares no code (n ≤ 12 counts, and ρ_n for n ≤ 26);
  - exact node-count agreement with a second, separately written search, including the full n = 35 strict tree;
  - agreement with every published ρ_21..ρ_34;
  - the mutant tests.
- The published values for n = 27..34 were confirmed only by my own search programs, not by the Python brute force, which is too slow there.
- I relied on the definition as stated in `claims.md`. I did not read the original problem page, which I was told not to consult, so I cannot say whether that definition matches the source of problem 1191.
- The search covers exactly what claim (b) states. I checked nothing about the published lower bound 162/121 beyond the fact that it is consistent with the result.

## 8. Files

- `code/check_witness.py`: part (a).
- `code/gsearch.c`: main search, built with `-DMUT=1..6` for the mutants; `code/build.sh` builds all variants.
- `code/simple.c`: second, separately written search.
- `code/brute.py`: Python brute force (counts and ρ_n branch and bound).
- `code/controls.py`, `code/mutants.sh`: control suites.
- `code/bigrun.sh`, `code/simplerun.sh`, `code/published_big.sh`: split runs.
- `code/aggregate.py`, `code/simple_aggregate.py`: aggregation and consistency checks for split runs.
- `logs/controls/`: brute force, ρ_n, published values, split and mutant logs.
- `logs/estimates/`: unsplit strict runs for n = 31 and 32 from the earlier development version.
- `logs/runs/`: per-run summaries, a tarball of every per-part output of the main program for n = 31..35, and a tarball of the second program's n = 35 per-part outputs.

OVERALL: NO REFUTATION FOUND
