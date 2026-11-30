# A sufficient condition for line graphs

Write $L(M)$ for the simple line graph of a loopless multigraph $M$. Each edge copy of $M$ is a distinct vertex of $L(M)$. Two such vertices are adjacent when the edges share an endpoint.

## Five edge-disjoint paths

Suppose $x$ has degree five, and $e=uv$ is an edge with $x$ distinct from $u$ and $v$. If every cut separating $x$ from both $u$ and $v$ has at least five edges, $L(M)$ contains a subdivision of $K_6$.

To see this, route five edge-disjoint paths from $x$ to the set $\{u,v\}$ by the edge form of Menger’s theorem, or by integral max flow. Truncate each path when it first hits $u$ or $v$. Their first edges are the five distinct edges incident with $x$. These first edges form a clique in $L(M)$. Each path continues from its first edge along its sequence of edges and ends adjacent to the vertex corresponding to $e$. None of the five paths uses $e$, and their remaining edges are disjoint and avoid all five first edges. Adding $e$ as the sixth branch gives the desired subdivision.

## Four-edge-connected multigraphs

**Proposition.** If $M$ is 4-edge-connected, has at least three vertices, and has a vertex $x$ of degree five, then $L(M)$ contains a subdivision of $K_6$.

The graph $M-x$ is connected. Otherwise each of at least two components sends at least four edges to $x$, which has degree five. Consider all nonempty sets $S$ avoiding $x$ whose edge boundary has size at most four. Each boundary has size exactly four. For two intersecting such sets, submodularity of the edge-boundary size, together with 4-edge-connectivity of both their intersection cut and their union cut, gives boundary size four for the union. The inclusion-maximal sets in the family are therefore disjoint.

If both endpoints of every edge of $M-x$ lay in some member of the family, the connected graph $M-x$ would lie in one maximal member. But its vertex set has boundary size five. Hence some edge $uv$ has endpoints lying together in no such set. The five-path construction applies to $x$ and $uv$.

