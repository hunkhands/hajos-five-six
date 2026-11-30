"""Search undirected circulants for a counterexample to the 5/6-color Hajós conjecture.

Each certificate covers a whole interval of connection sets. A coloring survives
edge deletion, and paths witnessing a subdivision survive edge addition. A failed
search for a certificate always leaves the graph unresolved.
"""

import argparse
from collections import deque
import gzip
import itertools
import json
import random
from pathlib import Path


def vertices(bits):
    while bits:
        low = bits & -bits
        yield low.bit_length() - 1
        bits ^= low


def submasks(mask):
    subset = mask
    while True:
        yield subset
        if subset == 0:
            return
        subset = (subset - 1) & mask


def adjacency(n, mask):
    neighbors = [0] * n
    for offset in vertices(mask):
        distance = offset + 1
        for v in range(n):
            neighbors[v] |= 1 << ((v + distance) % n)
            neighbors[v] |= 1 << ((v - distance) % n)
    return neighbors


def small_coloring(neighbors, limit, budget):
    """DSATUR with a bounded node count. Return an explicit coloring on success."""
    n = len(neighbors)
    colors = [-1] * n
    blocked = [0] * n
    colors_used = (1 << limit) - 1
    nodes = 0

    def visit(left, used):
        nonlocal nodes
        if not left:
            return True
        nodes += 1
        if nodes > budget:
            return False
        v = max(vertices(left), key=lambda u: (blocked[u].bit_count(),
                                                (neighbors[u] & left).bit_count()))
        left ^= 1 << v
        future_neighbors = list(vertices(neighbors[v] & left))
        available = ((1 << min(limit, used + 1)) - 1) & ~blocked[v]
        for c in vertices(available):
            bit = 1 << c
            changed = [u for u in future_neighbors if not blocked[u] & bit]
            colors[v] = c
            for u in changed:
                blocked[u] |= bit
            if all(blocked[u] != colors_used for u in changed) and visit(left, max(used, c + 1)):
                return True
            for u in changed:
                blocked[u] ^= bit
            colors[v] = -1
        return False

    return colors if visit((1 << n) - 1, 0) else None


def assign_interiors(choices):
    """Match the missing branch-to-branch edges to distinct common neighbors."""
    owner = {}

    def augment(edge, seen):
        for x in vertices(choices[edge]):
            if x in seen:
                continue
            seen.add(x)
            if x not in owner or augment(owner[x], seen):
                owner[x] = edge
                return True
        return False

    for edge in sorted(choices, key=lambda pair: choices[pair].bit_count()):
        if not augment(edge, set()):
            return None
    return {edge: x for x, edge in owner.items()}


def short_subdivision(neighbors, k, budget):
    """Build a K_k subdivision with paths of length one or two, rooted at 0."""
    if neighbors[0].bit_count() < k - 1:
        return None
    for others in itertools.islice(itertools.combinations(vertices(neighbors[0]), k - 1), budget):
        branch = (0, *others)
        outside = ~sum(1 << v for v in branch)
        choices = {}
        for a, b in itertools.combinations(others, 2):
            if neighbors[a] & (1 << b):
                continue
            common = neighbors[a] & neighbors[b] & outside
            if not common:
                break
            choices[a, b] = common
        else:
            interior = assign_interiors(choices)
            if interior is not None:
                paths = [[a, interior[a, b], b] if (a, b) in interior else [a, b]
                         for a, b in itertools.combinations(branch, 2)]
                return paths
    return None


