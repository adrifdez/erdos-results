# Erdős problem 627: 23 ≤ N(3,7) ≤ 29 and f(27) = 5/2

## Statement

f(n) is the maximum of χ(G)/ω(G) over all graphs G on n vertices. The problem asks whether f(n)/(n/(log₂ n)²) has a limit. This folder is about one exact value, which says nothing about the limit.

N(w,k) is the least number of vertices of a graph with ω ≤ w and χ ≥ k; so N(3,7) is the least order of a K₄-free graph with χ ≥ 7. In vertex Folkman notation it is F_v(2,2,2,2,2,2; 4).

## What was known

- f(n) = 2 for 11 ≤ n ≤ 21 and f(n) = 5/2 for 22 ≤ n ≤ 26, with f(27) ∈ {5/2, 8/3} left open: [Zenodo 25513176](https://doi.org/10.5281/zenodo.25513176), submitted to Erdős Problem a Day as [6vmrx8](https://erdosproblemaday.com/submission/6vmrx8). The site's review (PARTIAL) re-derived the reductions but did not rerun the computations.
- That record also reports computer proofs of N(3,7) ≥ 22 and N(4,8) ≥ 18, which the site's review did not rerun.
- In the literature: Nenov proved F_v(2_r; r−2) ≥ r + 9, which gives N(3,7) ≥ 15, and wrote that these numbers are unknown for 5 ≤ r ≤ 7 ([arXiv:0903.3151](https://arxiv.org/abs/0903.3151), Theorem 1.6). Lathrop and Radziszowski showed F_v(2,2,2,2,2; 4) = 16 ([paper](https://www.cs.rit.edu/~spr/PUBL/paper63.pdf)); with R(4,4) = 18 this gives N(3,7) ≥ 20.
- No upper bound is stated anywhere we looked. R(4,6) ≥ 36 ([Exoo, 2012](https://doi.org/10.37236/2102)) gives N(3,7) ≤ 31: a K₄-free graph on 35 vertices with no independent 6-set, minus 4 vertices, has 31 vertices and χ ≥ ⌈31/5⌉ = 7.

On 28 December 2026 we found no statement of N(3,7) ≥ 23, of N(3,7) ≤ 29, or of the value of f(27), in arXiv, DataCite and Zenodo, GitHub, the Folkman number literature above, or on Erdős Problem a Day.

## Result

**Theorem (by exhaustive computer search).** Every K₄-free graph on 22 vertices is 6-colourable. So N(3,7) ≥ 23 (a smaller example plus isolated vertices would give one on 22).

**Upper bound.** The circulant C₂₉(2, 4, 5, 8, 9, 10), one of those the second program's controls start from, is K₄-free with χ = 7, so N(3,7) ≤ 29. Its 7-colouring and a DRAT proof that it is not 6-colourable are in `data/c29/`.

So 23 ≤ N(3,7) ≤ 29.

**Corollary.** f(27) = 5/2.

*Proof of the corollary.* A triangle-free 5-chromatic graph on 22 vertices plus 5 isolated vertices gives f(27) ≥ 5/2. Let G have 27 vertices and χ/ω > 5/2. Removing an independent set lowers χ by at most 1 and does not raise ω.

- ω = 1: χ = 1.
- ω = 2, χ ≥ 6: R(3,6) = 18 ≤ 27, so remove an independent 6-set. This leaves 21 vertices, triangle-free, with χ ≥ 5, against N(2,5) = 22.
- ω = 3, χ ≥ 8: R(4,5) = 25 ≤ 27, so remove an independent 5-set. This leaves 22 vertices, K₄-free, with χ ≥ 7, against the theorem.
- ω = 4, χ ≥ 11: remove an independent 4-set (R(4,5) = 25 ≤ 27), then two independent 3-sets (R(3,5) = 14). This leaves 17 vertices, K₅-free, with χ ≥ 8, against N(4,8) ≥ 18.
- ω = 5, χ ≥ 13: remove four independent 3-sets (R(3,6) = 18). This leaves 15 vertices with ω ≤ 5 and χ ≥ 9. Take a 9-critical subgraph F. If its complement were connected, F would have at least 2·9 − 1 = 17 vertices (Gallai). So F is the join of the k ≥ 2 subgraphs spanned by the components of its complement. Each part is χ_i-critical with connected complement, so n_i ≥ 2χ_i − 1, and Σχ_i = 9, Σω_i ≤ 5. Then 15 ≥ Σn_i ≥ 18 − k gives k ≥ 3. A part with ω_i = 1 is a single vertex, so k = 5 would make F = K₅. For k = 3 or 4 the clique numbers, in decreasing order, are at most (3,1,1), (2,2,1) or (2,1,1,1). In the first case one part has ω ≤ 3 and χ = 7, so at least N(3,6) = 16 vertices. In the second, two triangle-free parts have χ summing to 8, so one has χ ≥ 5, or both have χ = 4, which takes at least 22 vertices. In the third, a triangle-free part has χ = 6, so at least N(2,5) = 22 vertices. Each exceeds 15.
- ω ≥ 6: adding isolated vertices changes neither χ nor ω, so by the cases above no graph on at most 27 vertices with ω ≤ 5 has χ/ω > 5/2. Take a graph on at most 27 vertices with χ/ω > 5/2 and as few vertices as possible; it has ω ≥ 6. It is vertex-critical, since deleting a vertex never raises ω. Its complement is connected: a join A + B has χ = χ(A) + χ(B) and ω = ω(A) + ω(B), so A or B would be a smaller example. By Gallai's theorem in its vertex-critical form (Nenov, arXiv:0903.3151, Theorem 2.1 and the remark after it), it has at least 2χ − 1 ≥ 5ω ≥ 30 vertices, a contradiction.

External facts used, with sources:

- N(2,4) = 11 (Chvátal, 1974), N(2,5) = 22 (Jensen and Royle, J. Graph Theory 19 (1995) 107–116), N(3,6) = 16 (Lathrop and Radziszowski, above).
- R(3,5) = 14, R(3,6) = 18, R(4,4) = 18, R(4,5) = 25 (Radziszowski, "Small Ramsey Numbers", Electron. J. Combin., Dynamic Survey DS1).
- Gallai, "Kritische Graphen II", Publ. Math. Inst. Hungar. Acad. Sci. 8 (1963) 373–395; the vertex-critical form as in Nenov, arXiv:0903.3151, Theorem 2.1.
- N(4,8) ≥ 18 from the Zenodo record above. Our referee recomputed it with its own code: the K₅-free graphs with α ≤ 3 and χ ≥ 5, 6, 7 and 8 on 8, 11, 14 and 17 vertices number 26, 132, 83 and 0, as published, and the cases with α ≥ 4 give none. The record's N(4,9) ≥ 22 is not needed for this argument.

## Reduction

Suppose G is K₄-free on 22 vertices with χ(G) ≥ 7. Adding edges keeps χ ≥ 7, so G can be taken maximal K₄-free: every added edge creates a K₄. Then two non-adjacent vertices have two adjacent common neighbours, and an independent set contains at most one of them. So for any independent set I, G − I has property (+): any two non-adjacent vertices have a common neighbour. Also χ(G − I) ≥ 6.

- **α(G) ≥ 6.** G − I₆ has 16 vertices and χ ≥ 6. The K₄-free graphs on 16 vertices with χ ≥ 6 are exactly the two Ramsey graphs for (4,4;16) (Lathrop and Radziszowski; both programs and the referee find the same). Neither extends by an independent 6-set to a graph with χ ≥ 7. α(G) ≥ 7 is impossible, since G − I₇ would have 15 vertices and χ ≥ 6.
- **α(G) = 5.** G − I₅ has 17 vertices, χ ≥ 6, α ≤ 5 and (+). It is a spanning subgraph of a maximal K₄-free graph on 17 vertices with χ ≥ 6, reached by removing edges one at a time while keeping χ ≥ 6, α ≤ 5 and (+). Those maximal graphs have α = 3 (the Paley graph), 4 (through 13 vertices) or 5 (through 12 vertices).
- **α(G) = 4.** R(4,4) = 18 ≤ 22, so α(G) ≥ 4. K = G − I₄ has 18 vertices, χ ≥ 6, α ≤ 4 and (+). It is a spanning subgraph of a maximal K₄-free graph M on 18 vertices with χ ≥ 6, and α(M) = 4 because 18 = R(4,4). K is reached from M by removing edges one at a time, every graph in between keeping χ ≥ 6, α ≤ 4 and (+). For an independent 4-set of M, H = M − I₄ has 14 vertices, χ ≥ 5 and (+). If α(H) = 3, H is one of the 130,046 Ramsey graphs for (4,4;14) with (+). If α(H) = 4, J = H − I₄ is a K₄-free graph on 10 vertices with χ ≥ 4 and α ≤ 4.

So the search is: all J on 10 vertices, then H, then M on 18 vertices; then all K below M; then every way of adding an independent 4-set to K that keeps the graph K₄-free with α = 4, looking for χ ≥ 7. The same for the two smaller branches.

## Two programs

Both were run to the end. According to its notes, the second was written by a separate agent that saw only `second/SPEC.md` (the reduction and the published 21-vertex counts), not the first program.

- **First program** (`first/`). `extend.cpp` (in the 18-vertex run, `extend_main18.cpp`; see `first/README.md`) adds an independent 4-set to a graph and keeps the result only if that set has the largest (degree sum, then sum of squared degrees) among the independent 4-sets of the new graph, ties accepted; in `deepen` mode it adds a second 4-set on the fly and keeps only maximal K₄-free graphs. It applies this rule to H and to M. `shrink.cpp` removes edges, and `finish.cpp` adds the last 4-set and tests χ ≥ 7. Driver: `first/main18_run.sh` (2,777 slices of the 694,057 graphs J) and `first/last_step.sh`; `first/small_branches.sh` does α ≥ 5.
- **Second program** (`second/`). `two_layer_search` builds H and M from J with a different representation (families of subsets of J as bit sets) and a different preference key (degree sum, squared degrees, then triangles); `extend_by_independent_set` handles the Ramsey part and the last step; `remove_one_edge` with `closure.sh` builds the K. Driver: `second/run.sh` (7,056 slices) and `second/finish.sh`; `second/branches.sh` does α ≥ 5.

| Step | First program | Second program | Same set, up to isomorphism |
|---|---|---|---|
| J: K₄-free, 10 vertices, χ ≥ 4, α ≤ 4 | 694,057 | 694,057 | yes |
| M: maximal, 18 vertices, χ ≥ 6, α = 4 | 19,029 | 19,029 | yes |
| K: edge-removal closure, 18 vertices | 2,741,335 | 2,741,335 | yes |
| G: 22 vertices, α = 4, χ ≥ 7 | 0 (read all 2,741,335 K) | 0 (read all 2,741,335 K) | |
| α = 5: maximal on 17 vertices / closure / G | 91 / 1,300 / 0 | 91 / 1,300 / 0 | yes / yes / |
| α ≥ 6: graphs on 16 vertices / G | 2 / 0 | 2 / 0 | yes / |

The comparisons are in `logs/compare.txt`. The published `maximal18` and `closure18` are, as sorted lines, the files of both programs; `bases10` is the first program's list in its run order (sha256 c85ff983563db4630110c5eac89de5ba516e8da13775c047bd34ec07fcdc9dcd), which `split -l 250` cuts into its slices.

`compare/compare.sh` relabels both lists with nauty and compares them as sets. It reports DIFFERENT for a cut list, EQUAL for a relabelled one, and EQUAL for two empty files, which is why the rows that end in 0 are compared through the read counts of the last step (`logs/first_last_step.log`, `logs/first_small_branches.txt`, `logs/second_run.log`, `logs/second_branches.log`).

## Checks

- **Published case n = 21.** The same pipeline one size smaller reproduces the counts of the Zenodo record: 28,373,583 graphs H on 13 vertices, 87 maximal graphs on 17 vertices, and 1,292 graphs in their closure. The second program checks them in `second/validate21.sh`, and also finds no graph on 21 vertices with χ ≥ 7. For the first program, the run kept its files but no log; `logs/first_n21.txt` gives the line counts of those files, taken afterwards.
- **Referee.** A separate agent proved the reduction and the corollary, regenerated the Ramsey lists for (4,4;n), n = 10..18, and the 694,057 graphs J with its own code (identical), and ran 19 small analogues of J → H → M and 10 of M → K → G against nauty-geng, all identical. In a recapture test (a check, not a proof), a random walk over maximal K₄-free graphs with χ ≥ 6 and α = 4, which moves by deleting the edges at one random vertex or up to 8 random edges and then adding edges in random order while the graph stays K₄-free, starting from the list reached exactly the 19,029 graphs M. Every valid single-edge removal from a graph K stays in the list of K. It was not told the outcome, but saw the first program's final count while auditing its files, after its proofs and tests were done. Its report predates the end of the second program's run; the items it left open were then covered by the audits below and by the comparison of the two programs. Defects 1, 2, 3 and 7 of its report were answered by auditing the finished runs, not by changing the scripts. Defects 4 and 5 are fixed in this README. Its report is in `review/REPORT.md`, with the claims it was given in `review/claims.md` (their paths are those of our working folders), and its programs are in `review/src/`.
- **Second referee.** Another agent, after the runs, rechecked the numbers against the data with its own code (every M and K for its properties, K closed under the removal of one edge, the 17- and 16-vertex lists, the closure of 1,300), the proof, the literature and these instructions. It found no mathematical error and no false number; this README carries its corrections. It also found the circulant on 29 vertices. Its report and its programs are in `review/round2/`.
- **Audits of the finished runs** (`audit/`). The drivers of the first program did not check their own output, so `audit/first.sh` checks it on disk: the bases match their hash and the slices, every slice read all its bases and wrote what its log counts, every line is valid graph6, the joined list equals the slice outputs, and the last step read the whole closure. `audit/second.sh` checks the second program's run in the same way, except that a slice's output after nauty can only be bounded by what it emitted (the exact counts are checked by `run.sh` while it runs). 14 and 10 checks, no failure; planted damage in a copy (a lost line, a missing slice, a replaced graph, a duplicated base, an emptied output) is caught. The audits read the run folders, which are not published; their outputs are in `logs/`.
- **Positive controls.** Random maximal 22-vertex graphs with χ = 6 are recovered from G − I₄, G − I₅ and G − I₆ with target χ = 6, and, with target χ = 7, the K₄-free circulants on 29 vertices with χ = 7 (second program). 60 planted 22-vertex graphs are recovered by the first program's last step (referee).
- **The circulant.** `data/c29/circulant29.py` builds C₂₉(2, 4, 5, 8, 9, 10), checks that it is 12-regular and K₄-free, and writes two CNF files: 6 and 7 colours, with the colours of the triangle {0, 2, 4} fixed (every proper colouring gives a triangle three colours). CaDiCaL finds the 6-colour file unsatisfiable, and drat-trim verifies its proof (`s VERIFIED`); the 7-colour file gives the colouring in `c29_colouring.txt`, which `check_colouring.py` checks. Its graph6 line is the referee's.

## Data

`data/` holds, xz-compressed graph6: the 694,057 graphs J (`bases10`), the 19,029 graphs M (`maximal18`), the 2,741,335 graphs K (`closure18`), the 88 maximal graphs on 17 vertices with α ≤ 4 (87 with α = 4 and the Paley graph), the 91 with α ≤ 5 (`maximal17_*`) and their closure of 1,300 graphs (`closure17_alpha5`), and the two graphs on 16 vertices. `data/c29/` holds the circulant on 29 vertices with its colouring, its CNF files and the DRAT proof. Ramsey graphs for (4,4;n) come from Brendan McKay's [Ramsey data](https://users.cecs.anu.edu.au/~bdm/data/ramsey.html); the referee regenerated them.

## How to check

The scripts need g++ (C++20), Python 3, xz, GNU coreutils and nauty. They call nauty's programs by their Debian names, `nauty-geng` and `nauty-labelg`; with a source build of nauty, put links with these names to `geng` and `labelg` on the PATH.

Quick checks, a few seconds each, from this folder:

```
xz -dk data/*.xz data/c29/*.xz
g++ -O3 -std=c++20 -o filter first/filter.cpp
nauty-geng -kq 10 | ./filter 5 3 > j10.g6
bash compare/compare.sh J data/bases10.g6 j10.g6
python3 compare/relabel.py < data/maximal18.g6 > m18_relabelled.g6
bash compare/compare.sh M data/maximal18.g6 m18_relabelled.g6
g++ -O3 -march=native -std=c++20 -pthread -o finish first/finish.cpp
./finish data/maximal16.g6 6 6 7 4
./finish data/closure17_alpha5.g6 5 5 7 4
```

The first comparison regenerates the 694,057 graphs J and prints EQUAL; the second shows that the comparison ignores vertex labels; the last two commands run the α ≥ 6 branch (the two graphs on 16 vertices are their own closure) and the α = 5 branch to their end and print `bases 2 … found 0` and `bases 1300 … found 0`. For the circulant, with CaDiCaL and drat-trim installed, from `data/c29`:

```
python3 circulant29.py
cadical -q c29_six.cnf proof.drat; drat-trim c29_six.cnf proof.drat
python3 check_colouring.py c29_colouring.txt
```

Full runs. Download `r44_11`, `r44_12`, `r44_13`, `r44_14` and `r44_16` from McKay's page and unpack them.

First program, about 8 hours on 28 cores. Make two sibling folders `main18` and `scratch627`. Copy `first/extend_main18.cpp` to `main18/extend.cpp` and `first/main18_run.sh` to `main18/`. Copy the other files of `first/` and the Ramsey lists to `scratch627`, compile each `.cpp` there with `g++ -O3 -march=native -std=c++20 -pthread`, and run `./plus < r44_13.g6 > r44_13_plus.g6` and `./plus < r44_14.g6 > r44_14_plus.g6`. Run `bash main18_run.sh` in `main18`, copy `main18/m18_all.g6` to `scratch627`, and run `bash last_step.sh 28` there. For `bash small_branches.sh 28`, also copy `data/maximal17_alpha_le4_with_paley.g6` to `scratch627/m17_with_paley.g6`; its last block, a control, needs two lists from the earlier 21-vertex run that are not included.

Second program, about 2 hours on 28 cores. Run `make -C second/src` and `mkdir -p second/data second/tmp`, put the five Ramsey lists in `second/data`, run `second/validate21.sh bases maximal closure` (it builds `second/lists` and checks the 21-vertex counts), then `second/run.sh` and `THREADS=28 second/finish.sh`.

## Limits

This is an exhaustive search, not a proof certificate that a small checker can verify. Confidence rests on two programs written separately that agree at every step, on the audits, and on the referees' independent tests. Both programs depend on nauty and on the Ramsey lists, and both use the same reduction.

Both programs were written by instances of the same AI model. The second was written from a description of the reduction that also gave the target counts for 21 vertices, and its preference rule is close to the first's. Code written separately checked the lists up to the 2,741,335 graphs K: J regenerated, every M and K checked for its properties, K closed under the removal of one edge. The last step over all K, which gives the 0, was run only by the two programs. The first program's last step was tested on planted graphs only with target χ = 6: the smallest K₄-free graph with χ = 7 that we know has 29 vertices, which would give a base of 25 vertices, too large for it. The corollary also uses N(4,8) ≥ 18, a computer-assisted result of the Zenodo record that the site's review did not rerun; our referee recomputed it.

The upper bound N(3,7) ≤ 29 does not depend on the search: it is checked by a DRAT proof and a colouring.

## Who did this

Claude (Anthropic), run through Claude Code, chose the question, wrote the first program and the scripts, ran them and wrote this text. A separate instance wrote the second program, another refereed the work while the programs ran, and a third, the second referee, rechecked the numbers, the proof and the instructions after the runs. The model version of the session and of each instance is listed in the submission to Erdős Problem a Day. No human has reviewed the mathematics.
