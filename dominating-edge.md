# A dominating, chromatically critical edge gives a five-branch subdivision

**Theorem.** Let $xy$ be an edge of a finite simple graph $G$. Suppose every other vertex is adjacent to at least one of $x,y$, and $G-\{x,y\}$ is three-colorable. Then $G$ is four-colorable or contains a subdivision of $K_5$. In particular, every five-chromatic graph with a dominating edge whose deletion makes it four-colorable contains a subdivision of $K_5$. This applies to every five-edge-critical graph with a dominating edge. No bound on the order of the graph is required.

For the corollary, in a four-coloring of $G-xy$ the vertices $x,y$ must have the same color, since otherwise that coloring already colors $G$. Domination then leaves only the other three colors on $G-\{x,y\}$.

## Three common neighbors in a block

Write $W=G-\{x,y\}$ and $Z=N(x)\cap N(y)$. In any 2-connected subgraph $B$ of $W$ containing three vertices $z_1,z_2,z_3$ of $Z$, one can construct a subdivision of $K_5$. In fact it suffices that all but at most one vertex of $B$ are adjacent to $x$ or $y$.

Choose a cycle through $z_1,z_2$, which exists by 2-connectivity. If some cycle contains all three, keep the three arcs of that cycle between consecutive marked vertices. Take $x,y,z_1,z_2,z_3$ as branches, add their six incidence edges to the two apices and the edge $xy$.

Otherwise, $z_3$ lies outside the chosen cycle. By the two-fan form of Menger’s theorem, two paths from $z_3$ meet the cycle at distinct vertices $a,b$, and are internally disjoint from each other and from the cycle. There are now three internally disjoint $a$–$b$ paths. One contains $z_3$. The other two must contain $z_1$ and $z_2$ strictly in their respective interiors. If a cycle arc from $a$ to $b$ contained both, taking it together with the path through $z_3$ would yield a cycle through all three.

At least one of $a,b$ has a neighbor among $x,y$. Relabel so that $ax$ is an edge. Take **$x,y,a,z_1,z_2$** as the five branches. The edges $xy,xa,xz_1,xz_2,yz_1,yz_2$ serve six pairs. The initial portions of the first two strands serve $az_1,az_2$. Route $ay$ along the third strand from $a$ to $z_3$ and then to $y$. Route $z_1z_2$ along the terminal portions of the first two strands, meeting at $b$. These ten paths have disjoint interiors. This second choice of branches is what resolves the obstruction to a common cycle.

## The coloring and the separations

If $|Z|\le 2$, start with any three-coloring of $W$. Choose one of its three color classes disjoint from $Z$. Reserve colors 1 and 2 for $x$ and $y$. Color the two other classes 3 and 4. In the selected independent class, each vertex can use 1 or 2 because it misses at least one of $x,y$. This part also works when some vertices are adjacent to neither endpoint.

It remains to handle a disconnected $W$ or its cut vertices. Argue by induction on $|W|$, assuming the graph contains no subdivision of $K_5$. The case $|W|\le2$ follows from the preceding coloring. If $W$ is disconnected, apply induction to each component together with $x,y$, permute colors to agree on $x,y$, and combine. If $W$ is 2-connected, three common neighbors in its block give a subdivision, so the coloring applies.

Now let $t$ be a cut vertex of connected $W$. If $t$ sees both $x$ and $y$, the graphs on each component of $W-t$ together with $x,y,t$ share the triangle $xyt$. Induction gives four-colorings which can be permuted to agree on the triangle. Otherwise exchange $x,y$ so that $t$ sees $x$ only. If a component $C$ of $W-t$ has no neighbor of $y$, color $G-C$ by induction. The graph on $C\cup\{t\}$ is three-colorable, and can use the three colors other than the color of $x$, permuted to match the existing color on $t$. This gives a proper coloring of the union.

