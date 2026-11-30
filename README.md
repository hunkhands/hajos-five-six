# Hajós’s conjecture for five and six colors

The full problem remains open. A six-color counterexample would be a finite simple graph that needs at least six colors and contains no subdivision of the complete graph on six vertices. A subdivision has six branch vertices and fifteen paths, one for each pair. Their internal vertices must be distinct and avoid every branch vertex. One counterexample would refute the joint question on Left to Solve. [Formal statement](https://google-deepmind.github.io/formal-conjectures/src/FormalConjectures/Wikipedia/HajosConjecture/)

## Where to pick up the search

For the six-color case restricted to graphs with no independent set of four vertices, the remaining minimum order is **15**. At that order the unfinished enumerations have maximum degree **7 or 8** and a maximum-degree vertex with two nonadjacent nonneighbors. There are 38 independently verifiable parts of the last complete stage. Each part is an input for further computation. [Search handoff and replay instructions](search-handoff.md) · [Left to Solve problem and team activity](https://lefttosolve.com/p/HajosConjecture.hajos_conjecture.variants.five_six)

The critical-graph catalogue has a stored subdivision witness for every one of its 9,961,021 entries. Five Lean files contain auxiliary proofs. The longer arguments about graph families are written drafts. The experimental logs identify which constructions were exhausted, sampled or interrupted. This repository records work by @hunkhands using Codex and Claude. The catalogue, published theorems and input graphs have their own authors, credited below.

The complete portable copy, including all programs, certificates and the 38 saved parts, is available from the [v1 release](https://github.com/hunkhands/hajos-five-six/releases/tag/v1). The release also offers the research files without the large unfinished search and each of its 38 parts individually. The [file manifest](SHA256SUMS) records SHA-256 digests for the portable copy's individual files.

For a Git clone, assemble the two larger certificates before running the checkers. The two commands and their checksum verification are in the [clone instructions](certificate-parts/README.md). Both release archives already contain the assembled certificates.

## What a single edge can force

A five-chromatic graph contains the required subdivision whenever it has an edge $xy$ whose deletion lowers its chromatic number and every other vertex is adjacent to $x$ or $y$. The proof works at any order and also gives a six-color result with a clique of three vertices. Lean checked the coloring step. Independently, for **any** edge in a graph with no $K_5$ subdivision, we show that its combined neighborhood has treewidth at most three. A globally smallest five-color counterexample with an edge missing exactly one vertex must have a vertex of degree four of one of two specified types. [Dominating-edge proof](dominating-edge.md) · [Combined-neighborhood theorem](edge-neighborhood.md) · [One-exception argument](one-exception.md)

## A proof draft for all line graphs of multigraphs

For both five and six colors, the proof covers $L(M)$ for every finite loopless multigraph $M$, including graphs with parallel edges and arbitrarily many vertices. Its main step handles a separation into two pieces linked by two direct edges and one path through a vertex of degree two. Every selected pair of boundary edges can be given distinct colors, which is enough to color the two pieces together. Lean checked four lemmas covering the two contractions, the auxiliary junction and the boundary colors. The rest is a written argument. The site’s full statement also includes simple graphs outside the line-graph class. [Full line-graph argument](line-graphs.md) · [Boundary colors in Lean](ThreePortGluing.lean) · [Cut contractions in Lean](MinimumCutLift.lean) · [Auxiliary junction in Lean](TwoPortLift.lean)

## A counterexample needs at least 14 vertices

We checked every edge-critical graph of chromatic number five or six through order 13 in Olivier Lalonde’s catalogue, hosted by Brendan McKay at the Australian National University. Each entry has a saved list of branch vertices and paths. A separate program checked those paths against the original graph6 record and verified the number of records in each source file. [Catalogue and counts](https://users.cecs.anu.edu.au/~bdm/data/graphs.html) · [Lalonde’s generator](https://github.com/lalondeo/gencrit)

| Chromatic number | Critical graphs through order 12 | Critical graphs on 13 vertices | Total checked | Missing subdivisions |
|---|---:|---:|---:|---:|
| 5 | 151,948 | 8,311,809 | 8,463,757 | 0 |
| 6 | 17,455 | 1,479,809 | 1,497,264 | 0 |

This covers all finite simple graphs with at most 13 vertices. From any graph requiring at least $k$ colors, choose a subgraph minimal under deletion with that property. Its chromatic number is exactly $k$, since adding one edge can raise the chromatic number by at most one. It has no isolated vertices and deleting any edge makes it $(k-1)$-colorable. The catalogue contains this smaller graph, and a subdivision in it survives when the deleted edges and vertices are restored. The conclusion uses the published catalogue's completeness at the enumerated orders. Earlier work proved the result for $k$-critical graphs with at most $k+5$ vertices. [Small-order theorem](https://www.combinatorics.org/ojs/index.php/eljc/article/download/v21i1p57/pdf/)

There is a consequence for graphs of any order. If every independent set has at most $a$ members, first pass to an **induced** subgraph minimal under vertex deletion among those requiring $k$ or more colors. Its independent sets still have at most $a$ members. Deleting one vertex and coloring the rest with $k-1$ colors bounds its order by $1+a(k-1)$. Thus the five-color case holds for all graphs with independence number at most three. The six-color case holds for independence number at most two. With independence number three, a minimal six-color counterexample has order 14, 15 or 16. Lean checked the general order bound using mathlib’s graph coloring and independence number. [Order bound in Lean](CriticalOrder.lean)

Within that remaining range we also ruled out every $K_5$-free graph of order 16 with a degree-five vertex and independence number at most three. The same conclusion holds if the graph is 5-connected, allowing a $K_5$. A separate program checked each path certificate in the enumeration of 12,172 possible graphs on ten nonneighbors and the subsequent attachments. [Proof and replay](ramsey-neighborhood.md)

A minimum six-color counterexample of independence number at most three must also be **4-connected**. A structural argument reduces any three-vertex separator to a triangle completely joined to three independent terminals. An exhaustive search ruled out this last possibility at all three orders, with a $K_6$ subdivision independently verified in the original graph for each of 986,686 remaining attachment patterns. [Three-vertex separator proof and replay](three_vertex_separators.md)

A minimum counterexample with independence number three has a four-clique in **every twelve-vertex induced subgraph**. We checked all 1,449,166 possible four-clique-free bases on twelve vertices, extended them by every allowed neighborhood through order sixteen, and verified the surviving five-colorings at orders fourteen and fifteen. At order sixteen none survived. [Twelve-vertex core theorem and replay](ramsey-clique-core.md)

Its maximum degree is at most nine. On sixteen vertices the smallest counterexample would have to be 5-connected, with no five-clique. Minimizing edges at that order confines all degrees to seven or eight. Both rooted searches finished with zero survivors. At order fourteen the maximum-degree neighborhood enumeration also finished with zero survivors in all six cases. Thus if a six-color counterexample with independence number at most three exists, a smallest one has **15 vertices**. [Degree and connectivity proof](local-degrees.md#excluding-sixteen-vertices) · [Fourteen-vertex enumeration](local-degrees.md#excluding-fourteen-vertices)

A separate written argument gives 4-connectivity for a smallest six-color counterexample of **any** independence number. Coupled with degree-list coloring, this handles the six-color assertion at any order when at most **four** vertices have degree greater than five. Among the 1,497,264 catalogued six-critical graphs through order thirteen, 36 had at most three such vertices, and each independently passed both the five-colorability and subdivision checks. [Three-separator proof](connectivity-six.md) · [Four high vertices](four-high.md) · [Degree-list lifting lemma](high-vertices.md) · [Catalogue cross-check](check_high_vertices.cpp)

The manifest contains SHA-256 hashes for each uncompressed catalogue and witness file. To replay every witness, run the command below from this directory with Python 3 and a C++17 compiler. The first run downloads the public catalogue into the directory supplied to `--data`. For an existing copy, omit `--download`. To replay just the six-color case, add `--colors 6`.

```sh
python3 replay_catalogue.py --data /tmp/hajos-critical-data --download
```

## A 40-vertex triangle-free graph and its modifications

We used the six-color graph with 40 vertices and 210 edges published by Geoffrey Exoo and Jan Goedgebeur. On the same vertex set there are 570 missing edges. For the original graph and each of its 570 single-edge extensions, every subgraph is 5-colorable or contains a subdivision of $K_6$. Equivalently, the six-color case holds for every graph obtained from this labeled example by deleting any set of edges and adding at most one previously absent edge. The checker starts from the published edge list. [Published graph data](https://arxiv.org/src/1805.06713v4/anc/graph_6chromatic_girth4_40v_adj_list.txt) · [Exoo and Goedgebeur](https://arxiv.org/abs/1805.06713)

For each of the 571 graphs, the certificate specifies a particular subdivision. Keeping every edge of the subdivision settles that case. For each edge of the subdivision that could be missing, the certificate gives a proper five-coloring of the whole modified graph with that edge removed. That coloring survives arbitrary further deletions. One independent checker verifies the source graph, all intersections and adjacencies of the paths, all colorings, and coverage of all 570 choices. The base graph even admits a five-coloring after the removal of any one of its 210 edges.

```sh
python3 verify_triangle_free.py
```

## Graphs of unbounded order

A globally smallest six-color counterexample has no five-clique. If it contains a five-clique missing one edge, an outside vertex has five disjoint paths to its vertices, leaving the connection between the missing pair unresolved. [Five-clique argument](five-clique.md)

Finite computations cover both thresholds on graphs of branchwidth at most four. The six-color calculation also covers graphs of pathwidth at most five. [Calculations, independent checks and replay commands](small-width.md)

Both color thresholds hold for arbitrarily repeated graph substitution when each quotient has at most ten vertices. [Substitution proof and replay](substitution.md)

A construction also settles the five- and six-chromatic members of Kaiser and Stehlík’s edge-critical family $XG(n,r)$. Deleting any edge of these graphs reduces the chromatic number. At both thresholds the paths can be built using just the edges between interlacing sets. Seven explicit subdivisions and an induction cover the entire family at those two chromatic numbers. [Construction and certificates](interlacing.md) · [Kaiser and Stehlík, Theorem 1.1](https://arxiv.org/abs/2007.09204)

A direct construction proves both thresholds for graph-theoretic rings, including cycles of cliques of any sizes. It also applies to a larger class using a published decomposition theorem. [Proof for rings](rings.md)

A written proof covers clique expansions of **every** base graph when each vertex is replaced by at least two adjacent vertices. It combines an explicit double of the split $K_5$ from the dominating four-color theorem with a coloring argument on the 3-connected pieces of the base. [Proof for doubled graphs and larger cliques](doubled-graphs.md)

The unrestricted conjecture is also equivalent to excluding a five-colorable graph with four specified, independent vertices forced to receive four different colors, subject to two explicit subdivision tests. This equivalence follows by replacing four edges with five-clique gadgets. [Reduction and exact tests](four-separator.md#the-twin-test-is-equivalent-to-the-unrestricted-question)

Two shorter line-graph proofs cover the six-color case under three-edge-connectivity or when an odd vertex set has too many edges to fit into five matchings. An independent finite search covers every base multigraph with at most nine nonisolated vertices. [Shorter proofs](line-graph-proof.md) · [Computational checks](multigraphs.md)

The five- and six-color assertions also hold for every Schrijver graph and hence for the Kneser graphs containing them on the same ground set. Here is a direct construction. The vertices of $SG(n,r)$ are the stable $r$-subsets of an $n$-cycle, with two adjacent when disjoint. Its chromatic number is $n-2r+2$. It suffices to handle $n=2r+k-2$, since restricting to that many consecutive positions in a larger cycle preserves every stable set from the smaller cycle. For $r=1$ the graph is complete. [Schrijver graphs and earlier odd-subdivision results](https://arxiv.org/abs/1002.4536)

* For $k=6$ and $r\ge2$, the odd and even positions of the even cycle are disjoint stable sets of size $r+2$. Each contains at least six distinct $r$-subsets. These give a $K_{6,6}$. Use three branch vertices on each side and a different spare vertex on the opposite side for every pair within the same side.
* For $k=5$, one side of the odd cycle consists of the $r+1$ even positions. Its complement has $r+2$ positions with just one adjacent pair. These sides supply $r+1$ and $2r+1$ distinct stable $r$-subsets respectively. For $r\ge3$ this gives a $K_{4,5}$. Choose three branches on the side of size four and two on the side of size five, again routing pairs within a side through distinct spare vertices. In the one remaining graph $SG(7,2)$ take the pairs $13,14,24,26,57$ as branches. The three missing adjacencies are supplied by the paths $(13,25,14)$, $(14,35,24)$ and $(24,15,26)$. Here $ij$ denotes the set $\{i,j\}$.

Another familiar source of high-chromatic graphs is the generalized Mycielski construction. Given any subdivision of $K_t$ with $t\ge3$ in the base graph, take the simple cycle obtained by following the paths around a cyclic order of its branches. Orient that cycle. Route each branch to the new apex by moving one vertex forward on the cycle at every successive layer, then taking an edge to the apex. Each layer contains a distinct copy of the chosen successor for each starting branch. These new paths are internally disjoint and the old subdivision stays entirely in the bottom layer. This proves the $K_{t+1}$ subdivision. Earlier work gives a stronger parity result when the starting subdivision has all paths odd. [Theorem 1.8 and construction](https://arxiv.org/abs/2505.02812)

## Other completed checks

| Graphs covered | Thresholds | Result |
|---|---|---|
| All undirected circulants through 36 vertices | 5 and 6 | Verified a coloring or subdivision for each of 786,429 cyclic connection sets at each threshold |
| All spanning edge subgraphs of Catlin’s 13-vertex example | 5 and 6 | Covered all $2^{44}$ edge subsets at both thresholds |

The circulant count is a count of labeled connection sets. Some give isomorphic graphs. Catlin’s example disproves the seven-color case, and the 13-vertex catalogue result also covers its subgraphs at the two smaller thresholds. The dedicated certificates below replay those checks independently. [Catlin’s paper](https://math.wvu.edu/~hlai2/Pdf/Catlin_Pdf/Catlin14.pdf)

```sh
python3 verify.py circulants-1-36.jsonl.gz
python3 verify_catlin.py catlin-6.json catlin-6.lrat.gz
python3 verify_catlin.py catlin-5.json catlin-5.lrat.gz
```
