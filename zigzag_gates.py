"""Enumerate the two-gate coloring table for the path a-b-c-d."""
from itertools import permutations, product


def normalize(gates, pair):
    names = {v: v for v in gates}
    for v in pair:
        if v not in names:
            names[v] = len(names)
    return tuple(names[v] for v in pair)


def category(a, b, c, d):
    if b == c:
        return "blocked"
    if len({a, b, c, d}) == 4:
        return "rainbow"
    if (a, b) == (c, d):
        return "double"
    return "other"


def cases(gates):
    pairs = list(permutations(range(5), 2))
    types = sorted({normalize(gates, p) for p in pairs})
    table = {(l, r): set() for l, r in product(types, repeat=2)}
    for l, r in product(pairs, repeat=2):
        table[normalize(gates, l), normalize(gates, r)].add(category(*l, *r))
    return types, table


def maximal_rectangles(types, table):
    allowed = {p for p, results in table.items() if "other" not in results}
    rectangles = set()
    for mask in range(1, 1 << len(types)):
        left = tuple(t for i, t in enumerate(types) if mask & (1 << i))
        right = tuple(t for t in types if all((s, t) in allowed for s in left))
        if right:
            left = tuple(s for s in types if all((s, t) in allowed for t in right))
            rectangles.add((left, right))
    return sorted(rectangles)


def example():
    # A path on 0..3, the edge xy on 4,5, and a 5-cycle on 6..10.
    edges = {(0, 1), (1, 2), (2, 3), (4, 5)}
    for u in range(6, 11):
        edges.add(tuple(sorted((u, 6 + (u - 5) % 5))))
        edges.update((v, u) for v in (0, 1, 4, 5))
    edges.update((v, u) for v in (2, 3) for u in (4, 5))
    from itertools import combinations
    assert not any(all(e in edges for e in combinations(q, 2)) for q in combinations(range(11), 5))
    roots = (0, 1, 4, 5, 6, 7)
    routes = {(0, 4): (8,), (1, 4): (9,), (0, 5): (10,), (1, 5): (2,)}
    inside = set()
    for u, v in combinations(roots, 2):
        path = (u, *routes.get((u, v), ()), v)
        assert all(tuple(sorted(e)) in edges for e in zip(path, path[1:]))
        for w in path[1:-1]:
            assert w not in roots and w not in inside
            inside.add(w)
    # With a,b prescribed colors 0,1, each of the three remaining
    # colors occurs on the odd cycle. Thus x,y must have colors 0,1.
    for x, y in permutations((0, 1)):
        for c, d in permutations(range(5), 2):
            if c != 1 and {c, d}.isdisjoint({x, y}):
                assert category(0, 1, c, d) == "rainbow"
    print("Verified all fifteen subdivision paths in the eleven-vertex example.")


if __name__ == "__main__":
    for gates in [(0, 0), (0, 1)]:
        types, table = cases(gates)
        rectangles = maximal_rectangles(types, table)
        print("Gates", gates, "have", len(rectangles), "maximal compatible type pairs.")
        for left, right in rectangles:
            outcomes = set.union(*(table[l, r] for l, r in product(left, right)))
            print(left, "/", right, "give", sorted(outcomes))
        if gates[0] == gates[1]:
            assert all(results == {"blocked"} or "other" in results for results in table.values())
    example()
