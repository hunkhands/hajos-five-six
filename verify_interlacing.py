"""Replay clique subdivisions in the interlacing subgraphs of Schrijver graphs."""

import json
from itertools import combinations
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(n, size, k, paths, extendible):
    all_vertices = {v for path in paths for v in path}
    for v in all_vertices:
        require(len(v) == size and len(set(v)) == size and tuple(sorted(v)) == v,
                "invalid subset")
        require(all(1 <= x <= n for x in v), "element outside the ground set")
        require(all((x % n) + 1 not in v for x in v), "cyclically adjacent elements")
    branches = {v for p in paths for v in (p[0], p[-1])}
    require(len(branches) == k, "incorrect number of branch sets")
    pairs = [tuple(sorted((p[0], p[-1]))) for p in paths]
    require(sorted(pairs) == list(combinations(sorted(branches), 2)),
            "missing or repeated branch pair")
    used = set(branches)
    for path in paths:
        require(len(path) >= 2 and len(set(path)) == len(path), "invalid path")
        for interior in path[1:-1]:
            require(interior not in used, "interior repeated or used as a branch")
            used.add(interior)
        for a, b in zip(path, path[1:]):
            require(not set(a).intersection(b), "sets overlap")
            ordered = sorted((x, side) for side, v in enumerate((a, b)) for x in v)
            labels = [s for _, s in ordered]
            require(all(s != labels[(i + 1) % len(labels)] for i, s in enumerate(labels)),
                    "sets do not interlace")
            if extendible:
                left, right = sorted((a, b), key=lambda v: v[-1])
                require(left[-1] == n - 1 and right[-1] == n, "incorrect final positions")
                require(left[0] < right[0], "wrong orientation at the cyclic cut")


def main():
    records = json.loads(Path(__file__).with_name("interlacing-witnesses.json").read_text())
    expected = {(k, size) for k, start in ((5, 5), (6, 4)) for size in range(2, start + 1)}
    seen = set()
    for row in records:
        k, size = row["colors"], row["size"]
        require((k, size) in expected - seen, "unexpected or duplicate case")
        seen.add((k, size))
        extendible = size == {5: 5, 6: 4}[k]
        require(row["extends"] == extendible, "wrong induction base")
        paths = [[tuple(v) for v in p] for p in row["paths"]]
        n = 2 * size + k - 2
        verify(n, size, k, paths, extendible)
        if extendible:
            for _ in range(20):
                paths = [[v + ((n + 1) if v[-1] == n - 1 else (n + 2),)
                          for v in path] for path in paths]
                n, size = n + 2, size + 1
                verify(n, size, k, paths, True)
    require(seen == expected, "missing initial size")
    print("Verified seven subdivisions, both induction bases, and twenty successive extensions of each.")


if __name__ == "__main__":
    main()
