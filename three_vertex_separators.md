# A minimum six-color counterexample with independence number three is 4-connected

Suppose there is a graph of independence number at most three that needs six colors and has no subdivision of $K_6$. Choose such a graph $G$ of minimum order. It is vertex-critical for six colors, has minimum degree at least five and is 3-connected. The two-vertex separation argument is given in the neighborhood proof. [Order and connectivity](ramsey-neighborhood.md)

**Theorem.** Such a minimum counterexample is 4-connected. The structural part of the proof shows that if $S=\{p,q,r\}$ separates $G$, then $S$ is independent, and deleting it leaves exactly two components. One is a triangle $A$ complete to $S$. The other, $D$, has independence number two. In every five-coloring of $G-A$, the three vertices of $S$ receive different colors. There is no cycle through them in $G-A$. The final enumeration excludes this configuration at all three possible orders of $G$.

The argument below grew out of Claude Fable 5.2 Extra’s analysis of the three boundary colors. The restriction on a five-vertex clique component also uses the exclusion of $K_6$ with one edge missing.

## Preliminaries

A vertex-critical graph has no clique cutset. Proper five-colorings of the sides could be glued by permuting colors to agree on the separating clique. It follows that a copy of $K_6$ with just the edge $uv$ missing already gives a $K_6$ subdivision. Its four other vertices form a clique. After deleting those four, a path between $u$ and $v$ completes the subdivision, and absence of such a path would give a clique cutset. Consequently no vertex outside a five-clique sees four of its vertices. Also two vertices cannot both be complete to the same four-clique.

The components of $G-S$ are anticomplete to one another. Since their independence numbers sum to at most three, some component $A$ is a clique. Each vertex of $S$ has a neighbor in every component, by 3-connectivity. Set $a=|A|$. Minimum degree five gives $a\ge3$, each member of $A$ sees at least $6-a$ members of $S$, and absence of $K_6$ gives $a\le5$.

Write $B=G-A$. A five-coloring of $B$ must fail to extend to $A$. There are five possible equality patterns on $S$. Write $\delta$ for three distinct colors, $\tau$ for a common color, and $\pi_t$ for the pattern in which $t$ differs from the other two. Only patterns compatible with the edges already present in $S$ need be considered.

If adding some missing edges inside $S$ rules out every pattern occurring in $B$, the resulting smaller graph requires six colors. Its independence number is at most three, so it contains a $K_6$ subdivision by minimality. Whenever the added edges can be realized by paths with mutually disjoint interiors in $A$, that subdivision lifts to $G$.

## The clique side has size three

Suppose $a=4$. Each vertex of $A$ misses at most one member of $S$, and at most one member of $S$ sees all of $A$. The pattern $\delta$ extends. Choose two distinct members of $S$ each missing a vertex of $A$. The two missed vertices are distinct and can receive their corresponding colors, leaving two unused colors for the remaining two clique vertices. The pattern $\tau$, when valid, extends using four unused colors. A valid $\pi_t$ extends exactly when $t$ misses a vertex of $A$, since every member of $A$ sees at least one member of the two-vertex equal block. Thus there could be only one pattern on $B$, namely $\pi_t$ with $t$ complete to $A$. Adding the edge between the equal pair excludes it. Both endpoints attach to the connected clique $A$, so the edge can be realized through it. This rules out $a=4$.

Suppose $a=5$. Each $s\in S$ misses at least two clique vertices by the exclusion of $K_6$ with one edge missing. These three sets of missed vertices have three distinct representatives. Indeed, the only possible Hall obstruction is that their union has size two, in which case those two vertices miss all of $S$ and have degree four. Assigning each representative its corresponding boundary color extends $\delta$. Every member of $A$ sees $S$, so $\tau$ cannot extend. For $t\in S$, let $R_t$ be the members of $A$ whose only boundary neighbor is $t$. A valid $\pi_t$ extends exactly when $R_t$ is nonempty. A member of $R_t$ can use the pair's color, and a vertex missing $t$ can use its color. All remaining colors are unused on $S$.

If at most one of the three two-color patterns occurs in $B$, there is a pair equal in all colorings of $B$, including any one-color pattern. Adding its edge gives the lift above. If all three two-color patterns occurred, all three $R_t$ would be empty. Each member of $A$ would see at least two vertices of $S$, giving at least ten edges across. Each member of $S$ sees at most three clique vertices, giving at most nine. Thus exactly two of the two-color patterns must occur, say $\pi_q,\pi_r$. The edges $pq,pr$ are absent, and adding both excludes these patterns and $\tau$.

To realize those edges, each vertex of $A$ missing $p$ sees both $q$ and $r$, because $R_q$ and $R_r$ are empty. There are at least two such vertices. There are also at least two neighbors of $p$ in $A$, because four vertices missing $p$ would form a four-clique complete to $q$ and $r$. Choose two neighbors $a_1,a_2$ and two nonneighbors $b_1,b_2$ of $p$ in $A$. The paths $p,a_1,b_1,q$ and $p,a_2,b_2,r$ realize the added edges. This rules out $a=5$.

