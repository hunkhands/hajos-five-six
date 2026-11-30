"""Test which five-edge-colorings can appear at the three ends of a small cut."""

import argparse
from collections import Counter
from itertools import combinations, permutations


# Equality patterns of three labeled objects, up to relabeling their values.
PATTERNS = [(0, 0, 0), (0, 0, 1), (0, 1, 0), (0, 1, 1), (0, 1, 2)]


def connected(order, edges):
    seen = {0}
    for _ in range(order - 1):
        for a, b, _ in edges:
            if a in seen or b in seen:
                seen.update([a, b])
    return len(seen) == order


def colorable(order, edges, ports, colors):
    used = [0] * order
    for point, color in zip(ports, colors):
        bit = 1 << color
        if used[point] & bit:
            return False
        used[point] |= bit

    initial = used.copy()
    assigned = []

    def extend(remaining):
        if not remaining:
            check = initial.copy()
            for a, b, w, mask in assigned:
                if mask.bit_count() != w or mask & (check[a] | check[b]):
                    raise ValueError("invalid internal edge colors")
                check[a] |= mask
                check[b] |= mask
            return True
        choices = []
        for i, (a, b, weight) in enumerate(remaining):
            available = 31 & ~(used[a] | used[b])
            slack = available.bit_count() - weight
            if slack < 0:
                return False
            choices.append((slack, i, available))
        _, i, available = min(choices)
        a, b, weight = remaining[i]
        rest = remaining[:i] + remaining[i + 1:]
        bits = [1 << c for c in range(5) if available >> c & 1]
        for group in combinations(bits, weight):
            mask = sum(group)
            used[a] |= mask
            used[b] |= mask
            assigned.append((a, b, weight, mask))
            if extend(rest):
                return True
            assigned.pop()
            used[a] ^= mask
            used[b] ^= mask
        return False

    return extend(edges)


def poles(order, ports):
    # The three cut edges have fixed labels. Relabel unused internal vertices.
    pairs = list(combinations(range(order), 2))
    odd_sets = []
    for size in range(3, order + 1, 2):
        for subset in combinations(range(order), size):
            indices = [pairs.index(pair) for pair in combinations(subset, 2)]
            odd_sets.append((indices, 5 * (size - 1) // 2))
    fixed = set(ports)
    transforms = [[pairs.index(tuple(sorted((p[a], p[b])))) for a, b in pairs]
                  for p in permutations(range(order))
                  if all(p[v] == v for v in fixed)]
    degree = [ports.count(v) for v in range(order)]
    weights = [0] * len(pairs)
    edge_limit = (5 * order - 3) // 2
    if order % 2:
        edge_limit = min(edge_limit, 5 * (order - 1) // 2)

    def generate(i, count):
        if i < len(pairs):
            a, b = pairs[i]
            limit = min(5 - degree[a], 5 - degree[b], edge_limit - count)
            for w in range(limit + 1):
                weights[i] = w
                degree[a] += w
                degree[b] += w
                yield from generate(i + 1, count + w)
                degree[a] -= w
                degree[b] -= w
            return
        if min(degree) < 2:
            return
        edges = [(a, b, w) for (a, b), w in zip(pairs, weights) if w]
        if any(degree[a] + degree[b] < 6 + w for a, b, w in edges):
            return
        if any(sum(weights[j] for j in indices) > limit for indices, limit in odd_sets):
            return
        if not connected(order, edges):
            return
        if any([weights[j] for j in transform] < weights for transform in transforms):
            return
        mask = sum(1 << i for i, colors in enumerate(PATTERNS)
                   if colorable(order, edges, ports, colors))
        yield mask

    yield from generate(0, 0)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("orders", type=int, nargs="*", default=[2, 3, 4, 5])
    for order in parser.parse_args().orders:
        if not 2 <= order <= 6:
            parser.error("the supported shore sizes are 2 through 6")
        counts = Counter(mask for ports in PATTERNS if max(ports) < order
                         for mask in poles(order, ports))
        distinct = sum(count for mask, count in counts.items() if mask & 16)
        print(f"{order} vertices: {sum(counts.values())} decorated shores, "
              f"{distinct} admit three distinct colors. Pattern frequencies {dict(sorted(counts.items()))}",
              flush=True)


if __name__ == "__main__":
    main()