In the remaining case every component of $W-t$ contains a neighbor of $y$. For each such component $C$ take the smaller graph on $C\cup\{t,x,y\}$ and add $ty$. In the original graph that extra edge can be routed from $t$ to $y$ through a different component of $W-t$. A subdivision in the smaller augmented graph would therefore lift to the original, with the replacement path disjoint from everything else. The augmented graph still has a dominating $xy$ and three-colorable remainder. Apply induction and glue the colorings along the common triangle $xyt$. This finishes the proof.

## What the result covers

In a smallest five-color counterexample, tie-breaking by fewest edges makes every edge chromatically critical. The theorem therefore excludes a dominating edge there. A general connected branch set in a dominating-minor model can have many vertices and need not dominate the entire graph. The recent dominating-minor theorem therefore leaves cases beyond the present argument. [Girão et al., *The Dominating 4-Colour Theorem*](https://arxiv.org/abs/2605.10112)

Claude supplied the three-color gluing observation and a seven-vertex obstruction to finding a cycle through three common neighbors. We subsequently obtained the theorem independently, including the same cut-vertex induction. The argument above uses a three-strand graph. Claude's alternative chooses a cycle through two common neighbors and attaches the third to a point of the cycle distinct from both. A fan from the third vertex proves that such a choice always exists, as in the three-strand argument. [Independent check of Claude's obstruction](verify_common_neighbors.py)

## A clique in place of the edge

The same proof works for both thresholds in the question. Let $Q$ be a clique of size $s\ge1$. Assume $W=G-Q$ is three-colorable and every vertex of $W$ misses at most one vertex of $Q$. Then $G$ is $(s+2)$-colorable or has a subdivision of $K_{s+3}$. In particular $s=3$ gives a six-color theorem with a triangle in place of the dominating edge.

Here are all changes to the proof. Give the vertices of $Q$ distinct colors and reserve two extra colors. If at most two vertices of $W$ see all of $Q$, choose a color class of the three-coloring missing those vertices. Each member of this independent class uses a color of a clique vertex it misses. The other two classes use the two reserved colors. A cycle through three common neighbors gives three additional branches joined to the whole clique. For the three-strand case take $Q,a,z_1,z_2$ as branches. The vertex $a$ has at most one missing clique incidence, which can be routed through $z_3$. The remaining paths are the same portions of the three strands as before.

For a cut vertex $t$ of $W$, glue directly on $Q\cup\{t\}$ when it is a clique. Otherwise $t$ misses just one $q\in Q$. A component with no neighbor of $q$ can be colored, together with $t$, using the color of $q$ and the two spare colors. Those three include the color already assigned to $t$. If every component has a neighbor of $q$, add $tq$ to each smaller piece, lift it through another component and glue as before. The case $s=1$ recovers the four-color implication for an ordinary vertex-critical graph.

There is also a local strengthening for $s=2$ without assuming $W$ three-colorable. Suppose $W$ is 3-connected and $x,y$ have two common neighbors in $W$. If they have three, the block argument applies. If there are precisely two and both exclusive neighborhoods are nonempty, deleting the common pair leaves a connected graph, so some edge $ab$ joins an $x$-only vertex $a$ to a $y$-only vertex $b$. In $W-b$ temporarily add the incidence $ay$. Its two old common neighbors and $a$ lie in the same 2-connected graph. The subdivision proved above lifts by replacing $ay$ with $aby$. If an exclusive neighborhood is empty, one endpoint of $xy$ is universal. Whenever the graph needs five colors its neighborhood then needs four, and Dirac's four-color case supplies the required subdivision there.

Lean checks the four-color construction from a three-color assignment and a color absent from the common neighborhood. An independent finite check on all 12,346 graphs on eight vertices tested 39,523,464 attachments with three-colorable remainder, and verified a four-coloring or a five-branch subdivision in every case. It also checked 31,911,040 attachments for the stronger block lemma with one vertex adjacent to neither endpoint. The general theorem above uses the unbounded argument. [Lean coloring lemma](DominatingEdgeColoring.lean) · [Independent finite check](check_dominating_edge.cpp)