We have $a=3$, and each triangle vertex sees all three members of $S$.

## The three boundary vertices

A cycle through $p,q,r$ in $B$ would give the three pairwise connections between them. The triangle $A$ and all its edges to $S$ would complete a $K_6$ subdivision. In particular $S$ cannot span three edges. If it spans two, connect the ends of the missing edge through any other component of $G-S$ to obtain such a cycle.

If $qr$ is the only edge in $S$, consider paths from $p$ to $\{q,r\}$ in $B$. Two internally disjoint paths ending at different members would complete the cycle. If they do not exist, the vertex form of Menger’s theorem gives one vertex $z\ne p$ whose deletion cuts $p$ off from both target vertices that remain. It cannot be $q$ or $r$, since $p$ and the other target both attach to a common component of $G-S$ outside $A$. If the component of $p$ in $B-z$ contained a vertex other than $p$, deleting $p,z$ in $G$ would separate that vertex from $A$ and the other targets. This violates 3-connectivity. Hence $p$ has at most one neighbor in $B$, giving degree at most four in $G$. This excludes the one-edge case, so $S$ is independent.

A second clique component would also be a triangle complete to $S$. Its three vertices could route the three edges of a cycle through $S$ for the first clique, again impossible. There are exactly two components and the second has independence number two, since any further component would force at least two of them to be cliques. Finally, a five-coloring of $B$ using at most two colors on $S$ would leave three colors for $A$.

## Excluding the last configuration

The order bound and the checked critical-graph catalogue give $14\le |G|\le16$. Thus $D$ has eight, nine or ten vertices. Build every connected graph of the relevant order with independence number at most two as the complement of a triangle-free graph in McKay's complete catalogue. Exclude each base containing a verified $K_6$ subdivision or a six-set with at least 14 edges, using the clique-cutset argument above. [Order bound and catalogue replay](README.md) · [McKay's catalogues](https://users.cecs.anu.edu.au/~bdm/data/graphs.html)

For each base, enumerate the neighbor sets in $D$ of $p,q,r$, with repetitions allowed. Since every terminal has degree at least five and sees the three vertices of $A$, it has at least two neighbors in $D$. Discard attachments making a six-set with at least 14 edges or already admitting a checked subdivision. For a pair of terminals the vertices missed by both must form a clique, and the vertices seen by both cannot contain a four-clique. An edge added between that pair can be routed through one vertex of $A$, so a subdivision obtained after adding it also settles that pair. The three attachment sets together must cover $D$, or the three independent terminals and an uncovered vertex would form an independent four-set. Check the degree bound at every vertex of $D$.

For each surviving triple first search on $G-A$ with all three edges of $S$ added. The three missing edges of $S$ can each use a distinct vertex of $A$. The program expands any path using an artificial edge and rechecks all 15 paths against **the original graph**. Whenever this search gives no witness, it searches the original graph directly. A second, independently written path reader validates every positive witness used to discard a case. Its tests include branch distinctness, disjoint interiors, complete coverage of branch pairs and adjacency of every consecutive pair. [Enumeration](three_separator_search.cpp) · [Independent path reader](verify_subdivision.hpp)

| Vertices in $G$ | Eligible bases $D$ | Eligible pair patterns | Final triples | Expanded and checked in $G$ | Found directly in $G$ |
|---:|---:|---:|---:|---:|---:|
| 14 | 253 | 769,274 | 704,697 | 687,079 | 17,618 |
| 15 | 351 | 514,298 | 265,887 | 262,608 | 3,279 |
| 16 | 129 | 49,066 | 16,102 | 15,937 | 165 |

All 986,686 final triples have verified subdivisions in $G$. The counts are attachment patterns and can include isomorphic graphs. This eliminates the three-vertex separator and proves the theorem.

To reproduce the check with a C++17 compiler, download the three catalogues into the current directory and run the commands below from the proof directory. [Eight-vertex catalogue](https://users.cecs.anu.edu.au/~bdm/data/graph8.g6) · [Nine-vertex catalogue](https://users.cecs.anu.edu.au/~bdm/data/graph9.g6) · [Ten-vertex catalogue](https://users.cecs.anu.edu.au/~bdm/data/graph10.g6.gz)

```sh
c++ -std=c++17 -O3 triangle_free_complements.cpp -o /tmp/hajos-complements
c++ -std=c++17 -O3 three_separator_search.cpp -o /tmp/hajos-separators
/tmp/hajos-complements 8 < graph8.g6 | /tmp/hajos-separators 8
/tmp/hajos-complements 9 < graph9.g6 | /tmp/hajos-separators 9
gzip -dc graph10.g6.gz | /tmp/hajos-complements 10 | /tmp/hajos-separators 10
```
