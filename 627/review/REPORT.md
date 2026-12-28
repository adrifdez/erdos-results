# Referee report, problem 627

28 December 2026. Written by an AI agent (Claude, Anthropic; the version is listed in the submission); no human has checked it.

I did not read the project's internal notes or its history. While I was working, the first program finished, and I saw its final count (0 graphs on 22 vertices) when I audited its files. The proofs, the code reading and the small-case tests were done before that.

My programs are in `src/`, written from the definitions. They ran on the compute machine. "Own" below means those programs.

## Verdicts

| Claim | Verdict |
|---|---|
| 1 | Confirmed, given the published facts listed below |
| 2 (a), (b), (c), (e) | Confirmed |
| 2 (d) | Confirmed; the wording is incomplete (defect 5) |
| 3 | Search confirmed. The description of the duplicate rule is wrong (defect 4) and the driver does not notice lost output (defects 1, 2). The finished run shows no loss |
| 4 | Code confirmed by reading and tests; the d) and e) branches confirmed. The full 18-vertex run was not finished (2,847 of 7,056 slices), so its output is **not verified** |
| 5 | Confirmed, for sets of graphs (multiplicities are ignored) |

## Claim 1

Let G have 27 vertices and χ/ω > 5/2. Removing I_s lowers χ by at most 1.

- ω = 1: impossible.
- ω = 2, χ ≥ 6: 27 ≥ R(3,6) = 18, so remove I_6. This leaves 21 vertices, triangle-free, χ ≥ 5, against N(2,5) = 22.
- ω = 3, χ ≥ 8: 27 ≥ R(4,5) = 25, so remove I_5. This leaves 22 vertices with χ ≥ 7, against the hypothesis.
- ω = 4, χ ≥ 11: remove I_4 (27 ≥ R(4,5)), then I_3 twice (23, 20 ≥ R(3,5) = 14). This leaves 17 vertices, K5-free, χ ≥ 8, against N(4,8) ≥ 18.
- ω = 5, χ ≥ 13: remove I_3 four times (27, 24, 21, 18 ≥ R(3,6)). This leaves 15 vertices with ω ≤ 5 and χ ≥ 9. By Gallai, a critical subgraph splits as a join of k parts with n_i ≥ 2χ_i − 1, so 15 ≥ 18 − k and k ≥ 3. The clique numbers then are at most (3,1,1), (2,2,1) or (2,1,1,1), and each needs more than 15 vertices because N(3,6) = 16, N(2,4) = 11 and N(2,5) = 22.
- ω ≥ 6: a smallest violator is vertex-critical with connected complement, so it has at least 2χ − 1 ≥ 5ω ≥ 30 vertices.

Lower bound: a triangle-free 5-chromatic graph on 22 vertices plus isolated vertices. N(3,7) ≥ 23 follows by padding smaller graphs.

**The record's section 8** uses N(4,9) ≥ 22 for ω = 4, which rests on its own larger computation. The route above needs only N(4,8) ≥ 18. I recomputed that one: the K5-free classes with α ≤ 3 on 8, 11, 14, 17 vertices have 26, 132, 83, 0 members, as published. The cases α ≥ 4 also give nothing.

**External facts needed:** N(2,5) = 22 (Jensen–Royle, Goedgebeur) with its 22-vertex example; N(2,4) = 11; R(3,5) = 14, R(3,6) = 18, R(4,5) = 25; Gallai's theorem. N(3,6) = 16 I recomputed (see 2(e)).

## Claim 2

- **(a)** Two non-adjacent vertices of a maximal G have two adjacent common neighbours, and an independent set contains at most one of them. So (+) survives. α ≥ 4 because R(4,4) = 18 ≤ 22. No gap.
- **(b)** All three properties are preserved when edges are added to K on the same vertices, so every graph between K and M has them. α(M) ≤ α(K) ≤ 4, and α(M) ≥ 4 because 18 = R(4,4): α(M) = 4 is forced.
- **(c)** 14 ≥ R(3,4) = 9, so α(H) is 3 or 4. χ(J) ≥ 4 always holds. J may be disconnected, may have α = 3 and need not satisfy (+); both base lists include all such J.
- **(d)** True. M on 17 vertices can have α = 3 (Paley), 4 (through 13 vertices) or 5 (through 12).
- **(e)** Own enumeration of all K4-free graphs on 12 vertices with χ ≥ 5 gives 41,364 (the published number). None extends by I_4 to 16 vertices with χ ≥ 6. So α = 3 is forced, and there are exactly two such graphs. (+) is not needed, and N(3,6) = 16 follows.

**Lists behind (c)–(e).** I regenerated all (4,4;n) graphs from one vertex: 103,706; 546,356; 1,449,166; 1,184,231; 130,816; 640; 2; 1; 0 for n = 10 to 18. The downloaded files for n = 11 to 17 are identical. My list of 694,057 graphs J is identical to both programs' lists.

## Claim 3

**Completeness argument, with the rule as coded.** Take a heaviest I_4, A, of M. If α(M − A) = 3, M comes from the Ramsey part. If α(M − A) = 4, take a heaviest I_4, B, of M − A; then J = M − A − B is in the list and both tests accept, ties included. So the union of the two parts misses nothing. The prune by `needed` is valid because every vertex of B has a neighbour in A when α(M) = 4.

