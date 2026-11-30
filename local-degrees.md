# Degrees and connectivity when the independence number is three

Consider a smallest six-color counterexample among graphs of independence number at most three. The critical-graph and three-separator checks give 14, 15 or 16 vertices, minimum degree at least five and vertex connectivity at least four. A six-vertex set spanning all but one edge is impossible: in a vertex-critical graph the two nonadjacent vertices must be linked by a path avoiding the other four clique vertices (otherwise align colorings across that clique separator). [Previous bounds](README.md) · [Separator proof](three_vertex_separators.md)

## Maximum degree

The neighbors of any vertex $v$ induce a graph with no $K_5$ subdivision, since the five branches together with $v$ would give a $K_6$ subdivision. By the five-color result at independence number three the neighborhood can be four-colored. Its order is at most twelve.

To test degrees eleven and twelve, generate the possible induced neighborhoods by adding one vertex at a time. At order five exclude independent four-sets and the five-clique. For each larger candidate check for an independent four-set and search for a $K_5$ subdivision, verifying every positive certificate before exclusion. Canonical labeling reduces the remaining graphs up to isomorphism. The counts for orders five through twelve are 28, 111, 534, 3,093, 13,895, 32,310, 31,008 and 9,763. Add a vertex $v$ joined to the whole chosen neighborhood. All future vertices must miss $v$. Rule out a six-clique minus one edge, enumerate the other admissible neighborhoods, and test the resulting graphs. In the canonical labeling $v$ has its own color and its degree is checked on every representative. [Neighborhood generator](neighborhood_catalogue.py) · [Rooted extensions](cone_neighborhoods.py) · [Subdivision and monotonicity checks](extend_independence_three.cpp)

| Degree of $v$ | Rooted candidates at 14 vertices | At 15 vertices | At 16 vertices |
|---:|---:|---:|---:|
| 10 | 1,625,502 | 580,408 | 0 |
| 11 | 102,813 | 1,515 | 0 |
| 12 | 236 | 0 | 0 |

All surviving graphs at orders fourteen and fifteen received verified five-colorings. Once degrees eleven and twelve were excluded, the degree-ten run applied that upper bound and the twelve-core exclusion. On the last step 26,998,362 admissible extensions all received a path certificate or contained one already checked. A minimum counterexample in this class therefore has **maximum degree at most nine**.

## Minimum degree on sixteen vertices

Suppose a 16-vertex counterexample has a vertex $x$ of degree five. Deleting $x$ gives a five-coloring, necessarily five independent triples. The ten nonneighbors $D$ of $x$ have no independent triple, so each triple consists of two vertices of $D$ and exactly one neighbor of $x$. Thus $D$ has a partition into five nonedges, each missed by its assigned neighbor. The five neighbors of $x$ cannot all be adjacent, so we may add a nonadjacent pair first.

