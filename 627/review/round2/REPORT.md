# Referee report, round 2: results/627

28 December 2026. Written by an AI agent (Claude, Anthropic; the version is listed in the submission); no human has checked it.

Published copy: the names of internal files and folders and the model version are replaced by descriptions; nothing else is changed. The items below were fixed in the README before publication.

I read `README.md`, then everything it points to: `first/`, `second/` (SPEC, NOTES, scripts, `src/`), `compare/`, `audit/`, `logs/`, `review/`, and the data. I did not read the project's internal notes. I looked at the working folder and the run folders on the compute machine only to find out whether evidence missing from the public folder exists, and to compare the published code with the code that ran.

My own code is in `tools/` here: `inspect.cpp` (graph6 parser, K₄ test, exact α, DSATUR colouring, property (+), maximality, one-edge removals), `paley.py`, `children.sh`, `small_closure.sh`. Short outputs are in `outputs/`. Everything heavy ran on the compute machine, on cores 0–7 at nice 10, each process under 10 minutes.

## Verdict

I found no mathematical error and no false number. The theorem and the corollary are supported by the data, and every number I could test reproduces. What must change before publishing is presentation: the full-run instructions fail as written, several claims have no published log, two steps of the corollary's proof are worded too loosely, the Limits section leaves out real limits, and the README states N(3,7) ≤ 31 while its own controls contain a K₄-free 7-chromatic graph on 29 vertices.

## What I checked

### Numbers against the data (independent code)

| Claim | Check | Result |
|---|---|---|
| 694,057 graphs J | `nauty-geng -k 10` (2,894,632 K₄-free graphs) filtered by my code for α ≤ 4, χ ≥ 4 | 694,057, the same set as `data/bases10` after nauty |
| 19,029 graphs M | properties of each graph | all distinct, K₄-free, maximal K₄-free, α = 4, χ = 6, (+) |
| 2,741,335 graphs K | properties of each graph | all distinct, K₄-free, α = 4, χ = 6, (+); exactly 19,029 of them are maximal, and they are the M |
| K is closed under removal of one edge | every edge of every K removed; kept if (+), α ≤ 4, χ ≥ 6 | 20,662,634 such removals (7,418,741 + 6,655,983 + 6,587,910); every one is in the list |
| 17 vertices, 88 and 91 graphs | properties, Paley test | 1 with α = 3, isomorphic to Paley(17) and to McKay's `r44_17`; 87 with α = 4; 3 more with α = 5 in the 91; all maximal with χ = 6; the 88 are inside the 91 |
| 16 vertices, 2 graphs | against McKay's `r44_16` | the same two graphs; each of the 120 one-edge removals is 5-colourable |
| closure 1,300 on 17 vertices | recomputed from `data/maximal17_alpha_le5` with my code | 91 → 457 → 1,009 → 1,274 → 1,300, the same layers as `logs/chain.log`, and the same set as the first program's file |
| α = 5 and α ≥ 6 give 0 | published `first/finish.cpp` on my two closures | `bases 1300 … found 0` (5 5 7), `bases 2 … found 0` (6 6 7 and 6 7 7) |
| Ramsey part read 130,046 | (+) among McKay's 130,816 (4,4;14) graphs | 130,046 |
| 28,373,583 H on 13 vertices | (+) among McKay's 1,184,231 (4,4;13) graphs | 1,127,534, and 27,246,049 + 1,127,534 = 28,373,583 |
| "Same set, up to isomorphism" | `compare/compare.sh` on the two programs' own run files | J, M, K, 17-vertex maximal, 17-vertex closure, 16-vertex closure: all EQUAL. The published `maximal18` and `closure18` are, as sorted lines, identical to both programs' files; `bases10` is the first program's list in its run order (sha256 `c85ff983563db4630110c5eac89de5ba516e8da13775c047bd34ec07fcdc9dcd`) |
| `compare.sh` behaviour | as the README says | same file EQUAL; relabelled copy EQUAL; 29 lines cut DIFFERENT, exit 1; two empty files EQUAL |
| Logs | `logs/*` against the table | J, M, K, 0 with "bases 2741335 … found 0", 91 / 1,300 / 0, 2 / 0, 14 and 10 audit checks: all match |
| 2,777 and 7,056 slices | `split -l 250`; 7,000 + 56 | correct |