**Tests**
- Small analogues: 19 parameter sets for J → H → M and 10 for M → K → G, against truth from nauty-geng plus own checks, up to 11 vertices. All identical at every step.
- Audit of the finished run: 2,777 slices, 694,057 bases. In every slice the logged counts equal the number of lines read and written. The slices joined equal the base list.
- Double count: own decomposition of the 19,024 graphs of the main part predicts 47,712 (graph, slice) pairs. Exactly those pairs occur.
- Recapture: the second program's Ramsey part, which has no rule on M, gives 995 graphs; all are in the list (5 through the first program's Ramsey part, 990 through J). A random walk over maximal K4-free graphs with χ ≥ 6 and α = 4, started from the list, reached all 19,029 graphs and no other. On 17 vertices the same walk gave the 91 known graphs and no other.
- Closure: the list of 2,741,335 graphs K contains the 19,029 M, and own code finds that every valid removal of one edge from any member stays in the list. So it is complete, given M.
- Last step: 60 of 60 planted 22-vertex graphs (α = 4, χ = 6) recovered. For 200 random K, `finish`, the second program and own code give the same 62 maximal graphs. For 16,000 random K, all maximal extensions with α = 4 (5,758 graphs), coloured directly by own code, have χ = 6.

**Not covered.** I did not repeat the last step on all 2,741,335 graphs K. A positive control of `finish` with the real target χ ≥ 7 (29 vertices) timed out.

## Claim 4

I found no error that loses graphs. The first layer, the preference rule (ties accepted), the maximal triangle-free sets, the obstacles and the edge removal are correct.

- Small analogues: the generic programs agree with the truth in all 10 J → H → M cases with χ(H) ≥ 3 and all 10 closure cases.
- `two_layer_search` on 21 real bases on 10 vertices: 9,485 graphs. For each base, the output is exactly the set predicted by own decomposition. All 9,485 are in the first program's final list.
- Branches (d) and (e): own code gives the same 3 maximal graphs with α = 5, the same closure of 1,300, and no extension to 22 vertices by I_5 or I_6 with χ ≥ 7. The two programs' files for 12, 16 and 17 vertices are identical.

The two programs share nauty, the Ramsey files, the same reduction and nearly the same preference rule. I cannot verify that the second was written without seeing the first.

## Claim 5

17 attempts: relabelled, one graph fewer, one replaced by a duplicate, one edge changed, cut files, malformed lines, other formats, missing file, disjoint lists. EQUAL appeared only for equal sets. Two empty files give EQUAL, so for the 22-vertex lists it proves nothing by itself.

## Defects, most serious first

1. **`main18/run.sh` accepts lost output. Could lose graphs silently: yes.** Planted in a copy, each ended with exit code 0 and a shorter list: output file deleted with its log present, output file truncated, slice file missing, slice cut, malformed line. It never compares "deep accepted" with the lines written, nor the bases with 694,057. The real run passes these checks (done by me). They should be in the script.
2. **The first program checks neither its writes nor its input. Could lose graphs silently: yes.** `extend` writing to a full disk ends with exit code 0. A short graph6 line is read past its end. `shrink` and `finish` have the same pattern. An empty `g22a4.g6` alone is therefore not evidence; the log line "bases 2741335 … found 0" is, and it matches the size of the list.
3. **`second/run.sh` does not recheck finished slices when it joins them. Could lose graphs silently: only if a file is damaged after its slice finished.** Deleting or truncating a file in `found/` gave exit code 0 and fewer graphs. A base replaced by a duplicate also passes, because only the length of the list is checked. Compare the emitted counts with the files at the end, and fix the hash of the base list.
4. **Claim 3 describes the rule wrongly. No loss.** The rule is applied to H and also to M (`finishDeep`, and `finish` in the Ramsey run). So the main part alone is not guaranteed to be the set the claim describes, although in this run it is. Only the merged lists may be compared: the Ramsey parts have 5 and 995 graphs.
5. **Claim 2(d) omits that α(M) = 4 goes through 13 vertices. No loss.** `small_branches.sh` takes those graphs from a file made earlier, `m17_with_paley.g6`, and does not regenerate it.
6. **`small_branches.sh` leaves out α ≥ 6 on 16 vertices and α ≥ 7 on 22 without saying so. No loss**, because N(3,5) = 11 and N(3,6) = 16.
7. **`nauty-geng | filter` in `main18/run.sh` runs without pipefail. Could lose bases silently: yes**, if geng is killed. The real list is complete.
8. **Hidden preconditions in `extend.cpp`. No loss with the parameters used.** The `needed` prune requires added = independence; the colour items require χ(J) ≥ chromatic − 1. Nothing checks this.

**Fixed-size tables cannot lose graphs silently.** The limits of 1,024 and 384 sets stop the run with an error (tested with a smaller limit: exit code 123). The limits of 128 pairs, 1,024 ties and 64 pair bits cannot be reached at these orders. Obstacles dropped by the second program are rechecked at the end.

## Still open

- The second program's 18-vertex run, its closure and its last step. Compare the merged M (19,029), the closure (2,741,335) and the read counts of the last step.
- Defects 1 to 3 should be fixed, or the checks repeated by hand, before the code is published.
