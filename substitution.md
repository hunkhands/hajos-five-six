# Building large graphs by substitution

Start with single vertices, disjoint unions and complete joins. A substitution takes a graph $P$ and replaces each of its vertices $i$ by a previously constructed nonempty graph $H_i$. Two bags are completely joined if their base vertices are adjacent in $P$, and anticomplete otherwise. The construction can be repeated any number of times. Both the five- and six-color assertions hold for this class when each quotient has at most **ten** vertices. The resulting graphs may have arbitrarily many vertices and arbitrarily large independent sets.

## Lifting a subdivision through a bag

Work by induction on the number of vertices, simultaneously for both thresholds. The claims through four colors follow from Dirac's theorem and its lower-order cases. Disjoint unions preserve a witness in a component. For a complete join, if a factor needs the threshold number of colors use induction inside it. Otherwise assign the two factors positive branch counts whose sum is the threshold and whose individual values do not exceed their chromatic numbers. Each factor supplies its branches and paths, and all cross pairs are edges.

For a general substitution put $w_i=\chi(H_i)$. If some bag by itself needs the threshold, use induction there. Otherwise each $H_i$ contains a subdivision of $K_{w_i}$ by the lower thresholds and induction. Replace every bag by a clique of size $w_i$. The new graph has precisely the original chromatic number. A coloring gives each bag a palette of $w_i$ colors, and conversely adjacent bags require disjoint palettes. If this replacement reduces the order, use induction on the replacement graph. Its subdivision lifts: map all clique-bag vertices to the fixed branch vertices of the internal $K_{w_i}$, replace used clique edges by their corresponding internally disjoint paths, and retain all cross-bag adjacencies. Different bags have disjoint interiors.

It remains to check expansions in which every bag is a clique. A nontrivial module is a proper vertex set of size at least two which every outside vertex sees in full or misses entirely. Any nonprime quotient factors as a substitution on smaller quotients by collapsing such a module. Repeating gives a prime top quotient, a complete join or a disjoint union. This factorization uses only smaller quotient orders. One may therefore choose a minimum counterexample, factor its top quotient, and use the preceding bag contraction at that top level. A smallest counterexample would be a clique expansion of a prime quotient in the stated range. The class is hereditary: deleting vertices just deletes them from their bags, and empty bags can be dropped.

## The finite check

Perfect quotients stay perfect when vertices are replicated as cliques. They give an actual clique whenever the chromatic threshold is reached. To identify the remaining prime quotients, the program tests for an induced odd cycle of length at least five in the quotient or its complement, using the strong perfect graph theorem. The same fact about replication also follows from that theorem directly: an induced long odd cycle or its complement cannot include two adjacent twins, and taking one vertex per bag projects that obstruction into the original quotient. [Strong perfect graph theorem](https://annals.math.princeton.edu/wp-content/uploads/annals-v164-n1-p02.pdf)

For each remaining base, enumerate every positive weight vector for which every clique of the quotient has total weight less than the threshold. Larger clique weights immediately certify the required clique. Graphs through order thirteen were covered by the [critical-graph catalogue check](README.md). A smallest counterexample has minimum degree at least $k-1$ and deleting any single vertex gives a $(k-1)$-coloring. For a remaining weight vector the program finds a coloring or decrements each bag weight in turn to test this criticality condition. The coloring search tries every allowed subset of a palette of $k-1$ colors, up to a permutation of the colors at the first bag. Every positive assignment is checked for palette size and edge compatibility. Each surviving full graph receives an explicit subdivision, checked independently against its adjacency matrix.

| Quotient order | Connected bases | Prime imperfect bases | Five-color path certificates on expansions of order 14+ | Six-color path certificates on expansions of order 14+ |
|---:|---:|---:|---:|---:|
| 5 | 21 | 1 | 0 | 0 |
| 6 | 112 | 4 | 0 | 0 |
| 7 | 853 | 78 | 0 | 94 |
| 8 | 11,117 | 2,096 | 0 | 1,565 |
| 9 | 261,080 | 92,931 | 146 | 50,144 |
| 10 | 11,716,571 | 6,530,108 | 20,997 | 2,436,793 |

Different weightings can give isomorphic expansions. At quotient order ten the six-color run examined 6,374,016,196 weight assignments, with the largest critical expansion tested having 22 vertices. These computations cover all weightings, including arbitrarily large weights by the clique observation. The replay verifies the number of connected bases produced by nauty at each order and aborts on an unresolved graph. [Enumeration and witness checking](substitution.cpp) · [Replay script](replay_substitution.py) · [nauty graph generator](https://pallini.di.uniroma1.it/)

```sh
c++ -std=c++17 -O3 substitution.cpp -o /tmp/hajos-substitution
python3 replay_substitution.py /path/to/geng /tmp/hajos-substitution 5 --through 10
python3 replay_substitution.py /path/to/geng /tmp/hajos-substitution 6 --through 10
```