Start with the 12,172 graphs of independence number at most two on ten vertices, from the [complete graph catalogue](https://users.cecs.anu.edu.au/~bdm/data/graphs.html). Verified paths eliminate 12,013. Of the remaining 159, 29 already contain a forbidden six-clique minus an edge. Add $x$ and attach its five neighbors, retaining only assignments compatible with at least one common partition into five nonedges. A completed assignment in a true counterexample survives every such test. We also require each vertex can still reach degree five, check the independence bound, and exclude verified subdivisions. The subsequent rooted counts after the first through fifth neighbors are **10,323; 7,128; 69,917; 146,363; and 0**. At the last step 27,884,951 admissible patterns all had a checked subdivision or contained one found for a smaller set of neighbors. This excludes degree five at order sixteen. [Root and color-partition enumerator](ten_nonneighbors.py) · [Source of the 159 initial graphs](ramsey-neighborhood.md)

## A minimum counterexample on sixteen vertices would be 5-connected

Suppose a four-vertex separator $S$ exists. Some component $A$ of $G-S$ is a clique. Otherwise choose nonadjacent pairs in two components to obtain an independent four-set. Let $D$ contain everything else. Then $2\le |A|\le5$. We have just proved the minimum degree at order sixteen is at least six, which excludes $|A|=2$. For $|A|=4$, every one of the twelve surviving boundary profiles has a vertex of $A$ with exactly two neighbors in $S$, hence degree five. They are all excluded. For $|A|=5$ there are seven vertices in $D$. Enumerating the fourteen boundary profiles over all 107 graphs of independence number at most two on seven vertices and all terminal attachments closed 211,098,445 recursion nodes with no unresolved graph. This last check used the earlier, weaker version of the pruning tests. [Local profile proof and implementation](four-terminal-progress.md) · [Attachment search](four_separator_search.cpp)

For $|A|=3$, minimum degree forces every vertex of $A$ to see every vertex of $S$. The graph on $S$ has an edge by the independence bound. No vertex in $S$ can have two neighbors in $S$: those three terminal vertices together with $A$ would give a six-clique missing at most one edge. Consequently every terminal has at least two neighbors in $D$.

The graph $F=G-A$ is 2-connected. Every component of $G[D]$ attaches to all four terminals by 4-connectivity, so deleting a terminal leaves $F$ connected. If removing $t\in D$ disconnected $F$, each of its components would contain a vertex of $D$, since each terminal has at least two neighbors there. For any resulting component $C$, the outside neighbors of $C\cap D$ in $G$ belong to $\{t\}\cup(C\cap S)$. As another component contains a vertex of $D$, 4-connectivity gives $|C\cap S|\ge3$. Two such components would require six of the four terminals, which is impossible.

In a 2-connected graph any edge and any third vertex lie on one cycle: subdivide the edge once and take a cycle through the subdivision vertex and the third vertex. Apply this to a terminal edge and a third terminal in $F$. Their three cycle arcs, together with the universal triangle $A$, produce a $K_6$ subdivision. This excludes the last size of clique component.

Finally a 5-connected graph with a five-clique and any vertex outside it has a five-fan from that vertex to the clique, giving a $K_6$ subdivision. Thus a minimum counterexample on sixteen vertices would have **no $K_5$** and would be **5-connected**. Every twelve of its vertices would contain a four-clique by the [Ramsey-core check](ramsey-clique-core.md).

## The remaining minimum degrees

At degree six the nine nonneighbors of $x$ occupy four nonedge pairs and one singleton in the five triples of a coloring of $G-x$. The singleton shares its triple with two nonadjacent neighbors of $x$. Insert those two first, in decreasing order of their degree into the nine nonneighbors. Then insert the four other neighbors, again in decreasing order of degree into the nine. At each step the search allows every partial assignment consistent with these constraints and the five triples. Once three or more neighbors have been added, the third-smallest of their degrees into the nine upper-bounds the smallest degree already assigned to the last group. This upper bound is safe after canonical relabeling. Exclude a five-clique, earlier established degree violations, twelve vertices without a four-clique and every verified subdivision. At orders 11 through 15 the rooted counts are 13,807, 19,496, 174,310, 407,935 and **zero**. The last nonempty transition had 228,579 direct path certificates and 1,190,144 supersets of certified cases. Thus **every vertex has degree at least seven** in a minimum-order 16-vertex counterexample of this class. [Rooted extension code](ten_nonneighbors.py)

Among minimum-order counterexamples also minimize the number of edges. On sixteen vertices, deleting any edge while maintaining the independence bound of three would still leave a graph requiring at least six colors, since five independent triples cover at most fifteen vertices. Every edge must therefore have two nonadjacent common nonneighbors. In particular, for every neighbor of $x$, the set of nonneighbors of $x$ which it misses must contain a nonedge.

Mark a vertex of minimum degree $d$ in that edge-minimal graph. The $15-d$ nonneighbors divide into five blocks of sizes zero, one or two, with all pairs nonadjacent. Each block is completed by neighbors of $x$ to an independent triple of $G-x$. For each possible number of two-element blocks, add the corresponding groups of neighbors largest group first. Within the first group, and among all final singleton groups, choose decreasing degree into the fixed nonneighbors. The enumerator recovers every placement of previously inserted neighbors compatible with this order. It permits an extension when the next vertex misses the already placed part of some current triple and all remaining pairs of nonneighbors can be matched. Minimum degree $d$, the previous bounds and the condition on every edge incident with $x$ can now be imposed. All three shapes at $d=9$ and all three at $d=10$ have zero final graphs. The completed bounds therefore give **minimum degree seven or eight** for a minimum-order, then minimum-edge, counterexample of order sixteen. [Five-triple replay](replay_sixteen_profiles.py) · [Partial assignment and matching](triple_partition.hpp)

A second search marks a vertex of **maximum** degree nine, starts with its full neighborhood, and adds only nonneighbors, in decreasing order of their degree into that neighborhood. Each existing vertex must reach degree seven and stay at or below nine. Each original neighbor of the root must miss two nonadjacent vertices among the six eventual nonneighbors, so it can see at most four of those six. On fourteen vertices this gives 3,832 rooted candidates. All 311 remaining admissible extensions at order fifteen gave a subdivision or contained a certified subgraph, eliminating maximum degree nine at order sixteen. Thus every degree in the sixteen-vertex case is seven or eight. As a regression check, the five-triple code retained the designated support on 7,440 explicitly extendible randomly relabeled prefixes. [Maximum-degree replay](cone_neighborhoods.py) · [Relabeling check](check_triple_partition.cpp)

## Excluding sixteen vertices

For minimum degree seven the eight nonneighbors occupy either three pairs and two singletons, or four pairs and one empty block. For minimum degree eight the seven nonneighbors occupy either two pairs and three singletons, or three pairs, one singleton and one empty block. The first shape at each degree already exhausts its candidates under the weaker maximum-degree bound of ten. For the second shape at each degree, impose the established maximum of eight and run the same rooted extension and certificate tests.

| Minimum degree | Paired blocks | Last nonempty order | Rooted candidates there | Admissible extensions to the next order | Direct certificates | Supersets of certified cases | Survivors |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 7 | 4 | 14 | 23,345 | 4,191 | 2,202 | 1,989 | 0 |
| 8 | 3 | 13 | 115,054 | 67,803 | 31,885 | 35,918 | 0 |

This exhausts the minimum-degree and color-partition choices. If a six-color counterexample with independence number at most three exists, a smallest one has **14 or 15 vertices**. A larger graph could still contain a counterexample of one of these two orders. The reproduction option for the final degree cap is `--maximum-eight`. [Five-triple replay](replay_sixteen_profiles.py)

## Excluding fourteen vertices

Choose a vertex of maximum degree $d$. The upper bound is nine, and $d\ge6$ by Brooks's theorem. Use the complete previously checked catalogue of its possible induced neighborhoods. Grow the rest of the graph by adding only nonneighbors of the root. If these nonneighbors are a clique, six of them already finish. Otherwise choose a nonadjacent pair as the last two vertices. Put the earlier nonneighbors in decreasing order of degree into the root's neighborhood and order the final pair the same way. The penultimate vertex receives a separate canonical-label color until the last vertex is added. A verified five-coloring of an upper graph eliminates all its spanning subgraphs on that vertex set, and a verified subdivision eliminates all supergraphs containing its used edges.

| Maximum degree | Nonneighbor case | Rooted records before the last vertex | Final survivors |
|---:|---|---:|---:|
| 6 | Nonadjacent pair | 165,194 | 0 |
| 7 | Nonadjacent pair | 5,293,812 | 0 |
| 8 | Nonadjacent pair | 4,732,437 | 0 |
| 8 | Clique | 968,722 | 0 |
| 9 | Nonadjacent pair | 688,068 | 0 |
| 9 | Clique | 1,182,515 | 0 |

Thus if this class contains any counterexample, a smallest one has exactly **15 vertices**. The search at order fourteen used a weaker set of necessary conditions than the current replay, which also discards a nonadjacent pair with nested full neighborhoods. Such a pair cannot occur in a vertex-critical graph. [Extension code](rooted_small.cpp) · [Canonical-label replay and CLI arguments](replay_rooted_small.py)
