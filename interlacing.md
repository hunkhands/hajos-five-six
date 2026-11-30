# Clique subdivisions in edge-critical Schrijver subgraphs

For $k=5$ and $k=6$, every graph $XG(2r+k-2,r)$ in the edge-critical family of Kaiser and Stehlík contains a subdivision of $K_k$. These graphs have chromatic number exactly $k$. They keep every edge whose two sets interlace. In fact, the subdivisions below use only these edges. [Definition of alternators and Theorem 1.1](https://home.zcu.cz/~kaisert/papers/XG.pdf) · [Paper on arXiv](https://arxiv.org/abs/2007.09204)

The vertices represent the $r$-element subsets of a cycle of length $n$ with no two consecutive positions, including the pair $n,1$. Two disjoint sets interlace when reading their $2r$ elements around the cycle alternates between them. A certificate lists the path for each unordered pair of branches. Its checker verifies that each path follows interlacing edges, that every branch pair occurs exactly once, and that all interior vertices are distinct from one another and from every branch. [Explicit paths](interlacing-witnesses.json) · [Checker](verify_interlacing.py)

For $r=1$ the graph on $k$ singleton sets is complete. For $k=5$ the certificates cover $r=2,3,4,5$. For $k=6$ they cover $r=2,3,4$. The last certificate in each list has the following extra property. Every set is of one of two types. A left set ends in $n-1$ and a right set ends in $n$. Every edge used in a path reads, in increasing order, left then right repeatedly, ending with the right set's $n$.

To increase $r$ by one, append $n+1$ to each left set and $n+2$ to each right set, on the cycle of length $n+2$. The new left set ends in $n-1,n+1$. The new right set ends in $n,n+2$ and omits 1 because its predecessor set contained $n$. Both new sets are stable. The two new entries extend the alternating order along every old path edge. Removing the two new labels recovers the old sets, so the map is injective and preserves the required disjoint path interiors. The new left and right sets end at the last two positions of the new cycle. Induction supplies the subdivision for every larger $r$.

The following command checks the seven initial certificates and the hypothesis used for induction. It also exercises twenty successive extensions at each threshold.

```sh
python3 verify_interlacing.py
```