### Code against the README

All files in `first/` are byte-identical to the files in the run folders; `first/extend_main18.cpp` is the run's `extend.cpp`, and its binary is newer than its source. All scripts and `src/` of `second/` are identical to the run folder; `SPEC.md` and `NOTES.md` differ from the working copies only in removed machine names. The descriptions of `extend`, `shrink`, `finish`, `two_layer_search`, `extend_by_independent_set`, `remove_one_edge` and `closure.sh` in the README match the code. `make -C second/src` builds cleanly in a fresh copy.

### Literature

- Nenov, arXiv:0903.3151, Theorem 1.6: "(a) F_v(2_r; r − 2) ≥ r + 9 … The numbers F_v(2_r; r − 2), 5 ≤ r ≤ 7, are unknown." Matches. The same paper (Theorem 2.1 and its remark) states Gallai's theorem for vertex-critical graphs, which the ω ≥ 6 case needs.
- Lathrop and Radziszowski, paper63.pdf: F_v(2,2,2,2,2;4) = 16, and "the sole witnesses … are the two Ramsey (4,4)-graphs on 16 vertices". Matches, and it is the source the α ≥ 6 bullet should cite.
- Exoo, "On the Ramsey number R(4,6)", Electron. J. Combin. 19 (2012) P66: R(4,6) ≥ 36. Matches. The ≤ 31 arithmetic is right.
- Zenodo 10.5281/zenodo.25513176 (API metadata and `paper.md`): f(n) = 2 for 11 ≤ n ≤ 21, 5/2 for 22 ≤ n ≤ 26, f(27) ∈ {5/2, 8/3} "the first open value", by-products N(3,7) ≥ 22, N(4,8) ≥ 18, N(4,9) ≥ 22, and the counts 14,359; 28,373,583; 87; 1,292; 26, 132, 83, 0. All match.
- Erdős Problem a Day, submission 6vmrx8: PARTIAL; the reviewer re-derived the reductions and the cases that rest on published theorems, did not rerun the computations, and calls n = 20–26 conditional on them. The README's sentence is fair.
- Problem statement: matches Formal Conjectures `ErdosProblems/627.lean`; no prize (teorth/erdosproblems data). Araujo–Filipe–Miyazaki, arXiv:2512.16062, is asymptotic only.
- Nenov, arXiv:0903.3812, gives upper bounds only for other parameters (Theorem 2.1 needs 2m − 1 < R(m − 3, 3) and r ≥ m − 1, impossible for r = 6). I found no upper bound on N(3,7) in the literature either.

### Proof of the corollary

Each case is correct: ω = 1 is trivial; ω = 2 (R(3,6) = 18, then N(2,5) = 22); ω = 3 (R(4,5) = 25, then the theorem); ω = 4 (R(5,4) = 25 gives the 4-set, R(5,3) = 14 the 3-sets, 27 − 4 − 3 − 3 = 17, χ ≥ 8, against N(4,8) ≥ 18); ω = 5 (four 3-sets, 15 vertices, χ ≥ 9; Gallai and the join argument); ω ≥ 6. The ω = 5 and ω ≥ 6 bullets need the wording fixes in items 3 and 6. The reduction for the theorem is correct, including (+), α(M) = 4, the path from M to K, and the α = 5 branch through α(M) ∈ {3, 4, 5}.

### Privacy and disclosure

No e-mail addresses, home paths or machine names appear in the folder; the compressed data hold only graph6 lines. The personal names are authors of cited work (McKay, Nenov, Lathrop, Radziszowski, Exoo, Gallai). Item 10 lists the internal references that remain. The README names the AI and says that no human reviewed the mathematics.

### Extra finding: a K₄-free 7-chromatic graph on 29 vertices

