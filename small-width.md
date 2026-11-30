# Six colors on graphs of branchwidth at most four

The finite calculation covers all orders. Every graph of branchwidth at most four either admits a five-coloring or contains a subdivision of the complete graph on six vertices.

In an edge branch decomposition, the leaves represent edges. Each tree edge separates the original edges into two sets. Their common incident vertices form its middle set. The width is the largest size of such a set. Root the tree by subdividing a tree edge. A piece with middle set $S$ records three families.

* The partitions of $S$ that extend to a proper five-coloring.
* The simple graphs on $S$ that the piece can supply by paths with mutually disjoint interiors avoiding $S$.
* The simple graphs on $S$ whose addition to the piece produces a subdivision of $K_6$.

At a junction let $A,B,C$ be the two child boundaries and the parent boundary. A vertex appearing in any of the three belongs to at least two, so $|A\cup B\cup C|\le6$. To combine colorings, enumerate the partitions into at most five classes on this union and keep those compatible with both children. To compute routings on $C$, combine any choice of jointly supplied edges on $A$ with such a choice on $B$, then find the terminal paths in this graph of order at most six.

For the third family fix added edges on $C$. A branch vertex strictly inside a child cannot coexist with a branch vertex strictly outside it. The four boundary vertices would separate the two branches, which have five internally disjoint paths between them. If a child contains an interior branch, it therefore hosts all branches, including any of its boundary vertices used as branches. Excursions on the other side give a set of jointly supplied edges. Two excursions cannot have the same ends, since they would give a cycle containing at most two branch vertices inside a subdivision of a simple complete graph. We can thus query the hosting child's third family. If neither child has an interior branch, all six branches lie in the junction. Test whether their fifteen edges are supplied by the two children and the added edges. Expanding the chosen paths proves the converse in each case.

All three computations are monotone in the three families. For a search for a graph with neither a coloring nor a subdivision, a piece can be replaced by a realizable one with smaller families in all three coordinates. Include each possible boundary graph as an initial piece. In particular, if supplied edges $F$ on the boundary already force a coloring pattern allowed by the piece in every proper coloring of $F$, the boundary graph $F$ suffices. Its routings expand inside the original piece. Relabeling terminals gives equivalent cases. The seeds include the single-edge leaves of every decomposition of a graph of minimum degree at least five. An arbitrary graph requiring six colors has a vertex- and edge-critical subgraph of minimum degree at least five, and taking subgraphs preserves the branchwidth bound.

The search reached a fixed point at depth eight after 138,866,761 labeled merges. The final numbers of undominated profiles for boundary sizes zero through four were 1, 1, 3, 16 and 354. None of the merges gave a piece with an empty coloring family and no subdivision before adding boundary edges. A separate program used ordinary whole-graph coloring, deletion and smoothing of interior vertices, and a direct subdivision search. It matched the profiles for 1,296 junctions and 3,168 path transitions, covering 87,216 boundary fillings. This second check tests the implementation on explicit graphs. The coverage of arbitrarily large graphs follows from the fixed point and the composition argument.

```sh
c++ -O3 -std=c++17 branch_four.cpp -o /tmp/hajos-branch-four
/tmp/hajos-branch-four
c++ -O3 -std=c++17 check_branch_four.cpp -o /tmp/hajos-check-branch-four
/tmp/hajos-check-branch-four 16
```

## Graphs of pathwidth at most five

A second finite calculation settles the six-color assertion for every graph of pathwidth at most five. A path decomposition is a sequence of vertex sets. Each edge occurs in a set, and the sets containing a given vertex are consecutive. Pathwidth five allows at most six vertices per set.

Take a counterexample in this class with minimum order and then minimize its edges. It has minimum degree at least five. Use a smooth path decomposition with six vertices in each bag and five common to each consecutive pair. One obtains this form by inserting intermediate bags and extending vertex intervals into unused slots. Graphs of order at most six can be handled directly.

At any boundary $S$ of five vertices the calculation keeps the extendable five-color partitions, the jointly routable boundary edge sets $R$, and the boundary edge sets $D$ whose addition gives a $K_6$ subdivision. It also needs two more families. A set belongs to $A$ if it can be routed simultaneously with a fan from one interior vertex to all five terminals. A set belongs to $B$ if adding it and a new vertex adjacent to the terminals gives a $K_6$ subdivision.

