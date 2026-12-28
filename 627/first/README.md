# First program

The files are exactly the ones that ran, with one rename: `extend_main18.cpp` is the `extend.cpp` that the 18-vertex run compiled (it lacks one test that only matters when more than 4 vertices are added). The scripts expect this layout, as in our working folders:

- `main18_run.sh` ran in its own folder, with `extend_main18.cpp` there under the name `extend.cpp`, next to a folder named `scratch627`;
- `scratch627` held the other programs here, compiled (`g++ -O3 -march=native -std=c++20 -pthread`), the Ramsey lists for (4,4;n) and their (+) subsets made with `plus`, and `m18_all.g6` copied from the 18-vertex run. `last_step.sh 28` and `small_branches.sh` ran there.

`filter A C` reads the K₄-free graphs from `nauty-geng -k` and keeps those with no independent A-set and χ > C (`filter 5 3` in `main18_run.sh`). `extend LIST ADDED INDEPENDENCE CHROMATIC MODE SCOPE EVERY THREADS` adds ADDED independent vertices to each graph of LIST and keeps the results with α ≤ INDEPENDENCE and χ ≥ CHROMATIC; MODE is `count`, `write` or `deepen` (in `deepen` a second set of ADDED vertices is added and the results must have χ ≥ CHROMATIC + 1 and be maximal K₄-free); SCOPE `all` asks for (+), `maximal` for maximal K₄-free graphs; EVERY = k reads every k-th graph of LIST. `shrink_all.sh` builds the closure under edge removal with `shrink`, and `finish` adds the last independent 4-set and tests χ ≥ 7.