The second program's control generator `seven_chromatic_circulants` finds K₄-free circulants with χ ≥ 7 on 29 vertices (none on 22 to 28 or on 30). I checked the first one, C₂₉(2, 4, 5, 8, 9, 10): 12-regular, K₄-free, α = 5, χ = 7 by my DSATUR code; not 6-colourable also by CaDiCaL (UNSAT, colour of vertex 0 fixed; no DRAT check); deleting a vertex gives χ = 6. So N(3,7) ≤ 29. See item 4.

## Problems to fix, most serious first

### 1. The full-run instructions fail as written (reproducibility)

Text:

> The programs need g++, nauty (`labelg`, `geng`; on Debian the commands are `nauty-labelg` and `nauty-geng`) and a few hours on 28 cores for the 18-vertex layer. Quick checks:
>
> ```
> xz -dk data/*.xz
> bash compare/compare.sh "M" data/maximal18.g6 data/maximal18.g6
> ```
>
> The full runs: `first/main18_run.sh` (about 9 hours on 28 cores) followed by `first/last_step.sh 28`; `second/run.sh` followed by `THREADS=28 second/finish.sh` (about 3 hours). Each script names the files it expects.

What goes wrong:
- Every script calls `nauty-labelg` / `nauty-geng` by those names, so a source build of nauty (`labelg`, `geng`) fails everywhere. The sentence suggests the opposite.
- `first/main18_run.sh` compiles `extend.cpp` from the current folder (from the root it does not exist; in `first/` it is the later `extend.cpp`, not the one that ran) and needs `../scratch627/filter` and `../scratch627/r44_14_plus.g6`, which nothing here creates. `last_step.sh` needs `shrink_all.sh`, `shrink`, `finish` and `m18_all.g6` in its folder. `small_branches.sh` needs `r44_11.g6`, `r44_12.g6`, `r44_13_plus.g6`, `r44_16.g6`, `m17_with_paley.g6` (published as `data/maximal17_alpha_le4_with_paley.g6`), and for its control block `m17_ramsey_unique.g6` and `m17_all.g6`, which are not published.
- `second/run.sh` needs `second/bin` (`make`), `second/lists/base10_a4.g6` and `second/data/r44_14.g6`; `finish.sh` → `branches.sh` also needs `second/data/r44_12.g6`, `r44_16.g6`, `second/lists/maximal17_a4.g6` and `second/lists/paley17.g6`, made by `validate21.sh`. `closure.sh`, which `finish.sh` calls, fails when `second/tmp` does not exist: "mktemp: failed to create directory via template '…/second/tmp/closure.XXXXXX': No such file or directory" (tested in a fresh copy). Only `validate21.sh` and `branches.sh` create that folder, so `finish.sh` works only if `validate21.sh` ran first, and nothing in the README says to run it.
- Python 3, xz and GNU coreutils (`shuf --random-source`, `split -n r/`, `flock`) are needed but not listed, nor are the downloads of McKay's lists.
- The quick check compares a file with itself; it only shows that the tools run.
- Times: from file times the first main run took 8 h 15 min (04:03 to 12:19) and the second's `run.sh` 1 h 47 min, plus about 4 minutes for the 18-vertex part of `finish.sh`. "A few hours" and "about 3 hours" do not match.

Replacement (I ran each quick-check command in a fresh copy; outputs as stated):

