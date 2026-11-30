"""Independently check Hajós search certificates, without importing the search code."""

import argparse
import gzip
import itertools
import json
from pathlib import Path


def require(test, message):
    if not test:
        raise ValueError(message)


def coloring_offsets(n, k, colors):
    require(len(colors) == n and all(type(c) is int and 0 <= c < k - 1 for c in colors),
            "invalid coloring")
    return {s for s in range(1, n // 2 + 1)
            if any(colors[v] == colors[(v + s) % n] for v in range(n))}


def subdivision_offsets(n, k, paths):
    require(all(len(p) >= 2 and len(set(p)) == len(p)
                and all(type(v) is int and 0 <= v < n for v in p) for p in paths),
            "invalid path")
    ends = [tuple(sorted((p[0], p[-1]))) for p in paths]
    branches = sorted({v for edge in ends for v in edge})
    require(len(branches) == k and sorted(ends) == list(itertools.combinations(branches, 2)),
            "paths do not join every pair of distinct branches exactly once")
    used = set(branches)
    offsets = set()
    for path in paths:
        for v in path[1:-1]:
            require(v not in used, "shared interior or branch vertex")
            used.add(v)
        for x, y in zip(path, path[1:]):
            offsets.add(min((x - y) % n, (y - x) % n))
    return offsets


def verify(row):
    n, k = row["n"], row["k"]
    require(type(n) is int and n >= 1 and k in (5, 6), "invalid graph size")
    count = 2 ** (n // 2)
    universe = (1 << count) - 1
    # Bit i represents the graph having connection mask i. For each distance
    # create its periodic bit pattern across this entire universe.
    has_offset = {}
    for shift in range(1, n // 2 + 1):
        half = 1 << (shift - 1)
        blocks = universe // ((1 << (2 * half)) - 1)
        has_offset[shift] = blocks * (((1 << half) - 1) << half)
    covered = 0
    for entry in row["certificates"]:
        fits = universe
        if set(entry) == {"color"}:
            forbidden = coloring_offsets(n, k, entry["color"])
            for s in forbidden:
                fits &= universe ^ has_offset[s]
        elif set(entry) == {"paths"}:
            for s in subdivision_offsets(n, k, entry["paths"]):
                fits &= has_offset[s]
        else:
            raise ValueError("unrecognized certificate")
        covered |= fits
    missing = row["unresolved"]
    require(len(set(missing)) == len(missing) and all(0 <= m < count for m in missing),
            "invalid unresolved list")
    require(universe ^ covered == sum(1 << m for m in missing),
            f"reported coverage differs from verified coverage for n={n}, k={k}")
    return count, len(missing)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", type=Path, nargs="+")
    args = parser.parse_args()
    seen = {}
    for file in args.files:
        with gzip.open(file, "rt", encoding="utf-8") as source:
            for line in source:
                row = json.loads(line)
                key = row["n"], row["k"]
                require(key not in seen, f"duplicate entry {key}")
                seen[key] = verify(row)
    for k in sorted({k for _, k in seen}):
        orders = sorted(n for n, value in seen if value == k)
        require(orders == list(range(orders[0], orders[-1] + 1)), "missing graph order")
        checked = sum(seen[n, k][0] - seen[n, k][1] for n in orders)
        missing = sum(seen[n, k][1] for n in orders)
        print(f"k={k}, n={orders[0]}..{orders[-1]}: {checked:,} connection sets certified, "
              f"{missing:,} unresolved")


if __name__ == "__main__":
    main()
