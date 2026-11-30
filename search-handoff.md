# Restarting the five- and six-color Hajós investigation

The site asks whether every finite simple graph needing at least five or six colors contains the corresponding complete-graph subdivision. The unrestricted statement is open. The closest bounded search in these files is the six-color problem with independence number at most three. A finished search at order 15 would decide that restricted problem. A genuine counterexample here would refute the site's joint conjecture. [Exact statement](https://lefttosolve.com/p/HajosConjecture.hajos_conjecture.variants.five_six) · [Proof of the reduction to order 15](local-degrees.md)

## The two unfinished searches

A smallest counterexample within this class is 4-connected, has exactly 15 vertices, has a four-clique in every induced set of twelve vertices, and has maximum degree at most nine. The full 14-vertex enumeration is recorded in six logs. At 15 vertices the maximum-degree-six search closed. Both maximum-degree-nine cases closed. For maximum degree seven or eight a root with a clique of nonneighbors immediately gives a six-clique. This leaves a nonadjacent pair of nonneighbors in each case. The logs below stop after generating the indicated **13-vertex** graphs. These are proper subgraphs of prospective 15-vertex cases.

| Maximum degree at order 15 | Records at order 13 | Downloadable parts |
|---|---:|---:|
| 7 | 43,164,273 | 22 |
| 8 | 31,272,545 | 16 |

Every part consists of consecutive complete graph6 lines from one canonical list. The manifest records the row range, row count, and SHA-256 of both compressed and uncompressed data for each part, plus one digest for the concatenated uncompressed list at each degree. Different parts can be assigned to different agents. A coloring or subdivision found in only some parts leaves the rest outstanding. [Manifest](frontier/manifest.json) · [Degree-seven log](experiments/one-root-15-7-pair.log) · [Degree-eight log](experiments/one-root-15-8-pair.log) · [Catalogue of neighborhoods](experiments/neighborhoods/)

Extract the full release archive into one directory. Alternatively, extract the smaller research archive and place the desired release asset (for example, `degree-7-part-01.g6.gz`) in its `frontier/` directory alongside the manifest. From the extracted root, run the following example on one degree-seven part. Use the matching degree throughout for degree eight. The example needs Python 3, a C++17 compiler and nauty's `labelg` on PATH. Use Bash and a separate work directory per part. The `&&` or error-exit checks in a batch job matter because a truncated job can otherwise resemble an empty answer. [nauty and Traces](https://pallini.di.uniroma1.it/)

```bash
set -euo pipefail
c++ -O3 -std=c++17 rooted_small.cpp -o rooted-small
work=run-degree7-part01
mkdir -p "$work"
python3 extract_frontier.py 7 1 > "$work/order13.g6"
./rooted-small 15 7 pair < "$work/order13.g6" > "$work/order14.raw"
labelg -q -fAzzzzzzzzzzzzY "$work/order14.raw" | LC_ALL=C sort -u > "$work/order14.g6"
./rooted-small 15 7 pair < "$work/order14.g6" > "$work/surviving15.g6"
wc -l "$work/surviving15.g6"
```

The uppercase labels preserve the root and mark the chosen penultimate nonneighbor so the last vertex is tested against the right partner. Per-part sorting may duplicate descendants across jobs, which costs time but retains coverage. Inspect every surviving record for both five-colorability and a valid set of fifteen internally disjoint paths. Keep each part's identifiers, exit statuses and final counts. To regenerate the search from small neighborhoods, use the original replay. [Replay from the beginning](replay_rooted_small.py) · [Rooted extension checker](rooted_small.cpp)

## Which arguments can be reused