> The scripts need g++ (C++20), Python 3, xz, GNU coreutils and nauty. They call nauty's programs by their Debian names, `nauty-geng` and `nauty-labelg`; with a source build of nauty, put links with these names to `geng` and `labelg` on the PATH.
>
> Quick checks, a few seconds each, from this folder:
>
> ```
> xz -dk data/*.xz
> g++ -O3 -std=c++20 -o filter first/filter.cpp
> nauty-geng -kq 10 | ./filter 5 3 > j10.g6
> bash compare/compare.sh J data/bases10.g6 j10.g6
> python3 compare/relabel.py < data/maximal18.g6 > m18_relabelled.g6
> bash compare/compare.sh M data/maximal18.g6 m18_relabelled.g6
> g++ -O3 -march=native -std=c++20 -pthread -o finish first/finish.cpp
> ./finish data/maximal16.g6 6 6 7 4
> ```
>
> The first comparison regenerates the 694,057 graphs J and prints EQUAL; the second shows that the comparison ignores vertex labels; the last command runs the α ≥ 6 branch to its end (the two graphs on 16 vertices are their own closure) and prints `bases 2 … found 0`.
>
> Full runs. Download `r44_11`, `r44_12`, `r44_13`, `r44_14` and `r44_16` from McKay's page and unpack them.
>
> First program, about 8 hours on 28 cores. Make two sibling folders `main18` and `scratch627`. Copy `first/extend_main18.cpp` to `main18/extend.cpp` and `first/main18_run.sh` to `main18/`. Copy the other files of `first/` and the Ramsey lists to `scratch627`, compile each `.cpp` there with `g++ -O3 -march=native -std=c++20 -pthread`, and run `./plus < r44_13.g6 > r44_13_plus.g6` and `./plus < r44_14.g6 > r44_14_plus.g6`. Run `bash main18_run.sh` in `main18`, copy `main18/m18_all.g6` to `scratch627`, and run `bash last_step.sh 28` there. For `bash small_branches.sh 28`, also copy `data/maximal17_alpha_le4_with_paley.g6` to `scratch627/m17_with_paley.g6`; its last block, a control, needs two lists from the earlier 21-vertex run that are not included.
>
> Second program, about 2 hours on 28 cores. Run `make -C second/src` and `mkdir -p second/data second/tmp`, put the five Ramsey lists in `second/data`, run `second/validate21.sh bases maximal closure` (it builds `second/lists` and checks the 21-vertex counts), then `second/run.sh` and `THREADS=28 second/finish.sh`.

Also in `first/README.md`, the text "`extend LIST ADDED INDEPENDENCE CHROMATIC MODE …` is described in the main README." is wrong: the main README describes the rule, not the arguments. Replace with: "`extend LIST ADDED INDEPENDENCE CHROMATIC MODE SCOPE EVERY THREADS` adds ADDED independent vertices to each graph of LIST and keeps the results with α ≤ INDEPENDENCE and χ ≥ CHROMATIC; MODE is `count`, `write` or `deepen` (in `deepen` a second set of ADDED vertices is added and the results must have χ ≥ CHROMATIC + 1 and be maximal K₄-free); SCOPE `all` asks for (+), `maximal` for maximal K₄-free graphs; EVERY = k reads every k-th graph of LIST." (This is my reading of `main()`, `finish()` and `addColouring()`; the authors should confirm it.)

### 2. Several claims have no published evidence

a) The column "Same set, up to isomorphism: yes" has no output in `logs/`, and `data/` holds one copy of each list, so a reader cannot see the comparison. Add `logs/compare.txt` with the output, which I reproduced:

```
J: first 694057 second 694057 only-first 0 only-second 0 EQUAL
M: first 19029 second 19029 only-first 0 only-second 0 EQUAL
K: first 2741335 second 2741335 only-first 0 only-second 0 EQUAL
M17: first 91 second 91 only-first 0 only-second 0 EQUAL
K17: first 1300 second 1300 only-first 0 only-second 0 EQUAL
M16: first 2 second 2 only-first 0 only-second 0 EQUAL
```

and add under the table: "The published `maximal18` and `closure18` are, as sorted lines, the files of both programs; `bases10` is the first program's list in its run order (sha256 c85ff983…dc9dcd), which `split -l 250` cuts into its slices."

b) "with both programs" in "Published case n = 21": nothing in the folder shows the first program's 21-vertex run. The run folder has it (27,246,049 graphs H with α = 4, plus the 1,127,534 (4,4;13) graphs with (+), giving 28,373,583; 14 + 74 maximal graphs, 87 distinct; closure 1,292). Publish those counts as `logs/first_n21.txt`, or change the text to "with the second program (`second/validate21.sh`) and, according to its run files, the first".

c) The first program's 91 / 1,300 / 0 and 2 / 0: `small_branches.sh` does not save `finish`'s read counts, and the README itself says an empty output proves nothing. Rerun `finish` on the two closures with stderr saved (seconds; I got `bases 1300 nodes 44509645 most choices 459 found 0` and `bases 2 nodes 6470 most choices 291 found 0`), publish the log, and add the 1,300-graph closure to `data/` (about 30 kB).