This proves the six-color assertion for the line graph of any 4-edge-connected loopless multigraph. A vertex of degree at least six supplies a $K_6$ immediately. If the maximum degree is at most four and the edge chromatic number is at least six, the Goldberg–Seymour theorem implies that some odd vertex set $U$, with at least three vertices, spans more than $5(|U|-1)/2$ edges. For $|U|\ge5$, its edge count is at most $2|U|\le5(|U|-1)/2$. Thus $|U|=3$. Six edges supported on three vertices form a clique in the line graph. A multigraph on at most two vertices is immediate. Thomassen’s theorem separately covers line graphs of all simple graphs. [Goldberg–Seymour theorem](https://link.springer.com/article/10.1007/s10878-025-01348-6) · [Thomassen’s line-graph theorem](https://doi.org/10.1016/j.jctb.2006.03.006)

## Finite check of the odd-set argument

One way to force six colors in a line graph is to take an odd set of $t$ vertices of $M$ spanning more than $5(t-1)/2$ edges. Five matchings cannot cover so many edges. A mathematical proof establishes the required subdivision for all such sets. We also tested the small cases by enumeration. [Proof for arbitrary odd sets](line-graph-proof.md)

If the maximum degree of $M$ is at least six, the conclusion is immediate. Otherwise, delete edges inside the odd set until exactly $5(t-1)/2+1$ remain. A disconnected result has a smaller odd component which still exceeds its five-matching bound. Indeed, even components have at most five times half their order in edges by the maximum-degree bound. If every odd component also respected its bound, their sum would respect the bound for the whole set. For $t=3$ the six edges give a clique. For $t=5$ there are eleven edges, so the small-order result for simple line graphs applies.

For $t=7$ and $9$, the checker takes all connected simple skeletons on $t$ vertices from McKay’s catalogue. For each it enumerates every assignment of positive edge multiplicities giving maximum degree at most five and the specified total. Automorphic assignments can occur separately. The checker looks for a triangle carrying six edges or a degree-five vertex and an edge satisfying the cut test above. It also constructs a five-unit integral flow independently for each successful cut test. [McKay’s graph catalogue](https://users.cecs.anu.edu.au/~bdm/data/graphs.html)

| Base vertices | Edges with multiplicity | Connected skeletons | Assignments | Six-edge triangle | Five-path certificate | Unresolved |
|---:|---:|---:|---:|---:|---:|---:|
| 7 | 16 | 853 | 8,769 | 1,329 | 7,440 | 0 |
| 9 | 21 | 261,080 | 829,541 | 81,894 | 747,647 | 0 |

To replay, use the catalogue’s connected graph6 files for [seven vertices](https://users.cecs.anu.edu.au/~bdm/data/graph7c.g6) and [nine vertices](https://users.cecs.anu.edu.au/~bdm/data/graph9c.g6).

```sh
c++ -std=c++17 -O3 overfull.cpp -o /tmp/hajos-overfull
/tmp/hajos-overfull 7 < graph7c.g6
/tmp/hajos-overfull 9 < graph9c.g6
```

## All base multigraphs through nine vertices

The extended search uses the same catalogue of connected simple skeletons, enumerating every assignment of edge multiplicities with maximum degree at most five and total edge count at least 14. If the clique and five-path checks find nothing, a backtracking edge-colorer tests five colors and validates the coloring edge by edge. Each successful cut test is checked by a separate integral flow construction.

| Base vertices | Connected skeletons | Multiplicity assignments | Six-edge triangle | Five-path certificate | Proper five-edge-coloring | Unresolved |
|---:|---:|---:|---:|---:|---:|---:|
| 6 | 112 | 970 | 134 | 835 | 1 | 0 |
| 7 | 853 | 56,663 | 6,068 | 48,397 | 2,198 | 0 |
| 8 | 11,117 | 1,255,599 | 85,643 | 1,040,470 | 129,486 | 0 |
| 9 | 261,080 | 20,638,886 | 1,080,288 | 17,442,044 | 2,116,554 | 0 |

The four rows cover 21,952,118 assignments. Assignments related by automorphisms can occur separately. A graph with at most 13 edges has a simple line graph on at most 13 vertices and is covered by the critical-graph check. Six incident edges give a clique, and components can be treated independently. Thus a six-color line-graph counterexample requires a connected base component with at least ten vertices. [Critical-graph check](README.md) · [Public skeleton files](https://users.cecs.anu.edu.au/~bdm/data/graphs.html)

To reproduce a row, supply the connected graph6 file of the corresponding order, for example

```sh
/tmp/hajos-overfull 9 --all < graph9c.g6
```

We also tested the fixed ten-vertex Petersen skeleton. Of its 24,971 positive multiplicity assignments of maximum degree at most five, 24,639 have a five-path certificate and the remaining 332 admit five edge colors. On the Petersen skeleton with one vertex removed, 6,373 of the 6,708 assignments of this maximum degree with at least 14 edges have a five-path certificate and the remaining 335 admit five edge colors. The graph6 strings for the two skeletons, respectively, are `IheA@GUAo` and `HhAAPWU`. Each can be supplied as a one-line file to the same program with `--all` and its vertex count.

## Boundary colors at a three-edge cut

To test the degree-two case we enumerated connected pieces with three labeled boundary edges. Internal vertices have degree between two and five, counting the boundary edges. Each internal edge $uv$ has $\deg u+\deg v\ge6+\mu(uv)$ as required by five-edge-color criticality, and every odd internal vertex set respects the five-matching bound. These are necessary conditions in the residual case. Permutations of internal vertices preserving the three labeled endpoints are removed. For each piece a backtracking search tests all five equality patterns of boundary colors, validating the internal assignment for each successful pattern.

| Internal vertices | Decorated pieces | Can give all three edges distinct colors |
|---:|---:|---:|
| 2 | 3 | 0 |
| 3 | 36 | 36 |
| 4 | 388 | 304 |
| 5 | 5,050 | 5,050 |
| 6 | 77,462 | 71,245 |

Across these orders every piece can distinguish each selected pair in some coloring. The 5,050 five-vertex pieces all admit the pattern with three distinct colors, so any two can be joined across a matching of their three boundary edges using five colors. The full proof establishes the pairwise property needed in a minimal counterexample of any size and handles the extra constraint of a subdivided third connection. [General argument](line-graphs.md)

```sh
python3 three_edge_cuts.py 2 3 4 5 6
python3 verify_line_examples.py
```
