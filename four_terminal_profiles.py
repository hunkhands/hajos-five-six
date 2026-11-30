"""Classify local color and path obstructions on a four-vertex separator.

A profile consists of the graph on four terminals and the neighborhoods in
those terminals of a clique component. Profiles are identified up to relabeling
within each side. Use only necessary tests, so survivors are not examples.
"""
from collections import Counter
from functools import cache
from itertools import combinations, combinations_with_replacement, permutations
import argparse
import json

PAIRS = tuple(combinations(range(4), 2))
PERMS = tuple(permutations(range(4)))

def members(mask):
    return (v for v in range(mask.bit_length()) if mask >> v & 1)

def subsets(mask):
    part = mask
    while True:
        yield part
        if not part:
            return
        part = (part - 1) & mask

def partitions(left):
    if not left:
        yield ()
        return
    first = left & -left
    for rest in subsets(left ^ first):
        block = rest | first
        for others in partitions(left ^ block):
            yield (block,) + others

PARTITIONS = tuple(partitions(15))
EQUAL_PAIRS = {p: sum(1 << i for i, (s, t) in enumerate(PAIRS)
                      if any(block & (1 << s) and block & (1 << t) for block in p))
               for p in PARTITIONS}
RELABELED = {perm: tuple(sum(1 << perm[v] for v in members(mask)) for mask in range(16))
             for perm in PERMS}

def relabel_edges(edges, perm):
    return sum(1 << PAIRS.index(tuple(sorted((perm[s], perm[t]))))
               for i, (s, t) in enumerate(PAIRS) if edges >> i & 1)

def all_profiles(a):
    ports = [m for m in range(1, 16) if m.bit_count() >= 6-a]
    for edges in range(64):
        if any(relabel_edges(edges, p) < edges for p in PERMS):
            continue
        symmetry = [RELABELED[p] for p in PERMS if relabel_edges(edges, p) == edges]
        for rows in combinations_with_replacement(ports, a):
            if any(tuple(sorted(p[m] for m in rows)) < rows for p in symmetry):
                continue
            yield edges, rows

def base_graph(edges, rows):
    adj = [0] * (4+len(rows))
    def join(i, j):
        adj[i] |= 1 << j
        adj[j] |= 1 << i
    for i, (s, t) in enumerate(PAIRS):
        if edges >> i & 1:
            join(s, t)
    for i, row in enumerate(rows, 4):
        for s in members(row):
            join(s, i)
        for j in range(4, i):
            join(j, i)
    return adj

def admissible(edges, rows, adj):
    # At least four vertices see any nonempty subset of the clique from outside it.
    # Deleting all such neighbors separates the subset from the far component.
    a = len(rows)
    for used in range(1, 1 << a):
        contacts = 0
        for v in members(used):
            contacts |= rows[v]
        if contacts.bit_count() + a - used.bit_count() < 4:
            return False
    if edges == 0:
        return False  # four independent terminals
    for i, j, k in combinations(range(4), 3):
        triple = (1 << i) | (1 << j) | (1 << k)
        if not any(triple & adj[s] for s in (i, j, k)) and any(not row & triple for row in rows):
            return False
    # Six vertices spanning 14 or 15 edges already force TK6 in a critical graph.
    for verts in combinations(range(len(adj)), 6):
        mask = sum(1 << v for v in verts)
        if sum((mask & adj[v]).bit_count() for v in verts) >= 28:
            return False
    return True

@cache
def can_extend(rows, partition):
    # A clique vertex can use a boundary color iff it misses that entire block.
    unused_colors = 5 - len(partition)
    available = tuple(sum(1 << i for i, block in enumerate(partition) if not row & block)
                      for row in rows)
    def assign(i, free, fresh):
        if i == len(rows):
            return True
        if fresh and assign(i+1, free, fresh-1):
            return True
        return any(assign(i+1, free ^ (1 << j), fresh) for j in members(free & available[i]))
    return assign(0, (1 << len(partition))-1, unused_colors)

def routed_completions(edges, rows):
    """Add missing pairs through disjoint vertices of the clique, one or two per pair."""
    frontier = {(0, 0)}  # used clique vertices, routed terminal pairs
    for i, (s, t) in enumerate(PAIRS):
        if edges >> i & 1:
            continue
        paths = {1 << j for j, row in enumerate(rows) if row >> s & row >> t & 1}
        for j, left in enumerate(rows):
            if not left >> s & 1:
                continue
            for k, right in enumerate(rows):
                if j != k and right >> t & 1:
                    paths.add((1 << j) | (1 << k))
        frontier |= {(used | path, chosen | (1 << i)) for used, chosen in frontier
                     for path in paths if not used & path}
    return {chosen for _, chosen in frontier}

def classify(a):
    stats = Counter()
    survivors = []
    for edges, rows in all_profiles(a):
        stats['profiles'] += 1
        adj = base_graph(edges, rows)
        if not admissible(edges, rows, adj):
            continue
        stats['admissible'] += 1
        bad = [p for p in PARTITIONS if not EQUAL_PAIRS[p] & edges and not can_extend(rows, p)]
        if any(all(EQUAL_PAIRS[p] & fill for p in bad) for fill in routed_completions(edges, rows)):
            stats['excluded_by_coloring'] += 1
            continue
        survivors.append(dict(edges=edges, rows=rows, possible_partitions=bad))
    stats['survive'] = len(survivors)
    return stats, survivors

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--size', type=int, choices=range(2, 6), nargs='+', default=[2, 3, 4, 5])
    parser.add_argument('--save')
    args = parser.parse_args()
    results = {}
    for a in args.size:
        stats, results[a] = classify(a)
        print(a, dict(stats), flush=True)
    if args.save:
        with open(args.save, 'w', encoding='utf-8') as handle:
            json.dump(results, handle, separators=(',', ':'))
