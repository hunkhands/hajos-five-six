"""Check the six-color result for the Exoo–Goedgebeur 40-vertex graph and modifications."""

import argparse
import gzip
import hashlib
import itertools
import json
from pathlib import Path

# SHA-256 of the authors' graph6 record, excluding its terminal newline.
# https://arxiv.org/src/1805.06713v4/anc/graph_6chromatic_girth4_40v.g6
SOURCE_HASH = "79fcea36eb8338e5a6cc90e6f7ed100c7849eb3f0a25c64299388b4525c518f4"


def require(test, message):
    if not test:
        raise ValueError(message)


def source_edges(record):
    require(hashlib.sha256(record.encode("ascii")).hexdigest() == SOURCE_HASH, "wrong input graph")
    bits = "".join(f"{ord(c)-63:06b}" for c in record[1:])
    pairs = ((a, b) for b in range(40) for a in range(b))
    edges = {e for e, x in zip(pairs, bits) if x == "1"}
    require(ord(record[0])-63 == 40 and len(edges) == 210, "wrong graph size")
    require(all(not {(a,b),(a,c),(b,c)} <= edges for a,b,c in itertools.combinations(range(40),3)),
            "graph is not triangle-free")
    return edges


def subdivision(paths, edges):
    terminals = {path[i] for path in paths for i in (0, -1)}
    pairs, used = set(), set(terminals)
    needed = set()
    for path in paths:
        require(len(path) >= 2 and len(set(path)) == len(path), "not a simple path")
        ends = tuple(sorted((path[0], path[-1])))
        require(ends not in pairs and not used.intersection(path[1:-1]), "paths intersect")
        pairs.add(ends)
        used.update(path[1:-1])
        needed.update(tuple(sorted((a,b))) for a,b in zip(path, path[1:]))
    require(len(terminals) == 6 and pairs == set(itertools.combinations(sorted(terminals), 2)),
            "incorrect branch pairs")
    require(needed <= edges, "missing subdivision edge")
    return needed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", type=Path, nargs="?",
                        default=Path(__file__).with_name("exoo40.json.gz"))
    args = parser.parse_args()
    with gzip.open(args.file, "rt") as source:
        data = json.load(source)
    edges = source_edges(data["graph6"])
    valid = {}
    for a, b, col in data["colors"]:
        e = (a,b)
        require(e in edges and len(col) == 40 and all(type(c) is int and 0 <= c < 5 for c in col),
                "invalid coloring")
        require(all(col[x] != col[y] for x,y in edges if (x,y) != e), "invalid edge-deletion coloring")
        valid.setdefault(e, []).append(col)
    additions = {None} | (set(itertools.combinations(range(40),2)) - edges)
    seen = set()
    for model in data["models"]:
        f = tuple(model["add"]) or None
        require(f in additions and f not in seen, "invalid or duplicate host")
        seen.add(f)
        support = subdivision(model["paths"], edges)
        for e in support:
            require(any(f is None or col[f[0]] != col[f[1]] for col in valid.get(e, [])),
                    "a missing witness edge has no valid coloring")
    require(seen == additions, "the base graph or a single-edge extension is unverified")
    print(f"Verified {len(seen)} hosts on 40 vertices, including all {len(seen)-1} single-edge "
          "extensions. Every edge subgraph is 5-colorable or contains a K6 subdivision.")


if __name__ == "__main__":
    main()
