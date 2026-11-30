# Five-cliques in a minimum six-color counterexample

Let $G$ have the fewest vertices among graphs requiring at least six colors and having no subdivision of $K_6$. Claude proposed the following cut argument. It gives two necessary conditions.

* $G$ contains no $K_5$.
* If five vertices induce $K_5$ minus an edge, some sixth vertex has five paths to them, disjoint except at their start. This gives all the paths of a $K_6$ subdivision except the missing edge between the original five.

The argument uses the earlier [4-connectivity proof](connectivity-six.md). Whenever adding edges to a proper induced subgraph would force six colors, minimality gives a subdivision there. If the added edges have paths with disjoint interiors outside the induced subgraph, that subdivision lifts to $G$. Used edges with identical endpoints need only one path.

## A four-cut cannot contain a triangle

Suppose the two sides meet in $T\cup\{d\}$ with $T$ a triangle. Fix three distinct colors on $T$. The sets of possible colors of $d$ on the two sides are disjoint, since otherwise colorings glue. Each set is invariant under exchange of the two colors absent from $T$. Thus one side $B$ has only triangle colors available at $d$. Let $I\subseteq T$ represent those colors. On the opposite side $A$, take a five-coloring and consider recoloring $d$ alone. At least $5-\deg_A(d)$ colors are available. If $t$ is the number of neighbors of $d$ in $T$, their $t$ colors are unavailable on both sides. Hence $|I|\le\deg_A(d)-t$. In particular $d$ has at least $|I|$ interior neighbors in $A$.

There is a fan in $A$ from $d$ to $I$ avoiding $T\setminus I$. Otherwise vertex Menger gives a cut of size at most $|I|-1$ after the other triangle vertices are removed, with endpoints in $I$ eligible to be cut. An interior neighbor of $d$ survives this cut. After also removing $d$, it cannot reach any surviving member of $I$, even in the full graph, because its only possible exits from its side were through the four boundary vertices. At most three vertices in total were deleted, contrary to 4-connectivity. Adding all edges from $d$ to $I$ in $B$ now excludes every five-coloring, yet the fan lifts these edges. This proves the assertion.

## The sets cut off from the five vertices

First take a clique $Q$ of size five. An outside vertex with a five-fan to $Q$ would give the desired subdivision. Without such a fan, Menger gives a set of four vertices separating the vertex from the rest of $Q$, allowing some of $Q$ as separator vertices. Consequently every vertex outside $Q$ belongs to a nonempty set $F$ disjoint from $Q$ with $|N(F)|=4$. Here $N(F)$ is its external neighborhood. Every nonempty set disjoint from $Q$ has at least four external neighbors by 4-connectivity. The function $|N(F)|$ is submodular: count the union of the closed neighborhoods of its members, then subtract $|F|$. Two intersecting sets with four external neighbors therefore have a union of the same kind. The maximal such sets, called lobes below, partition $V(G)\setminus Q$.

Write $S_i=N(F_i)$, $A_i=S_i\cap Q$, $B_i=S_i\setminus Q$ and $a_i=|A_i|$. The triangle result gives $a_i\le2$. If two lobes $F_i,F_j$ touch, maximality gives $|N(F_i\cup F_j)|\ge5$, whence

$$
|S_i\cap F_j|+|S_j\cap F_i|+|S_i\cap S_j|\le3.
$$

Each of the first two terms is positive. Thus each boundary vertex $b\in B_i$ has just one or two neighbors in $F_i$, called its ports. If it has two, its lobe has no second vertex in $B_i$. If two vertices from one lobe lie in $B_i$, they have the same single port.

## Extending a boundary coloring