def routed_subdivision(neighbors, k, seed, trials=120):
    """Vary branch vertices and route missing edges along disjoint longer paths."""
    n = len(neighbors)
    if n < k or neighbors[0].bit_count() < k - 1:
        return None
    rng = random.Random(seed)
    pool = list(range(1, n))
    adjacent = list(vertices(neighbors[0]))
    for trial in range(trials):
        if trial % 3 == 0:
            others = rng.sample(adjacent, k - 1)
        elif trial % 3 == 1:
            others = rng.sample(pool, k - 1)
        else:
            # Favor a dense branch set, but change the order at ties.
            rng.shuffle(pool)
            chosen = 1
            others = []
            for _ in range(k - 1):
                v = max((v for v in pool if not chosen >> v & 1),
                        key=lambda v: (neighbors[v] & chosen).bit_count())
                others.append(v)
                chosen |= 1 << v
        branch = [0, *others]
        reserved = sum(1 << v for v in branch)
        paths = []
        missing = []
        for a, b in itertools.combinations(branch, 2):
            if neighbors[a] >> b & 1:
                paths.append([a, b])
            else:
                missing.append((a, b))
        rng.shuffle(missing)
        if trial % 2 == 0:
            missing.sort(key=lambda e: (neighbors[e[0]] & neighbors[e[1]] & ~reserved).bit_count())
        for a, b in missing:
            visited = reserved
            parent = {a: None}
            queue = deque([a])
            while queue:
                last = queue.popleft()
                if neighbors[last] >> b & 1:
                    parent[b] = last
                    break
                options = neighbors[last] & ~visited
                visited |= options
                children = list(vertices(options))
                rng.shuffle(children)
                for u in children:
                    parent[u] = last
                queue.extend(children)
            if b not in parent:
                break
            path = [b]
            while path[-1] != a:
                path.append(parent[path[-1]])
            paths.append(path[::-1])
            for v in path[1:-1]:
                reserved |= 1 << v
        else:
            return paths
    return None


def edge_bit(n, a, b):
    diff = abs(a - b)
    return 1 << (min(diff, n - diff) - 1)


def solve_order(n, k):
    full = (1 << (n // 2)) - 1
    covered = bytearray(full + 1)
    records = []

    def save_coloring(color):
        allowed = full
        for a, b in itertools.combinations(range(n), 2):
            if color[a] == color[b]:
                allowed &= ~edge_bit(n, a, b)
        for mask in submasks(allowed):
            covered[mask] = 1
        records.append({"color": color})

    def save_paths(paths):
        needed = 0
        for path in paths:
            for a, b in itertools.pairwise(path):
                needed |= edge_bit(n, a, b)
        for extra in submasks(full ^ needed):
            covered[needed | extra] = 1
        records.append({"paths": paths})

    # Sparse subdivisions certify many supergraphs. Dense colorable graphs in
    # turn cover many subgraphs. Revisit only what the first pass could not cover.
    for budget in (60, 5000):
        for size in range(n // 2 + 1):
            for shifts in itertools.combinations(range(n // 2), size):
                mask = sum(1 << s for s in shifts)
                if covered[mask]:
                    continue
                graph = adjacency(n, mask)
                paths = short_subdivision(graph, k, budget)
                if paths:
                    save_paths(paths)
                    assert covered[mask]
                    continue
                color = small_coloring(graph, k - 1, 4 * budget)
                if color:
                    save_coloring(color)
                    assert covered[mask]
                elif budget > 60:
                    paths = routed_subdivision(graph, k, (n << 32) + (k << 24) + mask)
                    if paths:
                        save_paths(paths)
                        assert covered[mask]
        if all(covered):
            break
    return {"n": n, "k": k, "certificates": records,
            "unresolved": [m for m, seen in enumerate(covered) if not seen]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first", type=int)
    parser.add_argument("last", type=int)
    parser.add_argument("output", type=Path)
    parser.add_argument("--colors", nargs="+", type=int, default=[5, 6], choices=[5, 6])
    args = parser.parse_args()
    if not 1 <= args.first <= args.last:
        parser.error("require 1 <= first <= last")
    with gzip.open(args.output, "wt", encoding="utf-8") as out:
        for n in range(args.first, args.last + 1):
            for k in args.colors:
                result = solve_order(n, k)
                out.write(json.dumps(result, separators=(",", ":")) + "\n")
                out.flush()
                print(f"{n} vertices, k={k}: {1 << (n // 2)} masks, "
                      f"{len(result['certificates'])} certificates, "
                      f"{len(result['unresolved'])} unresolved", flush=True)


if __name__ == "__main__":
    main()
