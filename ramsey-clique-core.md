# A twelve-vertex induced subgraph rules out a six-color counterexample

**Theorem.** Suppose a finite graph has no independent set of four vertices and contains twelve vertices whose induced subgraph has no four-clique. If the graph has at least sixteen vertices, it contains a subdivision of $K_6$. On fourteen or fifteen vertices it either contains that subdivision or admits a proper five-coloring. Combined with the critical-graph catalogue through thirteen vertices, this proves the six-color case of Hajós’s conjecture for all graphs with these two properties. [Critical-graph check](README.md) · [McKay’s complete Ramsey catalogues](https://users.cecs.anu.edu.au/~bdm/data/ramsey.html)

In particular the six-color statement holds when there is no independent four-set and some two vertices intersect every four-clique. For orders at least fourteen, removing these two leaves at least twelve vertices with no four-clique. More sharply, in any minimum counterexample with independence number at most three, removing any $n-12$ vertices leaves a four-clique, where $n$ is its order. If $n=16$, every four-clique has another four-clique disjoint from it.

## Exhaustion of the extensions

Begin with all 1,449,166 graphs on twelve vertices with neither a clique nor an independent set of size four. The catalogue is complete up to isomorphism. A path finder produced a $K_6$ subdivision in 1,222,947 of them. A separate reader verified each graph edge, each pair of branch vertices and all internal disjointness. Start the extension search with the other 226,219 graphs. [Order-twelve source file](https://users.cecs.anu.edu.au/~bdm/data/r44_12.g6.gz) · [Independent path reader](verify_subdivision.hpp)

For each remaining labelled graph $B$, enumerate every possible neighborhood $N$ for one new vertex. The independence condition is exactly that $B-N$ has no independent triple. If the graph with neighborhood $N$ has a checked subdivision, all larger neighborhoods have the very same subdivision. Every other case goes to the next order. There is no isomorphism reduction between levels in this proof. The counts below therefore include repeated isomorphism types. [Extension code](extend_independence_three.cpp)

| New order | Extensions satisfying the independence bound | Direct path certificates | Covered by a previously checked subset of the new neighborhood | Remaining |
|---:|---:|---:|---:|---:|
| 13 | 230,701,283 | 10,461,363 | 219,853,764 | 386,156 |
| 14 | 584,872,081 | 18,184,612 | 566,589,609 | 97,860 |
| 15 | 223,944,875 | 3,903,147 | 220,035,845 | 5,883 |
| 16 | 20,263,269 | 191,868 | 20,071,401 | 0 |

At orders fourteen and fifteen, every remaining graph received an explicit five-coloring. The verifier checked that its color classes partitioned the vertices and that every class was independent. To pass from sixteen vertices to any larger order, take a sixteen-vertex induced subgraph containing the twelve distinguished vertices. Its subdivision remains in the original graph. [Color checks](five_coloring.hpp)

For a smaller independent cross-check, starting with the 1,184,231 thirteen-vertex Ramsey graphs gave 1,044 bases with no certificate. Adding one vertex left four labelled graphs after 1,486,647 admissible extensions. All 8,502 further extensions had path certificates. The larger twelve-vertex proof already includes the graphs covered by this check. [Thirteen-vertex independent implementation](ramsey_clique_core.cpp)

## Replay

Download the order-twelve source file linked above and run the following in this directory with Python 3 and a C++17 compiler. The replay checks the compressed catalogue’s SHA-256, every directly used subdivision, the proper colorings, and the number of records after each level. It uses temporary files and regenerates the certificates. This is a computer-assisted proof relying on the published catalogue’s completeness. [Replay script](replay_ramsey_core.py)

```sh
python3 replay_ramsey_core.py /path/to/r44_12.g6.gz
```
