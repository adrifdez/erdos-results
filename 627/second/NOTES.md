# Second, independent program for problem 627

Written only from SPEC.md. Nothing else of the project was read.

## Programs (src/, built into bin/ on the compute machine)

- `select_graphs`: slow direct filter (K4-free, chi, alpha, (+), maximal).
- `extend_by_independent_set`: generic slow extension K + I_s, any order up to 26 or so. Lazy colourings.
- `two_layer_search`: fast J + I_4 -> H + I_4 -> M, base up to 10 vertices, everything as 1024-bit families of subsets of J.
- `remove_one_edge` + `closure.sh`: closure under edge removal, dedup with nauty-labelg.

## Design of two_layer_search

- First layer: multisets {N1..N4}; branch on the 4-colouring of J (or non-adjacent pair without common neighbour)
  with fewest allowed N; earlier branches are excluded, so each multiset appears once. Last N by bit intersections.
- Preference rule: H is kept only if its I_4 has the largest key among all I_4 of H. Key = degree sum, then sum of
  squared degrees, then triangles through the four vertices. All invariant, ties accepted.
- Second layer: all maximal triangle-free sets P of H with alpha conditions. "Obstacles" = 5-colourings of H and
  non-adjacent pairs of H without adjacent common neighbours; each obstacle needs one of the four P. Only some
  colourings are listed (any subset is valid); a candidate that survives is checked with an exact colouring of M,
  and a colouring found there becomes a new obstacle.

## Validation (21-vertex case), all exact

- 14,359 J on 9 vertices; 694,057 on 10 vertices.
- 28,373,583 H on 13 vertices (27,246,049 with alpha 4 from the fast program + 1,127,534 Ramsey).
- 87 maximal M on 17 vertices (14 through alpha(H)=4, 76 through Ramsey, 3 in both).
- 1,292 graphs in the closure of the 87 + Paley; 0 extend to 21 vertices with chi >= 7.

## Timing (measured with the other job using the machine)

- 1,600 random J: 151.4 million accepted H, 852 CPU seconds, 5.6 microseconds per H, generation included.
- 8,500 random J: 51,600 accepted H per J on average (standard error about 6 %, few J carry most of the work; the
  largest seen has 11 million H, about one minute). Total about 3.6e10 accepted H, ties included.
- Full run: about 2.0e5 CPU seconds, 2 hours with 28 free cores; allow 3. Ramsey part: about 40 CPU seconds.
- After it: 1,600 J gave 1,709 different M and a closure of 58,614 graphs. The full closure may reach 10^7 graphs;
  the last step takes 0.8 ms per graph. Use THREADS=28 in finish.sh.

## How to run (on the compute machine, in the folder of the second program, after `make` in src/)

- `nohup ./run.sh > run18.log 2>&1 &`: parts (b) and (c), 7,056 slices, output run18/maximal18.g6 (nauty-labelg, LC_ALL=C sort).
  Launch it again after any cut: finished slices are skipped. It ends with exit code 1 and "RUN INCOMPLETE" if a slice failed;
  the log of the slice is in run18/failed/.
- `THREADS=28 ./finish.sh`: direct check of the M, closure (d), last step (e) and `branches.sh` (f).
- `./validate21.sh [bases|middle|maximal|closure]`: the published figures again. `./controls.sh`: positive controls.
- `./cross_check18.sh <file of J> every|preferred` and `./cross_check17.sh <chunk> <chunks> <file of H>`: fast against slow program.

## Remarks on SPEC.md

- The reduction is correct. One point to spell out: for alpha(G) = 5 the maximal M on 17 vertices may also have alpha 3 or 4
  (the 87 and Paley), not only alpha 5 through 12 vertices, and the edge removal must then allow alpha up to 5. Done here.
- J may be disconnected and need not satisfy (+); the lists include them all.

## Scripts and checks

- Generic and fast first layers give the same 27,246,049 graphs on 13 vertices.
- 11 vertices, chi >= 5: 56 graphs by extension, identical to a direct filter of nauty-geng -k 11.
- Part (f): maximal on 17 vertices with alpha <= 5: 91 (87 + Paley + 3 with alpha 5); closure 1,300; none extends by I_5.
  16 vertices with chi >= 6: only the two (4,4;16) Ramsey graphs, closure 2; none extends by I_6. So alpha(G) >= 5 gives nothing.
- Controls: random maximal 22-vertex graphs with chi 6 recovered from G - I_4, G - I_5, G - I_6 (target chi 6);
  29-vertex 7-chromatic graphs from a circulant recovered from G - I_4 and G - I_5 (target chi 7, the real parameters).
- run.sh tested on the 21-vertex case with two interruptions: resumed and gave the same 87 graphs. Also tested: failing slice,
  changed input list, nothing pending.
- The slow second layer on all 27,246,049 H with alpha 4 gives the same 14 maximal graphs as the fast one.
- 10-vertex J: 62 J with the same H (every decomposition) and the same M in both programs, and 5 more J with the same M (22 in total).
- finish.sh tested on the 1,709 M of the timing sample: nothing extends to 22 vertices.
