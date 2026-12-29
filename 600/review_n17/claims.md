# Claim to check: Erdős problems 80 and 600, graphs whose edges lie in few triangles

## Definition used

For k ≥ 1 and n ≥ 1, M_k(n) is the largest number of edges of a simple graph on n vertices in which every edge lies in at least 1 and at most k triangles. (A graph with no edges counts, so M_k(n) ≥ 0.) In the notation of problem 600, e(n, r) = M_{r−1}(n) + 1: the least m such that every graph on n vertices with at least m edges, each edge in at least one triangle, has an edge in at least r triangles.

## Claim

    M_3(17) = 71.

That is:

- (lower bound) the graph in `claims/n17_71edges.txt` has 17 vertices and 71 edges, and every one of its edges lies in 1, 2 or 3 triangles;
- (upper bound) no graph on 17 vertices with 72 or more edges has every edge in 1, 2 or 3 triangles.

The file format is a first line `n m`, then one edge `u v` per line, vertices numbered 0 to n − 1.

## Values the claim builds on

These are published elsewhere and you may use them as controls: M_3(13) = 45, M_3(14) = 52, M_3(15) = 60, M_3(16) = 64, M_2(13) = 39, M_2(14) = 44, M_2(15) = 51, M_2(16) = 57.

## Evidence offered

The upper bound comes from two exhaustive SAT computations, written separately, that split the search in different ways; every unsatisfiable case was checked with DRAT. No code is given to you.

## What to try

Try to refute the claim. Anything that breaks it counts:

- the witness is not as described (wrong vertex count, wrong edge count, repeated edge, loop, or some edge in 0 or in 4 or more triangles);
- a graph on 17 vertices with 72 or more edges and every edge in 1 to 3 triangles (search for one by any method you like);
- your own exhaustive computation, written from scratch, that finds M_3(17) ≠ 71;
- any of the control values above that your method does not reproduce (which would show your method or the definition is off).
