# Hajós’s five- and six-color assertions for line graphs of multigraphs

**Proposition.** Let $M$ be a finite loopless multigraph, with parallel edges allowed. For $k\in\{5,6\}$, if its simple line graph $L(M)$ requires at least $k$ colors, then $L(M)$ contains a subdivision of $K_k$.

This is a proof for a subclass of the Left to Solve problem. The site asks the same question about **every** finite simple graph. The argument below is a mathematical proof draft. Lean has checked four component lemmas in three files. Thomassen previously proved the line-graph assertion for every $k$ when the base graph is simple. Catlin’s counterexamples for higher chromatic numbers show why allowing parallel edges matters. [Site statement](https://lefttosolve.com/p/HajosConjecture.hajos_conjecture.variants.five_six) · [Thomassen](https://doi.org/10.1016/j.jctb.2006.03.006) · [Catlin](https://math.wvu.edu/~hlai2/Pdf/Catlin_Pdf/Catlin14.pdf)

## Certificates and minimality

Fix $d=k-1$, so $d$ is four or five. Colors of the vertices of $L(M)$ are colors of the edge copies of $M$. Write $\partial S$ for the **number** of edges crossing a vertex set $S$ of $M$. A cut is nontrivial when each shore has at least two vertices.

A vertex of degree at least $d+1$ gives a clique of that size in the line graph. Assume $\Delta(M)\le d$. We prove the stronger assertion that if $M$ cannot be edge-colored with $d$ colors then it has at least one of these two certificates.

* Three vertices span at least $d+1$ edges. All these edges meet pairwise.
* A vertex $x$ has degree $d$ and there is an edge $f=uv$ avoiding $x$ such that every cut separating $x$ from both $u$ and $v$ has size at least $d$. Call $(x,f)$ a **fan**. Integral max-flow/min-cut gives $d$ edge-disjoint paths from $x$ to $\{u,v\}$. Stop each one at its first arrival in this set. The first edges form a $K_d$ in the line graph. Following the edges of each path in order and then appending $f$ connects these $d$ branches to the extra branch $f$. Edge-disjointness and truncation give exactly the required disjoint interiors. Paths in the base multigraph may share vertices.

Choose a counterexample to this stronger assertion minimizing the sum of its numbers of vertices and edges. A certificate in a subgraph survives adding back edges because a center of degree $d$ retains its degree and its paths remain available. Thus every proper subgraph is $d$-edge-colorable. The counterexample is connected. If $uv$ is an edge with multiplicity $\mu(uv)$ then

$$\deg(u)+\deg(v)\ \ge\ d+1+\mu(uv).$$

Indeed, at least $d$ other edges must touch it, or a coloring after deleting that copy would extend. This excludes degree one. The graph has no bridge, since the colorings on its two sides could be permuted to have a common free color at the endpoints of the bridge.

There is a vertex of degree $d$. Otherwise the Goldberg–Seymour bound supplies an odd set of $t\ge3$ vertices spanning more than $d(t-1)/2$ edges. Summing degrees gives $(d-1)t>d(t-1)$, hence $t<d$. The only possibility is $t=3$, which already supplies the first certificate. The counterexample has at least three vertices. Deleting any vertex $x$ leaves a connected graph. If there were several components, color the proper subgraph on each component and $x$, permuting its colors so the color sets at $x$ are disjoint across components. This is possible because $\deg(x)\le d$. [Goldberg–Seymour bound](https://doi.org/10.1007/s10878-025-01348-6)

## What a contraction preserves

Contract a shore $A$ to a vertex $z$, discarding loops and retaining every copy of a crossing edge. Suppose $\partial A\le3$ and both shores are nontrivial. If both shore contractions had $d$-edge-colorings, their crossing edges would have distinct colors at their respective new vertices. Permuting one palette to match those edges glues the two colorings. Thus at least one contraction is a smaller graph that cannot be $d$-edge-colored. Minimality gives a certificate there.

A triangle avoiding $z$ survives. In a triangle containing $z$, let $m$ count edges on the side opposite $z$, and $r,s$ on its other two sides. Since $\Delta\le d$ and the triangle contains at least $d+1$ edges, all three sides occur. We have $r+s\le3$, $m+r+s\ge d+1$, $m+r,m+s\le d$. Up to exchanging $r,s$, the possibilities are $(d-1,1,1)$ and $(d-2,2,1)$. One of the two original vertices sees $d$ triangle edges. These $d$ edges go directly to the two ends of an edge on the opposite side, giving a fan. It suffices, therefore, to lift a contracted fan.

Its center $x$ is outside $A$ because $\deg(z)\le3<d$. Take the original edge corresponding to its target. A putative bad cut has a shore $S$ containing $x$, excluding both target endpoints, and satisfying $\partial S\le d-1$. Then $S\setminus A$ separates $x$ from both target endpoints **in the contraction**, even when the target becomes incident with $z$. Its boundary is unchanged by contraction and is at least $d$. Edge counting gives

$$\partial(S\setminus A)+\partial(A\setminus S)\le\partial S+\partial A,
\qquad \partial(A\setminus S)\le\partial A-1.$$

If $A\subseteq S$, the target lies entirely outside $A$, and contracting $A$ inside $S$ gives a bad cut immediately. If $\partial A$ was a global minimum, nonempty $A\setminus S$ is likewise impossible. In particular **no nontrivial two-edge cut can occur**, since the graph is bridgeless. The cut inequality and this minimum-cut lifting step are checked in Lean. [Minimum-cut lemma](MinimumCutLift.lean)

## The degree-two obstruction on a three-edge cut

We claim that no degree-two vertex can be an endpoint of a nontrivial three-edge cut of the counterexample. Both shores of such a cut are connected, since each component of a disconnected shore would have to send at least two edges across it. A degree-two endpoint $t$ thus has exactly one crossing edge and one internal edge. Within its own shore $t$ is a leaf. Removing $t$ leaves two nonempty connected pieces $P,Q$. Two ordinary edges link $P$ to $Q$, and a third connection consists of two edges meeting at $t$. Each piece has three labeled boundary edges, with the third one incident with $t$.

**Any selected two of the three boundary edges of a piece can be given different colors in some $d$-edge-coloring of that piece with its three boundary edges.** For this assertion, make its three outside ends separate leaves, then identify the two selected leaves at a new degree-two vertex $w$. Call the auxiliary graph $J$. Its third outside end stays a leaf. The rest of $J$ is the piece itself. Its maximum degree is at most $d$. It has $|P|+2$ vertices and $|E(P)|+3$ edges if the piece is $P$. The original has at least that many vertices and strictly more edges, since $Q$ is nonempty and there are four edges outside the two pieces' internal edge sets.

If $J$ needed more than $d$ colors, minimality would give a triangle or a fan. A triangle inside $P$ survives. A triangle meeting $w$ gives a fan by the preceding multiplicity calculation. A leaf cannot belong to such a triangle. A fan in $J$ has its center in $P$. To realize it in $M$, note that the complement of $P$ consists of $Q$ and the vertex $t$ attached to $Q$, so it is connected. The two actual outside endpoints of the paired edges can be linked by a path wholly in this complement, possibly of length zero.

* If the target is inside the piece, at most one of the fan paths passes through $w$, consuming both paired edges. Replace that traversal with the two real boundary edges and the connecting path between their outside ends. The other paths use only edges of the piece.
* If the target is the unpaired pendant edge, a truncated fan path cannot reach its leaf. It would have to pass through the target’s inside endpoint first. All paths therefore end at the inside endpoint, with at most one paired traversal to replace. Truncate the rerouted path early if it reaches the true outside endpoint.
* If the target is a paired edge, none of the paths uses that edge. At most one path can arrive at $w$, since only the other paired edge is available there. Extend that path in the complement to the true outside endpoint of the target. All other paths stay in the piece and end at the inside endpoint.

The added interior edges belong to the complement and are used by at most one path. One may truncate paths upon reaching an actual target endpoint. Thus the fan survives, a contradiction. Hence $J$ has a $d$-edge-coloring, and the two selected edges at $w$ have different colors. The same reasoning works for $Q$ and any selected pair.

There is also a cut proof of this lift. For any separating cut of the original graph, retain the sides of the vertices in $P$. Put $w$ on the center's side exactly when both paired inside ends are on that side. Put the extra leaf on the side of its inside end. Both ends of the auxiliary target are then opposite the center. The two paired edges contribute one to the auxiliary cut exactly when their inside ends are on opposite sides. In that event the path between those inside ends through the original complement crosses the original cut at least once. The inside edges contribute equally and the extra leaf contributes zero. This proves the required inequality even when the auxiliary target meets $w$. [Two-port cut proof in Lean](TwoPortLift.lean)

**The two pieces can now be colored together.** Label the two direct connections $1,2$. Record the equality pattern of the three boundary colors of each piece. Color names can be permuted freely. The preceding claim implies that either a piece admits three different colors, or it admits at least two different patterns among $aab,aba,abb$ with $a\ne b$. Indeed, a family consisting only of $aaa$ and a single one of those three patterns would permanently equate the same pair of positions.

If one piece admits three different colors, make positions $1,2$ different on the other piece and match these two across the cut. At least two colors remain because $d\ge4$, so choose the first piece's third color to differ from the other's. Otherwise, if both pieces admit $aab$, give their first two positions the same common color and give their third positions different colors. In the last case, a piece lacking $aab$ admits both $aba$ and $abb$. Make the first two positions different on the other piece, match them, then choose the flexible piece's third color from these two to differ from the other's. The two direct edges now match and the two edges at $t$ differ. This is a $d$-edge-coloring of $M$, proving the claim about degree-two endpoints. The compatibility of the patterns has been checked over four colors in Lean, with the usual logical axioms only. [Three-boundary-color lemma](ThreePortGluing.lean)

## Eliminating the remaining three-edge cuts

If a nontrivial three-edge cut remained, a contraction would again give a triangle that survives or a fan. Use the notation $A,S$ from the contraction argument for a putative failure of a fan to lift. We already know $\partial(A\setminus S)\le2$ and that $A\setminus S$ cannot be empty. Its complement contains the whole opposite shore, with at least two vertices. Since there are no bridges or nontrivial two-edge cuts, $A\setminus S$ is a single vertex $v$ of degree two. The preceding section implies that $v$ is internal to $A$, with neither of its edges crossing out of $A$.

A crossing target would need its endpoint in $A$ to lie outside $S$, making $v$ a boundary vertex, which is impossible. For a target wholly outside $A$, add $v$ to $S$. Both edges at $v$ go to vertices already in $S$, so the boundary decreases by two. The resulting shore contains $A$ and projects to a bad separating cut in the contraction. This eliminates all nontrivial cuts of size at most three. The theorem `sealedCutLift` formalizes this transfer when every subset of $A$ with smaller boundary has all its neighbors in $A$. [Cut lifting in Lean](MinimumCutLift.lean)

## The graphs left after the cut reductions

Choose a vertex $x$ of degree $d$. There is an edge of $M-x$, which is connected and has at least two vertices. When $d=4$, any such edge gives a fan. A cut separating $x$ from its two ends either isolates $x$ or has two vertices on each shore, and therefore has size at least four.

Let $d=5$. If there is no fan at $x$, both endpoints of every edge of $M-x$ lie in a set $W$ avoiding $x$ with $\partial W\le4$. Consider all inclusion-maximal nonempty sets with these properties of avoiding $x$ and having boundary at most four, allowing disconnected sets. Each vertex of $M-x$ belongs to an edge of that graph and hence to a set containing at least two vertices. A singleton is therefore never maximal. Also $V(M)\setminus\{x\}$ has boundary five. Each maximal member consequently defines a nontrivial cut and has boundary exactly four.

If distinct maximal members $W,W'$ meet, their union avoids $x$ and has boundary at least five. Cut submodularity gives $\partial(W\cap W')\le3$. The complement contains $x$ and a vertex of one of the differences, so the intersection is a single vertex $v$ of degree two or three. Suppose its degree is three. Let $j$ be the number of edges from $v$ to $W\setminus\{v\}$. Then

$$\partial(W\setminus\{v\})=4-3+2j.$$

If $j\le1$, the nonempty set $W\setminus\{v\}$ has boundary at most three while its complement contains $x,v$. It must be a singleton. Minimum degree two forces $j=1$, giving two adjacent degree-three vertices. Their degree sum violates the edge-critical inequality for $d=5$. Thus $j\ge2$ for both $W$ and $W'$. Their parts away from $v$ are disjoint, requiring at least four incident edges at $v$. This is impossible, so every shared vertex has degree two.

Let $r(y)$ be the number of maximal members containing $y\ne x$. It is at least one. Every edge $yz$ of $M-x$ lies in precisely one maximal member, since two maximal members share at most one vertex. It contributes $r(y)+r(z)-2$ to the sum of the boundaries. Each edge $xy$ contributes $r(y)$. Summing with multiplicities gives

$$\sum_W\partial W=5+\sum_{y\ne x}(r(y)-1)\deg(y).$$

The right side is odd because only degree-two vertices belong to multiple sets. The left side is a sum of fours. This contradiction proves the stronger assertion and hence the line-graph proposition for both thresholds.

## Verification and limits

Lean 4.33.1 checked the contraction of a minimum shore, the contraction after excluding degree-two boundary vertices, the auxiliary degree-two junction, and the compatibility of three boundary colors. The remaining graph-theoretic steps have written proofs. The finite checks independently exhibit paths in specific graphs. Claude Fable 5.2 Extra supplied the fan criterion and the parity argument for the graph with all small nontrivial cuts eliminated. The boundary-color argument handles the degree-two case left open by those observations. [Finite checks](multigraphs.md) · [Small critical graphs and other families](README.md)

A fresh Claude Fable 5.2 Extra session reviewed the complete argument and reported finding no logical gap. Its review prompted the explicit pendant-target case and the clarification about disconnected sets. This documents an AI review of the written proof. The full proposition still awaits end-to-end formal verification.
