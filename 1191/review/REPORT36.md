# Referee report: Erdős problem 1191, claim ρ_36 = 722/529

Written by an AI referee, Claude (Anthropic). No human has reviewed it.

This report is separate from `REPORT.md`, which covers ρ_35 and has not been changed. The claim under review is in `../claims36.md`. Following the independence rules, I read only that file and my own folders. I used the published values only as controls.

## 1. Result for n = 36

### 1.1 Summary

Part (a) holds: the witness is a Golomb ruler with 37 marks, and its maximum of b_k/k² is exactly 722/529, attained only at k = 23.

Part (b) holds as far as exhaustive search can show. The main program explored the strict problem in full: no Golomb ruler with 37 marks has max_k b_k/k² < 722/529. That took 429,707,582,727 nodes in 2048 parts, 18,874 CPU-seconds, and about 45 minutes of wall time on 7 processes. A full non-strict enumeration at ≤ 722/529 visited 431,651,759,112 nodes and found exactly one ruler, the witness, so the witness is the unique optimum. The second program ran a systematic sample of the strict search: every 16th part, 128 of the 2048. In every sampled part its node count at every depth equals the main program's, 26,953,537,996 nodes below the split in total, and it found 0 solutions.

### 1.2 Part (a)

Script: `code36/check_ruler.py`. It uses exact `fractions.Fraction` arithmetic straight from the definition. Output (`logs36/part_a.out`):

```
marks 37 differences 666 distinct 666
max ratio 722/529 1.3648393194706994 attained at k = [23]
PART_A PASS
```

Negative control: changing b_23 from 722 to 723 makes the script report `FAIL max ratio differs from claim`.

### 1.3 Reformulation

The reduction is the one proved in `REPORT.md` §2. With V = N/D:

- b/k² < V ⇔ b ≤ ⌈Nk²/D⌉ − 1
- b/k² ≤ V ⇔ b ≤ ⌊Nk²/D⌋

For V = 722/529 the strict bounds are:

```
U = 1 5 12 21 34 49 66 87 110 136 165 196 230 267 307 349 394 442 492 545 601 660 721 786 853 922 994 1070 1147 1228 1311 1397 1486 1577 1671 1768
```

Since 529 = 23² and gcd(722, 529) = 1 (722 = 2·19²), 722k²/529 is an integer only when 23 | k, which happens only at k = 23 for k ≤ 36. So the strict and non-strict bounds differ only at k = 23, where they are 721 and 722. U_36 = 1768 needs 28 words of 64 bits, well inside the 48 available.

### 1.4 Programs used, and the one change

I used the same two programs as in `REPORT.md` §3–4, copied to `code36/`. The proofs in `REPORT.md` apply to them unchanged.

The only change is a new way to split the work into parts, chosen by an optional last argument. In the original split, the j-th node at the split depth gets id j in depth-first order. In the new split, each prefix gets a key computed from its marks:

h(b_1, …, b_d) = ((…(b_1)·1000003 + b_2)·1000003 + …) + b_d, computed mod 2^64.

Part p explores exactly the subtrees whose key satisfies h ≡ p (mod P). Both programs compute h the same way.

**Proof that this is a partition.** Every node at depth d has exactly one key, so its subtree belongs to exactly one part. Every part builds the same tree above depth d. So the parts are disjoint and together cover the whole tree, whatever the hash values are; hash collisions only affect how evenly the work is spread.

Because the part a prefix lands in depends only on the prefix, both programs assign each subtree to the same part. So their node counts below the split depth can be compared part by part. That was not possible with the depth-first ids, because the main program does not count leaf-skipped nodes as prefixes.

The diff against `code/` is three short additions per program: the key function, one argument and one output field. With the extra argument absent, both programs behave exactly as before.

### 1.5 Validation of the changed binaries (`logs36/validation/`)

| Check | Result |
|---|---|
| Default mode unchanged: brute-force counts against the Python brute force, n ≤ 9, 12 values of V, strict and non-strict, with and without the leaf skip | 216/216 PASS |
| Default mode unchanged: published ρ_21..ρ_30, NONE strictly below and FOUND at ρ_n | 20/20 PASS |
| Key split, n = 28 strict, 16 parts at depth 8: total nodes equal the unsplit count (85,415,930); prefixes partitioned | PASS |
| Key split, n = 29 non-strict, 16 parts: 341,376,157 nodes as unsplit; the single ruler found | PASS |
| Part by part, main against second program, n = 28 strict: identical depth profiles in every part | 16/16 MATCH |
| Part by part, main against second program, n = 29 non-strict | 16/16 MATCH |
| Mutant M7: main program hashes only b_1..b_{d−1} | 0/16 parts match the second program, so the comparison catches it |

