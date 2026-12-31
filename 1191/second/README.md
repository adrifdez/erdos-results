# Erdős #1191, second program: `profile2`

Written independently of the first program: this program and its tests were written without reading the first program, its runs or the project notes.

## The question

A Golomb ruler with n+1 marks is 0 = b_0 < b_1 < … < b_n, with all differences b_j − b_i (i < j) distinct.
ρ_n = min over such rulers of max_{1≤k≤n} b_k / k².

For a rational V = num/den > 0 the program decides whether some Golomb ruler satisfies

* strict mode: b_k < V·k² for every k = 1..n, or
* non-strict mode: b_k ≤ V·k² for every k = 1..n.

Strict `NONE` proves ρ_n ≥ V. Non-strict `FOUND` prints a ruler with max b_k/k² ≤ V, which proves ρ_n ≤ V.
Both together give ρ_n = V.

## Files

| File | Role |
|---|---|
| `profile2.c` | the search (C, exact integers) |
| `parts.py` | runs the P parts of one question in parallel and adds them up |
| `brute1191.py` | brute force with `fractions.Fraction`: enumerates rulers, computes ρ_n by branch and bound, verifies a ruler from the definition |
| `compare_small.py` | compares solution counts of `profile2 -c` with `brute1191.py` for n ≤ 12 |
| `find_rho.py` | determines ρ_n with `profile2` alone, by bisection over the fractions b/k² |
| `check_values.py` | for each n: strict at ρ_n must be `NONE`, non-strict at ρ_n must be `FOUND`, and the ruler is checked with fractions |
| `sample.py` | estimates the size of a search by running s of its P parts (each part is a systematic sample of the prefixes) |
| `out/` | outputs of every validation run |

Build: `gcc -O3 -march=native -o profile2 profile2.c`.

Usage:

```
./profile2 N NUM/DEN strict|nonstrict [-p I/P] [-d DEPTH] [-c] [-g] [-v]
```

* `-p I/P` runs part I (0-based) of P; default `0/1`.
* `-d DEPTH` is the prefix depth that defines the parts (default 8, clamped to N).
* `-c` counts every ruler instead of stopping at the first one.
* `-g` adds rule 2 below (off by default: it is correct but does not pay).
* `-v` prints the nodes per depth and the caps.

The last line is `RESULT n=.. V=num/den mode=strict|nonstrict part=i/P verdict=NONE|FOUND nodes=..`, followed on `FOUND` by `RULER b_0 b_1 … b_n`. A `STATS` line before it gives the seconds and the number of prefixes.

Deciding strict mode at (n, num, den) over P parts, on one machine:

```
python3 parts.py N NUM/DEN strict P 8
```

or by hand, one process per part, the global verdict being `NONE` only if all P parts say `NONE`:

```
for i in $(seq 0 $((P-1))); do nice -n 19 ./profile2 N NUM/DEN strict -p $i/$P -d 8 > part_$i.txt & done; wait
```

Depth 8 gives about 10⁵ prefixes for n = 32..35, enough for P ≤ 64. For many more parts, for example P = 512 fed to a queue, use `-d 10` (4.7·10⁶ prefixes at n = 35, V = 1290/961). Every part must use the same N, NUM/DEN, mode, `-d`, P and `-g` setting.

## Integer envelope

All tests on V are done once, in exact integer arithmetic.

* Strict: for an integer b and a real x, b < x ⟺ b ≤ ⌈x⌉ − 1. With x = num·k²/den, U_k = ⌈num·k²/den⌉ − 1 = ⌊(num·k² − 1)/den⌋. The last equality: write a = num·k² = q·den + r with 0 ≤ r < den. If r = 0, ⌈a/den⌉ − 1 = q − 1 = ⌊(q·den − 1)/den⌋. If r ≥ 1, ⌈a/den⌉ − 1 = q = ⌊(q·den + r − 1)/den⌋ because 0 ≤ r − 1 < den.
* Non-strict: b ≤ x ⟺ b ≤ ⌊x⌋, so U_k = ⌊num·k²/den⌋.

`num·k²` is computed in 64-bit integers (num and den are 64-bit, k ≤ 64, and the program refuses envelopes above 4·10⁶).
So in both modes the question is exactly: is there a Golomb ruler with b_k ≤ U_k for k = 1..n?

