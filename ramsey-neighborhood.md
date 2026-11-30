# A six-branch subdivision from ten nonneighbors

**Proposition.** Let $G$ have independence number at most three and contain no $K_5$. If a vertex $x$ has at least five neighbors and at least ten other vertices that are nonadjacent to it, then $G$ contains a subdivision of $K_6$.

In particular this settles the $K_5$-free case on 16 vertices with a vertex of degree five. Six colors are forced at that order by the independence bound. It also settles the case of any 5-connected graph of independence number at most three with such a vertex $x$, allowing a $K_5$. If there is a $K_5$, choose a vertex outside it. The vertex form of Menger’s theorem in a 5-connected graph gives five paths from this vertex to different clique vertices, disjoint except at their origin. These paths complete the required subdivision.

## The finite reduction

Select ten nonneighbors $U$ of $x$ and five neighbors $Y$. The complement of $G[U]$ is triangle-free. An independent triple in $U$ would form an independent four-set with $x$. Starting with the complete order-ten graph catalogue, this leaves 12,172 possibilities for $G[U]$ up to isomorphism. Of these, 12,013 already have an explicit $K_6$ subdivision. A further 145 contain a $K_5$. This leaves 14 graphs. [McKay’s complete graph catalogue](https://users.cecs.anu.edu.au/~bdm/data/graphs.html)

For each of these 14 graphs, enumerate the $2^{10}$ possible sets $A_y$ of neighbors in $U$ of an additional vertex $y$. Discard any set that creates a $K_5$ or for which an explicit subdivision already exists. If two vertices $y,z$ of $Y$ are nonadjacent, the complement of $A_y\cup A_z$ within $U$ must be a clique. Two nonadjacent vertices there would make an independent four-set with $y,z$. In addition, we can put an edge $yz$ into the graph on $U,y,z$ and test for a subdivision. A subdivision using this additional edge survives in $G$ upon replacing the edge by $y,x,z$. The new interior $x$ occurs nowhere else in that test graph.

These two conditions leave 134 unordered pairs of attachment sets across all 14 graphs. Twelve graphs allow no pair at all. The other two allow 24 and 110 pairs respectively. Repeated attachment sets are included.

Since $x$ sees all of $Y$ and the graph is $K_5$-free, $G[Y]$ has no four-clique. The graph of its missing edges either contains a triangle or two disjoint edges. Indeed, if all its edges meet pairwise, they share a vertex or form a triangle. A common vertex would leave a four-clique after deletion. It suffices to check two configurations.

* **Three mutually nonadjacent vertices.** Every pair of their attachment sets must occur in the pair list. The union of their sets must cover $U$, because an uncovered vertex would complete an independent four-set. No triple meets these conditions.
* **Two disjoint nonedges.** Select two possibly equal entries of the pair list for four distinct vertices of $Y$, and consider all 16 ways to choose the edges between the two pairs. Every additional nonedge must also have an entry in the list. Discard configurations already containing a $K_5$ or an independent four-set. The two remaining base graphs give 268 and 5,965 configurations. In all 6,233 configurations, the graph on $U$, these four vertices and their common neighbor $x$ has an explicit $K_6$ subdivision.

These cases exhaust $G[Y]$. All positive subdivision certificates from every stage were checked against the graph edges by a second program. No negative answer from the search is needed as a proof of impossibility. Each such answer simply keeps a candidate for the next stage.

## Constraints on the remaining graphs

In a vertex-minimal six-chromatic graph on 16 vertices with independence number three, deleting any vertex gives a partition into five independent triples. Between any two triples there is a perfect matching. A bipartite graph on the two triples with maximum matching size at most two would have a vertex cover of size at most two by König’s theorem. Its remaining four vertices would be independent in the original graph.

In a remaining counterexample of least order among graphs of independence number at most three, every two-vertex deletion leaves it connected. A cut vertex can be eliminated by permuting colors independently on each side. For a separating pair $u,v$, each side is five-colorable by minimality. If their colorings can give $u,v$ the same equality pattern on both sides, permute the colors and glue. Otherwise one side forces equality, so adding $uv$ on that side gives a smaller graph requiring six colors and still of independence number at most three. A subdivision there lifts to the original by replacing $uv$ with a path through the other side, which exists by the absence of a cut vertex. The same reasoning excludes a disconnected graph. More generally, for any separator that partitions the remaining vertices into two nonempty anticomplete sets, at least one of those sets is a clique. Two nonadjacent vertices on each side would be an independent four-set.

There are local restrictions on any such counterexample. The neighborhood of each vertex is four-colorable. Otherwise the five-color result for independence number at most three supplies a $K_5$ subdivision there, and the vertex completes it to a $K_6$ subdivision. In particular its degree is at most 12. The common neighborhood of every triangle is a forest, since any cycle there supplies a subdivided triangle, whose three branches can all be joined to the original triangle. The common neighborhood of every four-clique has at most one vertex, by the exclusion of $K_6$ with one edge missing in a vertex-critical counterexample. All the three-vertex separations are now excluded as well. [Proof and finite check](three_vertex_separators.md)

## Replay

Download McKay’s compressed catalogue for order ten, then run the following from this directory. The script checks the source hash, rebuilds the triangle-free complements, enumerates the attachments, and independently verifies each reported subdivision. It uses Python 3.10 or later and a C++17 compiler. [Original graph10.g6.gz](https://users.cecs.anu.edu.au/~bdm/data/graph10.g6.gz) · [Enumeration](ramsey_neighborhood.py) · [Graph filter](triangle_free_complements.cpp) · [Independent path checker](verify_critical.cpp)

```sh
python3 ramsey_neighborhood.py /path/to/graph10.g6.gz
```