M7 shows why the part-by-part comparison matters. M7 still partitions the tree, so its totals come out right and the aggregate checks pass; only the comparison with the second program exposes it.

### 1.6 The n = 36 runs

| Run | Program | Parts | Nodes (unique) | Solutions | CPU s | Wall |
|---|---|---|---|---|---|---|
| strict 722/529, stop at first | main | 2048 (key split, depth 10, 7,394,527 prefixes) | 429,707,582,727 | **0** | 18,874 | ≈ 45 min on 7 processes |
| non-strict 722/529, all solutions | main | 2048 (same split) | 431,651,759,112 | **1**: the witness | 18,648 | ≈ 44 min on 7 processes |
| strict 722/529, systematic sample | second | 128 of the 2048 parts (p ≡ 0 mod 16) | 26,953,537,996 below the split (6.27 % of the strict tree) | **0** | 12,051 | ≈ 30 min on 7 processes |

In the strict run, all 2048 parts finished and every part reported the same prefix total; the parts' shares add up to 7,394,527. Its depth profile, nodes at depths 1..36, is:

```
1 3 15 89 656 4844 32299 220825 1347428 7404037 37268184 162273236 607221691 1967816469 5653560421 13429252944 26655543885 45458433741 63658117071 73284052095 70284184584 57099660299 37239269086 20355020640 9219549934 3332866541 966440552 234516030 45347492 7175651 901089 92582 7751 534 28 0
```

Twenty-eight prefixes of length 36 (b_0..b_35) satisfy the strict bounds, but none extends to b_36 ≤ 1768.

**Non-strict run.** All 2048 parts finished and are consistent with each other. Its depth profile is:

```
1 3 15 89 656 4844 32299 220825 1347428 7404037 37268184 162273236 607221691 1967816469 5653560421 13429252944 26655543885 45458433741 63658117071 73284052095 70284184584 57099660299 38460294572 20826410116 9395476084 3389451464 981530231 237934698 45979849 7272230 912798 93835 7847 540 30 1
```

It is identical to the strict profile for depths 1–22, as it must be, because the bounds differ only at k = 23. The extra nodes at depths 23 to 36 are the branches with b_23 = 722. They add up to 1,944,176,385, exactly the difference between the two totals.

The only solution is:

```
0 1 3 7 17 22 40 66 74 94 130 162 173 215 265 277 312 325 363 444 499 544 613 722 751 797 879 957 1037 1142 1183 1253 1369 1458 1534 1652 1764
```

This is the witness. It is a Golomb ruler with maximum ratio 722/529, attained only at k = 23 (re-verified with exact fractions by `aggregate.py`). So no other ruler reaches ≤ 722/529, and none falls strictly below it.

**Second program, part by part** (`logs36/runs/cmp_n36_sample.out`). For each of the 128 sampled parts (p = 0, 16, 32, …, 2032), I compared the second program's per-depth node counts with the main program's strict run for the same part, at every depth. The result:

```
COMPARED 128 MATCHED 128 main_nodes_below_split 26953537996 simple_nodes_below_split 26953537996
ALL_COMPARED_PARTS_MATCH True
```

The keys come from a hash of the prefix, so a systematic sample of part numbers amounts to a pseudo-random sample of the prefixes at depth 10.

### 1.7 Limitations

- Nobody has checked a formal certificate.
- The second program covered only a 1/16 systematic sample of the n = 36 strict tree, not the whole tree as it did for n = 35. A full run would take about 190,000 CPU-seconds at its measured rate. The other 15/16 of the tree rests on the main program alone, supported by its validation and by the exact match on the sample.
- The changed programs were checked only on small cases and against the previous version: the controls above, plus the controls in `REPORT.md`, which used the same code without the key split.
- I relied on the definition as written in `claims36.md` and did not read the original problem page.
- I checked nothing about the published lower bound 1134/841 beyond its consistency with the result: 1134/841 ≈ 1.34839 < 722/529 ≈ 1.36484.

### 1.8 Files

- `code36/check_ruler.py`: part (a).
- `code36/gsearch.c`: main program with the key split; `-DMUT=7` builds mutant M7.
- `code36/simple.c`: second program with the key split.
- `code36/build36.sh`: builds the binaries.
- `code36/bigrun36.sh`, `code36/simplerun36.sh`, `code36/run36.sh`: runners.
- `code36/validate36.sh`: the validation in §1.5.
- `code36/compare36.py`: part-by-part comparison of the two programs.
- The unchanged helper scripts `code/controls.py`, `code/brute.py` and `code/aggregate.py` were used from `code/`.
- `logs36/part_a.out`: part (a) output.
- `logs36/validation/`: validation logs.
- `logs36/runs/`: run summaries, the comparison output and tarballs of every per-part output.

OVERALL: NO REFUTATION FOUND