## The search

Depth-first search in absolute coordinates. The state is the list of marks b_0 = 0, b_1, …, b_{k−1} and a bitset `used` indexed by difference value, holding exactly the set D of the differences b_j − b_i of the marks placed so far (plus the value 0, so that a gap of 0 is never proposed).

At depth k the candidates x for b_k run over b_{k−1} < x ≤ cap_k (cap_k is defined under rule 1). A candidate is accepted if and only if none of the k new differences x − b_i (0 ≤ i < k) is in D:

* the difference with the previous mark, x − b_{k−1}, is tested by enumerating x = b_{k−1} + g only over the gaps g whose bit in `used` is clear (a scan of the bitset words of `used` itself, unshifted);
* the other k − 1 differences x − b_i are then read one by one from `used`, in groups of three, nearest marks first, stopping at the first group that hits.

On acceptance the k bits are set, the search recurses, and on return the same k bits are cleared. No shifted or relative bit set is kept.

**Soundness.** Invariant: `used` is exactly D(b_0..b_{k−1}) ∪ {0}. The k new differences x − b_i are pairwise distinct because the b_i are distinct, and none is in D by the test, so the extended prefix again has all differences distinct, and setting their bits keeps the invariant. Clearing them on return restores it. Every ruler reported at depth n is therefore Golomb, and it lies under the envelope because cap_k ≤ U_k.

**Completeness.** Let 0 = b_0 < … < b_n be any Golomb ruler with b_k ≤ U_k. By rule 1, b_k ≤ cap_k for every k. Its prefix (b_0..b_{k−1}) is Golomb, so the new differences b_k − b_i are not in D(b_0..b_{k−1}), and b_k is in the candidate range. So the search accepts b_1, then b_2, …, and reaches the ruler. In counting mode (`-c`) every such ruler is counted exactly once, because the search tree branches on distinct values of b_k.

**Nodes.** `nodes` is the number of accepted placements at depths 1..n (the root is not counted). In a `NONE` run, this is the size of the whole tree, which depends only on n, the U_k and the rules in force. With rule 1 alone, it equals the reference counts exactly for n = 28..32 (see the tables below).

## Pruning rules and their proofs

### Rule 1 (always on): b_k ≤ cap_k = min_{k≤j≤n} (U_j − T(j−k)), with T(m) = m(m+1)/2

Take any Golomb ruler under the envelope and k ≤ j ≤ n. Then b_j − b_k = (b_{k+1} − b_k) + … + (b_j − b_{j−1}), a sum of j − k consecutive gaps. Each gap is a difference of the ruler, so the j − k gaps are distinct positive integers, and their sum is at least 1 + 2 + … + (j − k) = T(j−k). Hence b_k ≤ b_j − T(j−k) ≤ U_j − T(j−k). For j = k this is b_k ≤ U_k. Taking the minimum over j gives b_k ≤ cap_k. ∎

### Rule 2 (only with `-g`): unused-gap sum

After placing b_0..b_k with difference set D_k, let s_m be the sum of the m smallest positive integers not in D_k. If b_k + s_m > cap_{k+m} for some 1 ≤ m ≤ n − k, the subtree is pruned.

Proof. In any completion, the gaps b_{k+1} − b_k, …, b_{k+m} − b_{k+m−1} are m distinct differences of the final ruler, and none of them is in D_k, since a Golomb ruler has no repeated difference. Their sum is therefore at least s_m. So b_{k+m} ≥ b_k + s_m, and rule 1 for index k + m gives b_{k+m} ≤ cap_{k+m}. ∎

The node is still counted (it was a valid placement), only its children are skipped. Rule 2 changes almost nothing here: at n = 28 it removes 6,689 of 85,415,930 nodes and doubles the time. It stays off by default. It was kept only because it is proved and tested (`compare_small.py` runs it on every case).

## Parallel split

The parts depend only on (n, V, mode, rules in force, prefix depth d, P). Let d' = min(d, n).

All parts run the same deterministic depth-first search, which tries candidates in increasing order. Every time the search reaches an accepted node at depth d', it gives that node the next ticket number t = 0, 1, 2, … Part i descends below a depth-d' node only if t ≡ i (mod P). Nodes at depths < d' are counted only by part 0; nodes at depth ≥ d' are counted by the owner of their depth-d' ancestor.