d) `logs/chain.log` is several logs joined without labels: the first program's closure and last step (lines 1–13), then the second program's `run.sh`, `finish.sh` and `branches.sh`. Split it, or add a line to the README saying which lines come from which program.

e) Text "which is why the last row is compared through the read counts instead." Replace with: "which is why the rows that end in 0 are compared through the read counts of the last step (`logs/…`)."

### 3. Corollary, ω ≥ 6: the argument needs the earlier cases

Text: "- ω ≥ 6: a smallest counterexample is vertex-critical with connected complement, so it has at least 2χ − 1 ≥ 5ω ≥ 30 vertices."

"Counterexample" is not defined. Deleting a vertex, or splitting a join, can drop ω below 6, so minimality among graphs with ω ≥ 6 gives vertex-criticality and a connected complement only together with the cases ω ≤ 5. Gallai's theorem is for edge-critical graphs; the vertex-critical form needs a reference. Replacement:

> - ω ≥ 6: adding isolated vertices changes neither χ nor ω, so by the cases above no graph on at most 27 vertices with ω ≤ 5 has χ/ω > 5/2. Take a graph on at most 27 vertices with χ/ω > 5/2 and as few vertices as possible; it has ω ≥ 6. It is vertex-critical, since deleting a vertex never raises ω. Its complement is connected: a join A + B has χ = χ(A) + χ(B) and ω = ω(A) + ω(B), so A or B would be a smaller example. By Gallai's theorem in its vertex-critical form (Nenov, arXiv:0903.3151, Theorem 2.1 and the remark after it), it has at least 2χ − 1 ≥ 5ω ≥ 30 vertices, a contradiction.

### 4. N(3,7) ≤ 31 is weaker than the folder's own controls

Texts: "No upper bound is stated anywhere we looked. R(4,6) ≥ 36 (Exoo, 2012) gives one: … So N(3,7) ≤ 31." and "So N(3,7) ≥ 23, and 23 ≤ N(3,7) ≤ 31." Under Positive controls the README itself mentions "7-chromatic circulants on 29 vertices", and those are K₄-free (see the extra finding above). A reader will see the inconsistency. Two options:

- keep the bound at 31 and change the control sentence to "K₄-free circulants on 29 vertices with χ = 7"; or better
- state the better bound. Replacement for the bullet: "No upper bound is stated anywhere we looked. R(4,6) ≥ 36 (Exoo, 2012) gives N(3,7) ≤ 31: a K₄-free graph on 35 vertices with no independent 6-set, minus 4 vertices, has 31 vertices and χ ≥ ⌈31/5⌉ = 7. The circulant C₂₉(2, 4, 5, 8, 9, 10), one of those the second program's controls start from, is K₄-free with χ = 7, so N(3,7) ≤ 29." and for the theorem: "So 23 ≤ N(3,7) ≤ 29." Before that, run the novelty search for this bound too, and give a 7-colouring and a DRAT proof that it is not 6-colourable in `data/`. I confirmed χ = 7 with two programs (my DSATUR code and CaDiCaL), but did not check a DRAT proof.

### 5. Limits leave out real limits

Text: "This is an exhaustive search, not a proof certificate that a small checker can verify. Confidence rests on two programs written separately that agree at every step, on the audits, and on the referee's independent tests. Both programs depend on nauty and on the Ramsey lists, and both use the same reduction."

Add after it:

> Both programs were written by instances of the same AI model. The second was written from a description of the reduction that also gave the target counts for 21 vertices, and its preference rule is close to the first's. Code written separately checked the lists up to the 2,741,335 graphs K: J regenerated, every M and K checked for its properties, K closed under the removal of one edge. The last step over all K, which gives the 0, was run only by the two programs. The first program's last step was tested on planted graphs only with target χ = 6: the smallest K₄-free graph with χ = 7 that we know has 29 vertices, which would give a base of 25 vertices, too large for it. The corollary also uses N(4,8) ≥ 18, a computer-assisted result of the Zenodo record that the site's review did not rerun; our referee recomputed it.