Here is the gluing test. A subdivision with branches on both sides of the separator has $p,q$ branches in the two strict interiors and $r=6-p-q$ branches on the boundary. Each of the $pq$ crossing branch paths uses a distinct terminal outside those $r$. Thus $pq\le5-r=p+q-1$, so one of $p,q$ equals one. The five paths from this single branch must first reach all five terminals separately. Additional excursions in that side can be compressed to boundary edges disjoint from the fan. A subdivision exists exactly when $D$ on one side intersects $R$ on the other, or $B$ on one side intersects $A$ on the other, in either order. Expanding the relevant paths proves sufficiency, including when a subdivision in the augmented side uses only part of the added hub.

Between two different five-vertex boundaries of a six-vertex bag, one terminal leaves and one enters. Their mutual edge is optional. Edges whose endpoints coexist on a boundary can be added individually. If the two boundaries coincide, the remaining vertex occurs only in this bag. Minimum degree five means it sees all five terminals. The endpoint bags have this same description on their single boundary. These operations cover the smooth decomposition of any minimum counterexample. [Transition formulas and search](five_frontier.cpp)

All transitions preserve containment of the five recorded families. A reached state can replace a state with the same possible colorings and larger routing and completion families. Two further comparisons use just a boundary graph or a boundary graph with an adjacent hub. Seeds include each possible boundary graph with and without the hub, excluding the complete $K_6$. Testing all 21 transitions on every retained state reached a fixed point after 12,894 states and 270,774 transitions. No state had neither a five-coloring nor a subdivision. A separate whole-graph check agreed on 3,049 boundary coloring profiles and 97,568 comparisons of all four routing and completion predicates. [Independent checker](check_five_frontier.cpp)

```sh
c++ -O3 -std=c++17 five_frontier.cpp -o /tmp/hajos-five-frontier
/tmp/hajos-five-frontier 1000000 320
c++ -O3 -std=c++17 check_five_frontier.cpp -o /tmp/hajos-five-check
/tmp/hajos-five-check 220 32
```

## Five colors on graphs of branchwidth at most four

The five-color calculation tracks extendable four-color partitions of four boundary vertices. For every set of edges between the boundary vertices, it records whether the piece can supply those edges by paths, whether it can also supply an interior vertex joined to all four terminals by disjoint paths, and whether adding the edges yields a subdivision of $K_5$ with or without one extra vertex adjacent to all the terminals.

If both sides of a four-vertex separator contain branch vertices of a subdivision, the same crossing-path count as above gives $pq\le p+q-1$. One strict side contains exactly one branch and supplies a four-terminal fan. At a junction, if a child contains at least two strict branches, the rest of the graph supplies either boundary paths or a fan with compatible boundary paths. If each child contains at most one strict branch, test the small graph on the junction vertices with at most one additional fan center from each child. Expanding the paths certifies each successful test.

At a junction every genuine boundary vertex occurs on at least two of the three boundaries. Thus their union has at most six vertices. A union of at most four can be padded to four identical boundaries. In a union of five, each boundary misses at least one vertex, and the three sets of missing vertices are disjoint. Leave one missing per boundary and pad the rest. In a union of six, each boundary misses exactly two and the three pairs are disjoint. Isolated padding at a child can be exchanged for fresh isolated vertices, one at a time, by joining it to an edgeless piece. These three junctions cover every edge branch decomposition of width at most four.

The search tests 170,584,613 labeled merges. At depth five it reaches a fixed point with 607 undominated profiles. A separate whole-graph implementation checked the coloring and all four routing and subdivision predicates on 2,400 small pieces. [Search](four_port_five.cpp) · [Checker](check_four_port_five.cpp)

```sh
c++ -O3 -std=c++17 four_port_five.cpp -o /tmp/hajos-four-port-five
/tmp/hajos-four-port-five 8
c++ -O3 -std=c++17 check_four_port_five.cpp -o /tmp/hajos-four-port-five-check
/tmp/hajos-four-port-five-check
```