Claim: for every P and d, the depth-d' nodes owned by the parts 0..P−1 are all the depth-d' nodes of the full tree, each owned exactly once. Below each of them, the owner explores the same subtree as the unsplit search. So the union of the parts is the whole search, and the node counts of the parts add up to the unsplit count.

Proof. (1) Whether a node is accepted depends only on its own prefix: the candidate range uses cap_k, which depends only on (n, V, mode), the test uses D of the prefix, and rule 2 uses D_k and the caps. (2) The order of the visits to depth-d' nodes is lexicographic order on (b_1, …, b_{d'}). Above depth d', no part skips anything, and when a part skips the subtree of a non-owned depth-d' node, it skips nothing at depth ≤ d'. So in every part, the depth-d' nodes are reached in the same order and receive the same tickets as in the unsplit search. (3) The residues t mod P partition the tickets, so each depth-d' node has exactly one owner. (4) Because `used` is restored on every return, the state on entering an owned depth-d' node is exactly D of its prefix, as in the unsplit search, so its subtree is explored identically. (5) Every node at depth ≥ d' has a unique ancestor at depth d', which by (1) is itself accepted. Every ruler under the envelope is a depth-n node, so it lies in exactly one part. ∎

Consequently the global verdict is `NONE` exactly when every part says `NONE`. With `-c` the counts of the parts add up to the total, and so do the nodes of `NONE` runs. This was tested: `compare_small.py` runs every small case in 3 parts at depth 4 and checks that both the solution counts and the node counts add up to those of the unsplit run.

## Validation

All runs on the server, under `nice -n 19`. The outputs are in `out/`.

### 1. Brute force with fractions, n ≤ 12 (`compare_small.py`, output `out/compare_small_final.out`)

`brute1191.py` enumerates every Golomb ruler with b_k/k² < V (or ≤ V), using `Fraction` comparisons and no rule other than the definition. For each n = 1..12, the test values of V are 1, 17/16, 9/8, 6/5, 5/4, 4/3, 3/2, 7/4 and 2, plus the fractions b/k² ≤ 6/5 whose denominator is n² or 4, 9, 16, 25, 36 (these make the strict and non-strict envelopes differ). Values were capped for the larger n: up to 7/4 for n = 8, 5/4 for n = 9 and 6/5 for n = 10..12. For each case and both modes, the check requires:

* the same number of rulers for `profile2 -c`, for `profile2 -c -g`, and for the sum over 3 parts;
* the same first ruler in lexicographic order;
* the same node total split and unsplit.

Result: 448 cases (224 pairs (n, V) × 2 modes), all agree (`SUMMARY cases=448 all_agree=True`).
The largest case has 12,710,735 rulers (n = 8, V = 7/4, non-strict).

### 2. ρ_n determined from scratch (`find_rho.py`, output `out/find_rho_13_27.out`)

For n = 13..27, `find_rho.py` takes as candidates every fraction b/k² with k ≤ n, between 1 and the profile of the greedy ruler. It then bisects, using only strict runs of `profile2`: `NONE` raises the lower end; `FOUND` lowers the upper end to the profile of the ruler found. It ends with a non-strict witness, whose profile is recomputed with fractions. It finds

| n | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 |
|---|---|---|---|---|---|---|---|---|
| ρ_n | 145/144 | 65/64 | 51/49 | 53/50 | 52/49 | 119/108 | 10/9 | 451/400 |

and, for n = 21..27, exactly the published values 147/128, 147/128, 94/81, 341/288, 695/576, 206/169 and 149/121.

The pure-Python branch and bound `brute1191.py rho n`, which shares no code with the C program, gives ρ_n = 1 for n ≤ 12 and 145/144, 65/64, 51/49 and 53/50 for n = 13..16 (output `out/brute_rho.out`).

### 3. Strict `NONE` and non-strict `FOUND` at ρ_n (`check_values.py`, outputs `out/check_values_*.out`)

For each n, strict at ρ_n must give `NONE` and non-strict at ρ_n must give `FOUND`. The ruler is then checked in Python from the definition: n + 1 marks, starting at 0, increasing, all pairwise differences distinct, b_k/k² ≤ ρ_n for every k as a `Fraction`, and max b_k/k² = ρ_n.

