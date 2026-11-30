# The five- and six-color cases for rings

For either $k=5$ or $k=6$, every ring of chromatic number at least $k$ contains a subdivision of $K_k$. This uses the graph-theoretic definition of a ring from Maffray, Penev and Vušković. The argument below constructs the paths in a cyclic sequence of cliques. It establishes a special case of the open problem.

## Reduction to a cycle of cliques

A hyperhole consists of nonempty cliques $X_0,\ldots,X_{t-1}$ around a cycle of length $t\ge4$. Consecutive cliques are completely joined. Nonconsecutive cliques are anticomplete. Write $s_i=|X_i|$, $S=\sum_i s_i$, and $q=k-1$. Each ring contains an induced hyperhole of the same chromatic number. A hyperhole has chromatic number equal to the larger of its clique number and $\lceil S/\lfloor t/2\rfloor\rceil$. These are Theorem 1.2 and Lemma 1.1 of [Maffray, Penev and Vušković, *Coloring rings*](https://iuuk.mff.cuni.cz/~ipenev/rings.pdf).

If some adjacent pair of sizes sums to at least $k$, its union contains $K_k$. Assume henceforth that every such sum is at most $q$. For even $t$, disjoint adjacent pairs give $S\le qt/2$, and the chromatic number is at most $q$. Thus $t=2m+1$ with $m\ge2$. A candidate requiring at least $k$ colors must satisfy $S\ge qm+1$.

## A path construction

Take three consecutive bags in order $C,B,A$ with $a=|A|$, $b=|B|$, and $a+b=q$. Suppose that every bag on the other arc from $C$ to $A$, excluding its endpoints, has at least $a$ vertices. Choose a vertex $x$ of $C$. The $q$ vertices of $A\cup B$ form a clique, and $x$ has a direct edge to each vertex of $B$. To join $x$ to the $a$ vertices of $A$, choose $a$ distinct vertices in each intermediate bag and connect corresponding vertices consecutively along the arc, one per path. Only $x$ is shared among these paths. This gives all the edges of a subdivided $K_{q+1}$. In particular, the construction works whenever a bag of globally minimum size belongs to an adjacent pair of total size $q$, by taking that bag as $A$.

## Six colors

Here $q=5$ and $S\ge5m+1$. A size-four bag has only size-one neighbors, so the minimum-bag construction applies. A bag of size five or more is excluded by the bound on adjacent pairs. Suppose all sizes are at most three. Size-three bags are pairwise nonconsecutive, so their number $h$ is at most $m$.

If there are no size-one bags, $h\ge1$, since $S=4m+2\le5m$ when all sizes are two. Every size-three bag has size-two neighbors, giving the construction with $a=2,b=3$.

If there are $l\ge1$ size-one bags, then $S=4m+2+h-l\ge5m+1$. Consequently $l=1$ and $h=m$. The $m$ nonconsecutive size-three bags cover $2m$ distinct incident edges of the cycle. Exactly one cycle edge therefore has neither endpoint of size three. The unique size-one bag has a size-three neighbor, and the other neighbor of that size-three bag has size two. In order $C,B,A$ the sizes are $1,3,2$. Every bag on the other arc has size at least two, as required.

## Five colors

Here $q=4$ and $S\ge4m+1$. A size-three bag has size-one neighbors, giving the construction with $a=1,b=3$. All remaining sizes are one or two. The inequality for $S$ permits at most one size-one bag. When all bags have size two, the construction uses $a=b=2$. When there is one size-one bag, take it as $C$ and take its next two bags as $B,A$, both of size two. The other arc again supplies all required paths. This finishes both thresholds for all rings.

## A consequence for a larger hereditary class

The same conclusion holds in the class $\mathcal G_T$ of graphs with no induced theta, pyramid, prism, proper wheel or universal wheel. The decomposition in Theorem 2.11 of *Coloring rings* gives four possibilities. Complete graphs and rings have already been handled. A 7-hyperantihole has independence number two. In any graph with independence number at most two and chromatic number at least $k$, choose an induced subgraph $H$ minimal with chromatic number at least $k$. Removing one vertex yields a $k-1$-coloring in which each color occurs at most twice, so $H$ has at most $2k-1$ vertices. This is at most eleven for the two thresholds here, covered by the small-order Hajós results of Barát–Tóth and the subsequent extension to five vertices above the chromatic number. In the last possibility, a clique cutset splits the graph into smaller induced pieces. The chromatic number of their union is the largest chromatic number of a piece because their colors can be permuted to agree on the clique. Induction therefore supplies the required subdivision in one piece. [Small-order theorem](https://www.combinatorics.org/ojs/index.php/eljc/article/download/v21i1p57/pdf/) · [Graph class and decomposition](https://iuuk.mff.cuni.cz/~ipenev/rings.pdf)
