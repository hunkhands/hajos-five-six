"""Verify the six-branch subdivision near a vertex with ten nonneighbors.

Input is McKay's graph10.g6.gz. All positive subdivision witnesses go through
verify_critical.cpp before a candidate is discarded. A missed witness simply
leaves the candidate in the search.
"""

import argparse
import gzip
import hashlib
import os
from itertools import combinations, combinations_with_replacement
from pathlib import Path
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parent
ALL = (1 << 10) - 1
CATALOGUE_HASH = "a16f47a95e3e174f4b08042fec95dce8b67712b0e465b5097ffd9334dde2faf8"
FILTERED_HASH = "ad1bc619c381f2770796a77232ca00a3c069515b6e2000a8704f65ef0066a157"


def decode(record):
    n = ord(record[0]) - 63
    adj = [0] * n
    for v in range(n):
        for u in range(v):
            pos = v * (v - 1) // 2 + u
            if (ord(record[1 + pos // 6]) - 63) & (1 << (5 - pos % 6)):
                adj[u] |= 1 << v
                adj[v] |= 1 << u
    return adj


def extend_record(record, masks):
    n = ord(record[0]) - 63
    bits = "".join(f"{ord(c) - 63:06b}" for c in record[1:])[:n * (n - 1) // 2]
    for mask in masks:
        bits += "".join(str((mask >> i) & 1) for i in range(n))
        n += 1
    bits += "0" * (-len(bits) % 6)
    return chr(n + 63) + "".join(chr(63 + int(bits[i:i + 6], 2)) for i in range(0, len(bits), 6))


def clique(adj, mask):
    return all(mask & ~(neighbors | (1 << v)) == 0
               for v, neighbors in enumerate(adj) if mask & (1 << v))


def has_forbidden_set(adj, new_neighbors):
    """After adding four boundary vertices we must still avoid K5 and four independent vertices."""
    vertices = range(len(adj))
    neighbors = [v for v in vertices if new_neighbors >> v & 1]
    others = [v for v in vertices if not (new_neighbors >> v & 1)]
    return (any(all(adj[a] >> b & 1 for a, b in combinations(group, 2))
                for group in combinations(neighbors, 4)) or
            any(all(not (adj[a] >> b & 1) for a, b in combinations(group, 2))
                for group in combinations(others, 3)))


def admissible_extension(adj, masks):
    for mask in masks:
        if has_forbidden_set(adj, mask):
            return False
        n = len(adj)
        adj = [nb | (((mask >> j) & 1) << n) for j, nb in enumerate(adj)] + [mask]
    return True


def survivors(scratch, rows, labels):
    if not rows:
        return []
    if len(rows) != len(labels):
        raise ValueError("mismatched candidate labels")
    completed = subprocess.run([str(scratch / "critical"), "6"], input="\n".join(rows) + "\n",
                               text=True, capture_output=True)
    certs = completed.stdout.splitlines()
    if completed.returncode not in (0, 1) or len(certs) != len(rows):
        raise RuntimeError(f"subdivision finder failed: {completed.stderr}")
    positive = [(g, p) for g, p in zip(rows, certs) if p != "?"]
    if positive:
        graphs, paths = scratch / "positive.g6", scratch / "positive.paths"
        graphs.write_text("".join(g + "\n" for g, _ in positive))
        paths.write_text("".join(p + "\n" for _, p in positive))
        n = ord(rows[0][0]) - 63
        subprocess.run([str(scratch / "verify_critical"), str(n), "6", str(len(positive)),
                        str(graphs), str(paths)], stdout=subprocess.DEVNULL, check=True)
    return [label for label, proof in zip(labels, certs) if proof == "?"]


def extend_case(scratch, record):
    adj = decode(record)
    four_cliques = [mask for mask in range(1 << 10) if mask.bit_count() == 4 and clique(adj, mask)]
    masks = [m for m in range(1 << 10) if all(m & q != q for q in four_cliques)]
    allowed = survivors(scratch, [extend_record(record, [m]) for m in masks], masks)

    pair_masks = [(a, b) for a, b in combinations_with_replacement(allowed, 2)
                  if clique(adj, ALL ^ (a | b))]
    # The extra edge yz can be realized by the two-edge path through the root.
    rows = [extend_record(record, (a, b | (1 << 10))) for a, b in pair_masks]
    pairs = survivors(scratch, rows, pair_masks)
    if not pairs:
        return 0, 0, 0

    compatible = {}
    for a, b in pairs:
        compatible.setdefault(a, set()).add(b)
        compatible.setdefault(b, set()).add(a)
    triples = {tuple(sorted((a, b, c))) for a, b in pairs for c in compatible[a] & compatible[b]
               if (a | b | c) == ALL}
    triples = [m for m in triples if admissible_extension(adj, m)]
    if survivors(scratch, [extend_record(record, (*m, 7 << 10)) for m in triples], triples):
        raise ValueError("unresolved independent triple")

    pair_set = set(pairs)
    branches = []
    for (a, b), (c, d) in combinations_with_replacement(pairs, 2):
        cross = [(a, c), (b, c), (a, d), (b, d)]
        for edges in range(16):
            if any(not (edges >> i & 1) and tuple(sorted(pair)) not in pair_set
                   for i, pair in enumerate(cross)):
                continue
            masks = (a, b, c | ((edges & 3) << 10), d | ((edges >> 2) << 10))
            if admissible_extension(adj, masks):
                branches.append(masks)
    rows = [extend_record(record, (*m, 15 << 10)) for m in branches]
    if survivors(scratch, rows, branches):
        raise ValueError("unresolved disjoint pair of nonedges")
    return len(pairs), len(triples), len(branches)


def verify(source, scratch):
    if hashlib.sha256(source.read_bytes()).hexdigest() != CATALOGUE_HASH:
        raise ValueError("unexpected graph10.g6.gz checksum")
    for name in ("triangle_free_complements", "critical", "verify_critical"):
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O3",
                        str(ROOT / (name + ".cpp")), "-o", str(scratch / name)], check=True)
    graph_file = scratch / "all.g6"
    with gzip.open(source, "rb") as zipped, graph_file.open("wb") as output:
        shutil.copyfileobj(zipped, output)
    with graph_file.open("rb") as graphs:
        filtered = subprocess.check_output([str(scratch / "triangle_free_complements")], stdin=graphs)
    if hashlib.sha256(filtered).hexdigest() != FILTERED_HASH:
        raise ValueError("triangle-free complement checksum differs")
    records = filtered.decode().splitlines()
    without_paths = survivors(scratch, records, records)
    five_masks = [s for s in range(1 << 10) if s.bit_count() == 5]
    cases = [g for g in without_paths if not any(clique(decode(g), m) for m in five_masks)]
    print(f"{len(records)} local graphs, {len(without_paths)} without a first witness, "
          f"{len(cases)} also avoid K5", flush=True)
    results = [extend_case(scratch, g) for g in cases]
    counts = tuple(sum(column) for column in zip(*results))
    if (len(records), len(without_paths), len(cases), counts) != (12172, 159, 14, (134, 0, 6233)):
        raise ValueError("counts differ from the published run")
    print("Verified 134 surviving pair patterns, 0 independent triples, and subdivisions "
          "in all 6,233 four-vertex attachment cases.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("catalogue", type=Path, help="the original graph10.g6.gz from McKay's catalogue")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        verify(args.catalogue, Path(work))