### 6. Corollary, ω = 5: the join step needs more words

Text: "A 9-critical subgraph has a disconnected complement (otherwise it needs 2·9 − 1 = 17 vertices, by Gallai), so it is a join of k ≥ 2 critical parts with n_i ≥ 2χ_i − 1. Then 15 ≥ 18 − k gives k ≥ 3, and the possible clique numbers of the parts, (3,1,1), (2,2,1) and (2,1,1,1), each need more than 15 vertices by N(3,6) = 16, N(2,4) = 11 and N(2,5) = 22."

The bound n_i ≥ 2χ_i − 1 holds because each part has a connected complement, which the text does not say. "The possible clique numbers" should be "at most", and k = 5 is not covered. Replacement:

> Take a 9-critical subgraph F. If its complement were connected, F would have at least 2·9 − 1 = 17 vertices (Gallai). So F is the join of the k ≥ 2 subgraphs spanned by the components of its complement. Each part is χ_i-critical with connected complement, so n_i ≥ 2χ_i − 1, and Σχ_i = 9, Σω_i ≤ 5. Then 15 ≥ Σn_i ≥ 18 − k gives k ≥ 3. A part with ω_i = 1 is a single vertex, so k = 5 would make F = K₅. For k = 3 or 4 the clique numbers, in decreasing order, are at most (3,1,1), (2,2,1) or (2,1,1,1). In the first case one part has ω ≤ 3 and χ = 7, so at least N(3,6) = 16 vertices. In the second, two triangle-free parts have χ summing to 8, so one has χ ≥ 5, or both have χ = 4, which takes at least 22 vertices. In the third, a triangle-free part has χ = 6, so at least N(2,5) = 22 vertices. Each exceeds 15.

In the ω = 4 bullet, also justify the first removal: "remove an independent 4-set (R(4,5) = 25 ≤ 27), then two independent 3-sets (R(3,5) = 14)".

### 7. The referee paragraph does not match the referee's report

Text: "- **Referee.** A separate agent, not told the outcome, proved the reduction …"

`review/REPORT.md` says the referee saw the first program's final count while auditing; it predates the end of the second program's run (Claim 4 "not verified"), and it asks for defects 1–3 to be fixed "before the code is published". The referee's own programs, which the report calls `src/`, are not published. A reader comparing the two will think something is hidden. Add to the bullet:

> It was not told the outcome, but saw the first program's final count while auditing its files, after its proofs and tests were done. Its report predates the end of the second program's run; the items it left open were then covered by the audits below and by the comparison of the two programs. Defects 1, 2, 3 and 7 of its report were answered by auditing the finished runs, not by changing the scripts. Defects 4 and 5 are fixed in this README. Its programs are in `review/src/`.

…and publish `review/referee/src/` from the working folder as `review/src/`. I grepped it: no comments, no home paths or machine names, only relative paths such as `../../scratch627/`. If the authors prefer not to publish it, say "its programs are not included".

### 8. Reduction, α ≥ 6, and the Ramsey part

Text: "- **α(G) ≥ 6.** G − I₆ has 16 vertices and χ ≥ 6. The K₄-free graphs on 16 vertices with χ ≥ 6 are exactly the two Ramsey graphs for (4,4;16)."

It does not say where the second sentence comes from, what follows from it, or why α ≥ 7 needs no separate search (`small_branches.sh` searches α = 6 only; referee defect 6). Replacement:

> - **α(G) ≥ 6.** G − I₆ has 16 vertices and χ ≥ 6. The K₄-free graphs on 16 vertices with χ ≥ 6 are exactly the two Ramsey graphs for (4,4;16) (Lathrop and Radziszowski; both programs and the referee find the same). Neither extends by an independent 6-set to a graph with χ ≥ 7. α(G) ≥ 7 is impossible, since G − I₇ would have 15 vertices and χ ≥ 6.

