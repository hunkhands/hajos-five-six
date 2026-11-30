"""Check the seven-clique cycle produced in the four-separator investigation."""
from itertools import combinations


def main():
    sizes = (2, 3, 2, 3, 2, 2, 2)
    vertices = tuple((i, j) for i, size in enumerate(sizes) for j in range(size))
    all_vertices = frozenset(vertices)

    def adjacent(u, v):
        return u != v and (u[0] - v[0]) % 7 in (0, 1, 6)

    def connected(remaining):
        seen = {next(iter(remaining))}
        while True:
            more = {v for v in remaining - seen if any(adjacent(u, v) for u in seen)}
            if not more:
                return len(seen) == len(remaining)
            seen.update(more)

    def five_coloring(remaining):
        def partition(left):
            if not left:
                return []
            first = min(left)
            for pair in combinations(sorted(left - {first}), 2):
                triple = (first, *pair)
                if any(adjacent(u, v) for u, v in combinations(triple, 2)):
                    continue
                answer = partition(left.difference(triple))
                if answer is not None:
                    return [triple, *answer]
            return None
        coloring = partition(remaining)
        assert coloring is not None and len(coloring) == 5
        assert {v for triple in coloring for v in triple} == remaining
        assert all(not adjacent(u, v) for triple in coloring for u, v in combinations(triple, 2))

    for four in combinations(vertices, 4):
        assert any(adjacent(u, v) for u, v in combinations(four, 2))
    assert all(sum(not adjacent(u, v) for u, v in combinations(six, 2)) >= 2
               for six in combinations(vertices, 6))
    for v in vertices:
        five_coloring(all_vertices - {v})
    for size in range(4):
        assert all(connected(all_vertices.difference(cut)) for cut in combinations(vertices, size))
    boundary = {v for v in vertices if v[0] in (4, 6)}
    assert len(boundary) == 4 and not connected(all_vertices - boundary)

    branches = ((0, 0), (1, 0), (1, 1), (1, 2), (2, 0), (2, 1))
    used = set()
    long_paths = 0
    for u, v in combinations(branches, 2):
        if adjacent(u, v):
            path = [u, v]
        else:
            assert u == (0, 0) and v[0] == 2
            path = [u, *((i, v[1]) for i in (6, 5, 4, 3)), v]
            long_paths += 1
        assert all(adjacent(s, t) for s, t in zip(path, path[1:]))
        interior = set(path[1:-1])
        assert len(interior) == len(path) - 2
        assert not interior.intersection(used | set(branches))
        used.update(interior)
    assert long_paths == 2 and len(used) == 8
    print('16 deletions five-colored; connectivity 4; independence 3; 15 subdivision paths verified.')


if __name__ == '__main__':
    main()