Consider a lobe $F$ in which every $b\in B$ has just one port. Prescribe any proper equality pattern on $S=A\cup B$. For each $b$ prescribed equal to a vertex $q\in A$, add an edge from its port to $q$ in $G[F\cup A]$. These edges can be routed outside $F\cup A$. Indeed, $G-A$ is $(4-a)$-connected, so the entire set $B$ has $4-a$ disjoint paths to distinct ends in $Q\setminus A$. Trim at first contact with $Q$. No path enters $F$, since all possible points of exit belong to $A$ or are already used as starts in $B$. Follow the needed paths from the ports through their $b$'s, then append the clique edge to the prescribed $q$. Their interiors are disjoint even when several paths end at one $q$. The smaller graph with the added edges therefore has a five-coloring, whose colors on the clique $A$ can be matched to the prescriptions.

For the classes containing only members of $B$, there are $m=5-a$ available colors. Each member blocks at most one of them at its port. If $j$ classes failed Hall's condition, their union would have at most $j-1$ available colors. Each class would then have at least $m-j+1$ members. This requires at least $j(m-j+1)\ge m$ vertices, whereas $|B|=m-1$. The assignment therefore extends. In particular a coloring of $G-F$ extends, which is impossible. Every lobe consequently has a two-port boundary vertex.

Draw an arc $i\to j$ when two vertices in $F_i$ touch one vertex in $F_j$. Each lobe has positive outdegree. Since contacts from distinct lobes are disjoint and an arc cannot occur in both directions,

$$
2\operatorname{indeg}(i)+\operatorname{outdeg}(i)\le |B_i|\le4 .
$$

Thus every indegree is at most one. Summing in- and outdegrees gives exactly one of each at every lobe. Now $a\le1$. Two boundary vertices $x,x'$ share one port $s$, and a third vertex $b$ has two ports $y,y'$.

If $a=0$, the fourth boundary vertex has a single port. All five colors start free. A single class cannot block all five because there are at most four distinct ports. If $j=2,3,4$ classes violated Hall, at least $j(6-j)\ge8$ port incidences would be needed, while there are five. All proper patterns extend.

If $a=1$, write $A=\{q\}$. Consider any proper pattern keeping $b$ different from $q$. To assign the color of $q$ to $x$ or $x'$, ensure $s$ differs from $q$ by adding the single routable edge $sq$ inside $G[F\cup\{q\}]$. The remaining classes use the four free colors. No single class blocks all four since there are just three possible port colors at $s,y,y'$. For $j=2,3$ a Hall failure requires $j(5-j)\ge6$ port incidences and at most four exist. Hence every such pattern extends. Every coloring of $G-F$ would have to give $b,q$ the same color. Adding $bq$ therefore forces six colors in a smaller graph; its subdivision lifts along a path through $F$. Such a path exists since every component of $F$ attaches to all of $S$ by 4-connectivity. This final contradiction excludes $Q$.

## When one edge is missing

Now $Q=T\cup\{u,u'\}$, where $T$ is a triangle and only $uu'$ is missing. If there is no five-fan from outside $Q$, the same lobe partition and port inequality apply. Every $A$ avoids triangles and is either a clique, $\{u,u'\}$, or $\{u,u',t\}$ for some $t\in T$.

With one port per vertex of $B$ and $A$ a clique, use the earlier linkage into $Q\setminus A$. If an end $u'$ is supposed to continue to $u$ (or the reverse), route this one continuation through a free triangle vertex. At least one vertex of $Q\setminus A$ is unused by the $4-a$ paths. When this detour is necessary, one incompatible endpoint is in $A$, the other is already a path end, so the unused vertex is in $T$.

When $A$ contains both $u,u'$, consider patterns giving them different colors. Add $uu'$ inside $G[F\cup A]$ to make $A$ a clique, together with the earlier port edges. The ends of the outside linkage all lie in $T\setminus A$. A spare member of that set routes $uu'$ independently. Hall's argument extends every such pattern. Thus every coloring of $G-F$ gives $u,u'$ equal colors. Adding $uu'$ on this side forces six colors, and the edge lifts through $F$. This again rules out a lobe where every port is single.

The same arc count now gives $a\le1$, and the final two cases above apply. Their contradiction proves the five-fan assertion. For the original missing pair the fan alone supplies no path between its two ends disjoint from the rest of the subdivision.
