"""Verify proposed subdivisions, obstructed cuts, and a five-edge-colorable stress case."""

from itertools import combinations


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify_subdivision(edges, branches, detours):
    branches = set(branches)
    require(len(branches) == 6, "expected six branch edges")
    paths = {frozenset((p[0], p[-1])): p for p in detours}
    require(len(paths) == len(detours), "duplicate path")
    used = set()
    for a, b in combinations(sorted(branches), 2):
        path = paths.pop(frozenset((a, b)), [a, b])
        require(len(set(path)) == len(path), "repeated edge in a path")
        for e, f in zip(path, path[1:]):
            require(set(edges[e]) & set(edges[f]), "nonadjacent edges in a path")
        interior = set(path[1:-1])
        require(not interior.intersection(used | branches), "shared interior")
        used.update(interior)
    require(not paths, "path between vertices outside the six branches")


def petersen():
    edges = {}
    for i in range(5):
        a, b = f"a{i}", f"b{i}"
        edges[f"o{i}"] = a, f"a{(i + 1) % 5}"
        edges[f"n{i}"] = b, f"b{(i + 2) % 5}"
        for j in (1, 2, 3):
            edges[f"s{i}.{j}"] = a, b
    verify_subdivision(
        edges, ["s0.1", "s0.2", "s0.3", "o0", "o4", "n0"],
        [["n0", "s2.1", "o1", "o0"], ["n0", "n3", "s3.1", "o3", "o4"]],
    )


def small_examples():
    # A and B denote the primed vertices in the second example.
    edges = {"ac": "ac", "bc": "bc", "Ac": "Ac", "Bc": "Bc", "aA": "aA"}
    for i in (1, 2, 3):
        edges[f"ab{i}"] = "ab"
        edges[f"AB{i}"] = "AB"
    verify_subdivision(edges, ["ab1", "ab2", "ab3", "ac", "aA", "bc"], [["bc", "Ac", "aA"]])

    edges = {"ac": "ac", "bd": "bd", "ab": "ab", "ua": "ua", "ub": "ub"}
    for pair in ("cd", "bc", "ad"):
        for i in (1, 2):
            edges[f"{pair}{i}"] = pair
    verify_subdivision(
        edges, ["cd1", "cd2", "ac", "bc1", "bc2", "ad1"],
        [["ad1", "ab", "bc1"], ["ad1", "bd", "bc2"]],
    )


def min_target_cut(edges, center, target):
    vertices = set().union(*map(set, edges))
    available = sorted(vertices - {center} - set(target))
    return min(sum((a in shore) != (b in shore) for a, b in edges)
               for size in range(len(available) + 1)
               for extra in combinations(available, size)
               for shore in [{center, *extra}])


def nonminimum_cut():
    # A = {w,v}. In the contraction the target bz is opposite x in a
    # six-edge triangle. In the original graph {x,w} is a four-edge cut.
    edges = ["xb"] * 3 + ["xw"] * 2 + ["wv", "vb"]
    contracted = ["xb"] * 3 + ["xz"] * 2 + ["zb"]
    require(min_target_cut(contracted, "x", "zb") == 5, "missing contracted fan")
    require(min_target_cut(edges, "x", "vb") == 4, "incorrect original cut")

    # A second contraction collapses {t,u,q} to z. The center is x and
    # the original target is st. Its endpoints are separated by {x,u,q}.
    edges = ["xs"] * 2 + ["xr"] + ["sr"] * 2 + ["st", "tu"] + ["uq"] * 3 + ["xu", "xq"]
    contracted = ["xs"] * 2 + ["xr"] + ["sr"] * 2 + ["sz", "xz", "xz"]
    require(min_target_cut(contracted, "x", "sz") == 5, "missing second contracted fan")
    require(min_target_cut(edges, "x", "st") == 4, "incorrect six-vertex cut")


def fan_free_coloring():
    colors = [
        (1, "x", "q1"), (2, "x", "q2"), (3, "x", "q3"), (4, "x", "p1"), (5, "x", "p2"),
        (3, "q1", "q2"), (2, "q1", "q3"), (1, "q2", "q3"),
        (4, "b", "q1"), (5, "b", "q2"), (1, "b", "p3"),
        (1, "p1", "p2"), (2, "p1", "p3"), (3, "p2", "p3"),
        (4, "p3", "p4"), (3, "p1", "p4"), (2, "p2", "p4"),
    ]
    edges = [(u,v) for _,u,v in colors]
    vertices = set().union(*map(set, edges))
    for v in vertices:
        incident = [c for c,u,w in colors if v in (u,w)]
        require(len(incident) == len(set(incident)), "invalid edge-coloring")
        if len(incident) == 5:
            require(all(min_target_cut(edges, v, e) < 5 for e in edges if v not in e),
                    "unexpected fan in the colorable graph")
    require(len(vertices) == 9 and len(set(edges)) == 17, "incorrect nine-vertex graph")


if __name__ == "__main__":
    petersen()
    small_examples()
    nonminimum_cut()
    fan_free_coloring()
    print("Verified all 15 branch pairs on each of three examples.")
    print("Verified two nonminimum cuts where expansion lowers fan capacity from 5 to 4.")
    print("Verified a nine-vertex fan-free graph and its five-edge-coloring.")
