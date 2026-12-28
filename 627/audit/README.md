# Audits of the finished runs

The drivers of the first program did not check their own output (referee report, defects 1, 2 and 7). Instead of rerunning nine hours, `first.sh` checks the finished run on disk:

- the 694,057 bases match their hash, and the slices join to them;
- every slice has a log and an output, read all its bases, and wrote exactly the number of graphs its log counts;
- every output line is a graph6 line for 18 vertices, and the joined list equals the slice outputs;
- the Ramsey part read 130,046 graphs and wrote 106;
- the 19,029 graphs M are distinct and are the file the last step used;
- the closure has 2,741,335 graphs for 18 vertices and contains every M;
- the last step read the whole closure and found no graph.

Result on 2026-12-28: 14 checks, 0 failures, 29 seconds.

Controls on a copy, each with the expected failure: one output line removed, one slice removed, one output graph replaced by another valid graph6 line, one output line with a character outside graph6, and the Ramsey count changed. The intact copy passes.

`second.sh` does the same for the second program's run (its folder `run18`): the settings recorded at the start match the base and Ramsey lists (md5), all 7,056 slices finished and none failed, every slice read its share of the lists and kept at least one graph when it emitted any and never more than it emitted, every graph line is valid, `maximal18.g6` is exactly the union of the slice outputs, and the closure contains every maximal graph. Result on 2026-12-28: 10 checks, 0 failures. Controls on a copy: a slice output emptied, a base replaced by a duplicate of another, and a slice log removed each give the expected failure; the intact copy passes.