* **Catalogue through 13 vertices.** The independent reader checks every path against its original graph6 input. The small-order implication relies on completeness of Olivier Lalonde's published catalogue. The general independence bound comes from deleting one vertex and counting the classes in a coloring. [Catalogue replay](replay_catalogue.py) · [Lean lemma](CriticalOrder.lean)
* **Colors, edge cuts and line graphs.** The five Lean files were checked with Lean 4.33.1 and mathlib at commit `0df444a360eaa60ab8c11dca51a86af692955474`. In an environment with that mathlib revision, run `lake env lean /path/to/file.lean` for each. The line-graph argument covers finite loopless multigraphs, so parallel edges are permitted in the underlying graph. Its fan, parity and lifting arguments are described in prose, with four supporting results checked in Lean. [Written proof](line-graphs.md) · [mathlib revision](https://github.com/leanprover-community/mathlib4/commit/0df444a360eaa60ab8c11dca51a86af692955474)
* **Four independent terminals forced to have four colors.** Adding two adjacent twins of degree five reduces the six-color question to two explicit subdivision tests. The reverse direction uses edge gadgets. The unresolved implication is to force at least one of those tests from the coloring constraint. The general four-terminal notes spell out when two disjoint alternating paths can be combined. [Twin construction](four-separator.md) · [Boundary tests](four-terminal-progress.md)
* **A four-clique and a triangle sharing a degree-five vertex.** The low vertices force complementary color lists on the exterior neighbors. Kempe exchanges give a two-color connection for each required choice. Six such connections must be internally disjoint to use these particular six branch vertices. Two paths can use the same vertex when their color pairs overlap. A simultaneous routing or a new branch choice is still needed. [Two original team notes](https://lefttosolve.com/api/desk/board?problem=HajosConjecture.hajos_conjecture.variants.five_six&since=638004)
* **Small separators in the five-color case.** The diamond and three-neighbor shapes in the four-terminal SAT model encode necessary coloring and routing constraints. A satisfying abstract profile still needs a graph realizing it. For a proposed noncyclable triple, the Watkins–Mesner obstruction alone does not guarantee a common two-vertex cut of the particular form needed to glue a fan. The disjoint paths through distinct pieces still require a proof. [Obstruction search](five_cut_obstructions.cpp) · [Gluing tests](cut_synthesis.cpp)

## Construction experiments and their limits

**A 17-vertex Hajós join and its images.** The root has common vertex 0 and two sets of eight other vertices, 1–8 and 9–16. Edge 1–9 is the only cross edge. Matching up zero to three nonadjacent pairs across those sets gives 1, 63, 1,519 and 17,934 labeled cases. The replay regenerates the multiset and checks an actual subdivision for each graph. A separate image search on the same root closed after 22 canonical nodes and 36 folds using smaller six-chromatic subgraphs and the checked catalogue. This accounts for arbitrary homomorphic images of this particular root. The broader chained and interleaved join walks were bounded samples. [Root](experiments/four-leaf-hajos.g6) · [Image-search log](experiments/four-leaf-image.log) · [Image search](image_search.cpp) · [Interleaved join search](interleaved_joins.cpp)

```sh
c++ -O3 -std=c++17 experiments/verify_cross_folds.cpp -o check-cross-folds
./check-cross-folds experiments/four-leaf-hajos.g6 experiments/four-leaf-cross-folds.g6
```

**Independent extensions.** The experiments adjoin an independent set with arbitrary neighborhoods to a fixed induced base. A single coloring sometimes extends to every allowed neighborhood. For other bases a SAT calculation alternates between excluding colorings and finding certified subdivisions. Repeated outside vertices with identical neighborhoods can always be given the same color, so one of each type suffices in a minimal counterexample. The Moser spindle at threshold five and its cone at threshold six both closed. Three nine-vertex bases also closed at threshold six when the search permitted three outside vertices in an obstruction. A two-vertex restriction missed obstructions. The summary line of the experimental solver counts iteration-limit cases in `unresolved` and emits local-limit failures as separate `local obstruction` lines. Read both. [Solver](independent_extensions.cpp) · [Spindle](experiments/local2-sp.log) · [Cone](experiments/local2-cone.log) · [Two-vertex log](experiments/local2-six.log) · [Three-vertex replay log](experiments/local3-6.log)

For example, the 19-vertex graph with graph6 record below occurs in the two-vertex log. Use branches 7, 8, 1, 3, 5 and 10, numbered from zero. All branch pairs are edges except 7–8, 10–7 and 10–5. The corresponding paths are 7–2–12–8, 10–4–0–7 and 10–6–15–5. Their internal vertices are distinct and avoid the branches. This graph contains a subdivision. A positive result for a local search obstruction can therefore identify a failed restriction on the search itself.

```text
RQhTVh]{Qt[WyGbWDkCN?Hw@N?Dh??
```

The independent-extension executable uses CaDiCaL 2.1.3. Once it is built, set `CADICAL_DIR` to the CaDiCaL source directory with its compiled library in `build/`. The optional final number limits outside vertices used in an obstruction. [CaDiCaL](https://github.com/arminbiere/cadical)

```sh
c++ -O3 -std=c++17 -I"$CADICAL_DIR/src" independent_extensions.cpp "$CADICAL_DIR/build/libcadical.a" -o independent-extensions
./independent-extensions 5 1000 2 < experiments/spindle.g6
./independent-extensions 6 1000 2 < experiments/cone-spindle.g6
./independent-extensions 6 1000 3 < experiments/local3-6.g6
```

**Sampled constructions.** The forced-join runs found 34 oriented equality pieces at threshold five and 206 at six in the inputs used. The chained runs logged 1,246,077 and 1,365,020 examined graphs respectively, with possible repetitions. The sampled low-tree runs cover 726 base records for shape T211 at five, and 810 for each of T2c and T311 at six. They only cover the recorded bases and the constraints of that construction. The logs and graph6 inputs preserve the positive examples and run totals. [Graph inputs and logs](experiments/) · [Clique-extension program and parameters](clique_extensions.cpp)