* n = 1..27 (`out/check_values_1_27.out`): 27/27 PASS, using ρ_n = 1 for n ≤ 12, the values of section 2 for n = 13..20, and the published values for n = 21..27.
* n = 28..32 (`out/check_values_28_32.out`, the outputs of each part are in `out/logs_28_32/`): 5/5 PASS for 61/49, 495/392, 185/144, 1013/784 and 885/676.
* n = 33, 34 (`out/check_values_33_34.out`, parts in `out/logs_33_34/`): 2/2 PASS for 1112/841 and 1201/900 (Stolzberg).

The witnesses found (non-strict, first in lexicographic order within the part that found them) are in the `CHECK` lines.

## Timings, strict at ρ_n, rule 1 only, 8 parts at depth 8

Server shared with other jobs (load 10 to 13 on 32 threads), `nice -n 19`, gcc -O3 -march=native. "CPU s" is the sum of the search times of the 8 parts.

| n | ρ_n | nodes (this program) | reference nodes | wall s | CPU s | slowest part s | Mnodes/s per process |
|---|---|---|---|---|---|---|---|
| 28 | 61/49 | 85,415,930 | 85,415,930 | 1.2 | 9.0 | 1.2 | 9.5 |
| 29 | 495/392 | 341,376,155 | 341,376,155 | 4.9 | 38.5 | 4.9 | 8.9 |
| 30 | 185/144 | 1,478,610,157 | 1,478,610,157 | 23.0 | 180.7 | 23.0 | 8.2 |
| 31 | 1013/784 | 2,390,773,375 | 2,390,773,375 | 38.7 | 298.0 | 38.7 | 8.0 |
| 32 | 885/676 | 7,506,935,350 | 7,506,935,350 | 127.3 | 999.3 | 127.3 | 7.5 |
| 33 | 1112/841 | 19,082,533,372 | — | 335.3 | 2,660.0 | 335.3 | 7.2 |
| 34 | 1201/900 | 49,671,234,462 | — | 904.7 | 7,157.1 | 904.7 | 6.9 |

The node counts are identical to the reference ones, so both programs build the same tree (rule 1 only) and count the same thing: accepted placements at depths 1..n. The 8 parts are balanced to within 1 % (slowest part ≈ CPU/8). The non-strict run at ρ_n took about as long as the strict one: the witness was found late, and the other parts had to finish their share.

### Estimating n = 35 (`sample.py`, output `out/samples.out`)

Running parts 7, 71, 135, …, 455 of P = 512 at prefix depth 10 (8 parts, about 1/64 of the work) and multiplying by 64 gives these predictions, checked against full runs: n = 32, 7.56·10⁹ nodes against an exact 7.507·10⁹ (+0.7 %); n = 33, 1.905·10¹⁰ against 1.908·10¹⁰ (−0.2 %); n = 34, 4.958·10¹⁰ against 4.967·10¹⁰ (−0.2 %). The CPU-time predictions were also right within 2 %. The same sample gives:

| question | estimated nodes | estimated CPU s | wall on 8 processes | wall on 28 |
|---|---|---|---|---|
| n = 33, strict 1112/841 (measured: 335 s on 8) | 1.9·10¹⁰ | 2,700 | 6 min | 2 min |
| n = 34, strict 1201/900 (measured: 905 s on 8) | 5.0·10¹⁰ | 7,200 | 15 min | 4 min |
| n = 35, strict 1201/900 | 5.0·10¹⁰ (same tree as n = 34: no node reaches depth 34) | 7,200 | 15 min | 4 min |
| n = 35, strict 1290/961 | 8.1·10¹⁰ | 11,900 | 25 min | 7 min |
| n = 35, strict 27/20 | 1.4·10¹¹ | 22,000 | 46 min | 13 min |
| n = 35, strict 34/25 | 2.8·10¹¹ | 44,000 | 1.5 h | 26 min |

These are costs of a full `NONE` tree at that V. In the 8 sampled parts nothing was found, but that does not decide the question. The tree roughly doubles for every +0.01 in V near 1.34–1.36. The rate is about 6.5–7·10⁶ nodes/s per process on this server. The server has 32 physical cores without SMT, and the search uses a few kB per process, so it should scale almost linearly up to 28 processes.
