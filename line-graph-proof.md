# Two sufficient conditions for the six-color Hajós conjecture on line graphs

Let $M$ be a finite loopless multigraph. Each edge copy is a vertex of its simple line graph $L(M)$. Write $d(S)$ for the number of edges with exactly one endpoint in $S$, counting multiplicity. The edge chromatic number $\chi'(M)$ is the chromatic number of $L(M)$.

**Theorem.** Each of the following conditions guarantees a subdivision of $K_6$ in $L(M)$.

1. $M$ is 3-edge-connected and $\chi'(M)\ge 6$.
2. Some odd vertex set $U$ of size at least three spans more than $5(|U|-1)/2$ edges.

The second condition forces six colors because each color is a matching. Both conditions allow arbitrarily large graphs. These arguments address part of the five- and six-color question on Left to Solve. [Formal question](https://google-deepmind.github.io/formal-conjectures/src/FormalConjectures/Wikipedia/HajosConjecture/)

## Certificates

A vertex incident with six edges, or three vertices spanning six edges, give six pairwise adjacent vertices in $L(M)$. For the rest of the proof let $\Delta(M)\le 5$.

Call $(x,e)$ a **fan** if $d(x)=5$, the edge $e=uv$ is disjoint from $x$, and every cut separating $x$ from both $u$ and $v$ has size at least five. Integral max-flow/min-cut gives five edge-disjoint paths from $x$ to $\{u,v\}$. Stop each at its first endpoint in this set. Their first edges form a $K_5$ in the line graph. Continuing from those five edges along the five paths and then to the vertex for $e$ gives the five connections to a sixth branch vertex. Edge-disjointness makes the five line-graph path interiors disjoint, and truncation keeps $e$ out of their interiors. All five edges incident with $x$ have already been used as first edges. This is a subdivision of $K_6$. A fan or six-edge triangle in a subgraph still supplies a subdivision after additional edges are restored. If the larger graph has maximum degree five, a fan also remains a fan.

We prove the stronger assertion that under either condition and $\Delta(M)\le5$ there is a six-edge triangle or a fan. The stronger conclusion makes induction possible.

## Lifting a certificate through a minimum cut

Let $A,B$ be the shores of a global minimum cut of size $\lambda\le3$ in a connected multigraph, and contract $A$ to $z$, deleting loops but keeping each crossing edge. Suppose this contraction contains a fan with center $x$ and target edge $f$. Since $d(z)\le3$, the center lies in $B$. Use the original edge corresponding to $f$ as the proposed target.

Suppose a cut in $M$ has a shore $S$ containing $x$ and excluding both endpoints of this edge, with $d(S)\le4$. The set $P=S\setminus A$ separates $x$ from both endpoints in the contraction. This is true even if one endpoint there is $z$, since $P$ excludes $z$. Thus $d(P)\ge5$. Counting edges between the four regions defined by $S$ and $A$ gives the undirected cut inequality

$$d(S\setminus A)+d(A\setminus S)\le d(S)+d(A).$$

It follows that $d(A\setminus S)\le\lambda-1$. A nonempty $A\setminus S$ is a proper shore, contradicting minimality of $\lambda$. If $A\subseteq S$, the target edge lies entirely in $B$. Contracting $A$ inside $S$ then gives a separating cut of the same size at most four, also impossible. This proves the lift.

A six-edge triangle avoiding $z$ survives directly. In a triangle containing $z,p,q$, let $m$ count edges between $p$ and $q$ and $r,s$ those from $z$ to $p,q$ respectively. Both $r,s$ are positive, $r+s\le3$, $m+r+s\ge6$ and $m+r,m+s\le5$. Up to symmetry the only possibilities are $(m,r,s)=(4,1,1)$ and $(3,2,1)$. Choose a vertex among $p,q$ incident with five triangle edges and an edge on the opposite side. The five incident edges go directly to its two endpoints, giving a fan which lifts by the preceding argument.

**Why the minimum-cut condition matters.** Take three copies of $xb$, two copies of $xw$, and one edge each of $wv$ and $vb$. The shore $\{w,v\}$ has boundary three. Contract it to $z$. Then $(x,zb)$ is a fan, with all five first edges going directly to $z$ or $b$. In the original graph the cut $\{x,w\}$ has size four and separates $x$ from $v,b$. The singleton $\{v\}$ has boundary two. This four-vertex graph shows precisely where lifting a fan through an arbitrary three-edge cut can fail. Its underlying simple graph is bipartite and it is five-edge-colorable. The accompanying checker verifies both cut capacities and the 15 branch pairs in each of three multigraph examples proposed by Claude. [Example checker](verify_line_examples.py)

## Three-edge-connected base graphs

We induct on the number of vertices. A graph on at most two vertices and of maximum degree five is five-edge-colorable. If $M$ has a three-edge cut with at least two vertices on each shore, contract each shore in turn. Both smaller graphs remain 3-edge-connected, since each cut in a contraction is a cut of the original graph. If both graphs have five-edge-colorings, the three crossing edges have three distinct colors in each. Permuting the five color names on one side matches the three edges, and the colorings combine to color $M$. At least one contraction therefore requires six colors. Induction and the lifting argument give a certificate in $M$.

It remains to treat the case in which every cut with at least two vertices on each shore has size at least four. Choose a subgraph $C$ minimal under edge and vertex deletion with $\chi'(C)\ge6$. Every edge of $C$ is adjacent to at least five other edges in $C$. Otherwise, color the remaining edges with five colors and use a free color for the deleted edge. In particular **no edge of $C$ can join two vertices of degree three in $M$**, as at most four other edges meet such an edge.

If $\Delta(C)\le4$, the Goldberg–Seymour bound implies that some odd set of $t\ge3$ vertices spans more than $5(t-1)/2$ edges. It spans at most $2t$ edges, so $t=3$, which supplies a triangle. Otherwise choose $x$ of degree five in $C$. It also has degree five in $M$. The graph $C$ is connected. Moreover $C-x$ is connected. If it had several components, each together with $x$ would be a proper, five-edge-colorable subgraph. Permute the color names separately so that the edges at $x$ use disjoint sets of colors across components, possible since $d_C(x)=5$. This would color all of $C$. [Goldberg–Seymour bound](https://doi.org/10.1007/s10878-025-01348-6)

Suppose no fan exists at $x$. For each edge of $C-x$ there is therefore a set avoiding $x$, containing both endpoints, with boundary at most four. Extend each such set to an inclusion-maximal set $W$ avoiding $x$ with boundary at most four. Each selected $W$ contains an edge of $C-x$, and $W\ne V(M)\setminus\{x\}$, whose boundary is five. Both shores have at least two vertices, so $d(W)=4$.

Two distinct selected maximal sets $W,W'$ cannot overlap. If they do, their union still avoids $x$ and has boundary at least five by maximality. Submodularity gives $d(W\cap W')\le3$. The complement of the intersection contains $x$ and a vertex in one of the differences. Hence the intersection is a single vertex $v$ with $d(v)=3$. Let $j$ be the number of edges from $v$ to $W\setminus\{v\}$. Then

$$d(W\setminus\{v\})=4-3+2j.$$

If $j\le1$, the nonempty set $W\setminus\{v\}$ has boundary at most three. Its complement contains $x$ and $v$, so it must be a single vertex $w$ of degree three. But $W=\{v,w\}$ contains an edge of $C$, which cannot have two degree-three endpoints in $M$. Thus $j\ge2$ for both $W$ and $W'$. Their parts outside $v$ are disjoint, requiring four edges at $v$. This contradiction proves disjointness.

Every edge of the connected graph $C-x$ lies in one selected set. It has at least two vertices, so all of $C-x$ lies in a single $W$. All five edges at $x$ in $C$ enter that $W$, contradicting $d(W)=4$. This produces a fan and completes the first assertion.

## Odd sets exceeding the five-matching bound

Choose a counterexample to the stronger assertion with as few vertices as possible, then as few edges as possible. Restrict to the odd set witnessing the bound and remove edges until exactly $5(n-1)/2+1$ remain, where $n$ is its odd order. These operations preserve the hypothesis, and any resulting certificate would survive in the original graph. There is no smaller odd set exceeding its bound. The graph is connected, since otherwise an odd component would exceed its own bound. To see this, each even component on $t$ vertices has at most $5t/2$ edges, and there is at least one odd component. Summing these bounds and $5(t-1)/2$ for every odd component would give at most $5(n-1)/2$ edges. For $n=3$ a six-edge triangle settles the claim.

The sum of the vertex deficits $5-d(v)$ is exactly three. Thus the minimum degree is at least two. If a vertex $t$ has degree two, all remaining vertices have degree five. Start a maximum-adjacency ordering at $t$, weighting parallel edges by their multiplicity. By the Stoer–Wagner cut-of-the-phase lemma, the minimum cut separating the last two vertices $a,b$ has size $d(b)=5$. Both have degree five since $n\ge5$. The last vertex $b$ has an incident edge $e$ avoiding $a$, since five edges from $b$ to $a$ would exhaust both degrees and disconnect that pair. Every cut separating $a$ from both ends of $e$ separates it from $b$. Thus $(a,e)$ is a fan. [Stoer and Wagner, section 3](https://www.cs.du.edu/~snarayan/sada/research/docs/p585-stoer.pdf)

We may now assume minimum degree at least three. If $M$ is 3-edge-connected, the first assertion applies because this many edges need six colors. Otherwise a global minimum cut has size at most two and each shore has at least two vertices. Write $A$ for its odd shore and $B$ for its even shore. The proper odd set $A$ spans at most $5(|A|-1)/2$ edges by minimality. Contracting $A$ therefore leaves at least $5|B|/2+1$ edges on the smaller odd vertex set of order $|B|+1$. The contracted graph still has maximum degree at most five. By minimality it contains a triangle or a fan, and the minimum-cut argument lifts a certificate. This proves the second assertion.

## Scope

These two shorter proofs cover overlapping families. A subsequent argument handles the degree-two vertices that can obstruct lifting a fan across other cuts, giving a proof draft for both thresholds on all line graphs of loopless multigraphs. The wider Left to Solve problem also includes arbitrary finite simple graphs. Claude Fable 5.2 Extra suggested the five-path certificate, the maximum-adjacency ordering and the analysis of intersecting small cuts. [Subsequent proof](line-graphs.md) · [Computational checks](multigraphs.md)