In the α = 4 bullet, text "If α(H) = 3, H is a Ramsey graph for (4,4;14)." Replace with "If α(H) = 3, H is one of the 130,046 Ramsey graphs for (4,4;14) with (+)", so that the number 130,046 in the logs is explained.

### 9. Notation, wording and citations

- Text: "N(3,7) is the least number of vertices of a graph with no K₄ and chromatic number at least 7." N(2,4), N(2,5), N(3,6) and N(4,8) are used without a definition. Replacement: "N(w,k) is the least number of vertices of a graph with ω ≤ w and χ ≥ k; so N(3,7) is the least order of a K₄-free graph with χ ≥ 7."
- Text: "That record also proves N(3,7) ≥ 22 and N(4,8) ≥ 18 by computer." Replacement: "That record also reports computer proofs of N(3,7) ≥ 22 and N(4,8) ≥ 18, which the site's review did not rerun."
- Text: "**Theorem.** Every K₄-free graph on 22 vertices is 6-colourable." Replacement: "**Theorem (by exhaustive computer search).** Every K₄-free graph on 22 vertices is 6-colourable. So N(3,7) ≥ 23 (a smaller example plus isolated vertices would give one on 22)."
- Text: "the K₅-free graphs with α ≤ 3 and the required chromatic numbers on 8, 11, 14 and 17 vertices number 26, 132, 83 and 0". Replacement: "the K₅-free graphs with α ≤ 3 and χ ≥ 5, 6, 7 and 8 on 8, 11, 14 and 17 vertices number 26, 132, 83 and 0, as published, and the cases with α ≥ 4 give none".
- External facts: give sources. N(2,4) = 11 (Chvátal 1974), N(2,5) = 22 (Jensen and Royle, J. Graph Theory 19 (1995) 107–116), N(3,6) = 16 (Lathrop and Radziszowski), Ramsey numbers (Radziszowski's dynamic survey), Gallai, "Kritische Graphen II", Publ. Math. Inst. Hungar. Acad. Sci. 8 (1963) 373–395, and the vertex-critical form in Nenov, arXiv:0903.3151, Theorem 2.1. Exoo: doi 10.37236/2102.
- Text: "According to its notes, the second was written by a separate agent that saw only the reduction (`second/SPEC.md`), not the first program." Replacement: "… that saw only `second/SPEC.md` (the reduction and the published 21-vertex counts), not the first program."
- Text: "`extend.cpp` adds an independent 4-set …" Replacement: "`extend.cpp` (in the 18-vertex run, `extend_main18.cpp`; see `first/README.md`) adds an independent 4-set …".
- Text: "`audit/second.sh` does the same for the second program." It is weaker: after nauty removes duplicates, a slice's output can only be bounded by what the slice emitted. Replacement: "`audit/second.sh` checks the second program's run in the same way, except that a slice's output after nauty can only be bounded by what it emitted (the exact counts are checked by `run.sh` while it runs)." Add that the audits need the run folders, which are not published.
- "A random walk over maximal K₄-free graphs … reached exactly the 19,029 graphs M": say that this is a recapture test, not a proof, and name the move it uses.

### 10. Internal references and the model version

- `review/REPORT.md`: the sentence on what was not read names an internal file. Replace with "I did not read the project's internal notes or its history."
- `review/REPORT.md`: "Written by an AI agent (Claude; model version left out of this copy)" reads like a redaction. Give the version, or "(Claude; the exact version was not recorded)".
- `second/NOTES.md`: the sentence on what was read names the internal folder. Replace with "Nothing else of the project was read."
- `first/README.md` and `first/main18_run.sh` name the working folder `scratch627`. This is harmless, and item 1 turns it into a documented layout. `review/claims.md` uses paths of the working folders, and the README already says so.
- "Who did this": "Separate instances of the model" is ambiguous. Say which model each instance ran on, and add, if this report is used: "A second referee rechecked the numbers, the proof and the instructions."

## Not covered

I did not rerun the last step on all 2,741,335 graphs K with either program, read `two_layer_search` and `second_layer.hpp` line by line, read the Zenodo code, or repeat the full novelty search. I did not check a DRAT proof for the 29-vertex circulant.
