"""Verify the Catlin subgraph certificates and their textual LRAT (RUP) proof.

Uses only Python's standard library. The input graph is constructed independently
as a line graph; this checker does not import the search or invoke a SAT solver.
"""

import argparse
import gzip
import itertools
import json
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def build_formula(k, certificates):
    sizes = [2, 3, 2, 3, 3]
    lines = [(i, (i + 1) % 5) for i, size in enumerate(sizes) for _ in range(size)]
    host = [uv for uv in itertools.combinations(range(len(lines)), 2)
            if set(lines[uv[0]]) & set(lines[uv[1]])]
    original = {edge: i for i, edge in enumerate(host, 1)}
    require(len(lines) == 13 and len(host) == 44 and k in (5, 6), "wrong host or target")
    grounds = []
    for cert in certificates:
        if set(cert) == {"color"}:
            colors = cert["color"]
            require(len(colors) == 13 and all(type(c) is int and 0 <= c < k - 1 for c in colors),
                    "invalid coloring")
            grounds.append((1, [i for (a, b), i in original.items() if colors[a] == colors[b]]))
        else:
            require(set(cert) == {"paths"}, "unexpected certificate")
            pairs, interior, used = set(), set(), []
            for path in cert["paths"]:
                require(len(path) >= 2 and len(set(path)) == len(path), "path is not simple")
                pair = tuple(sorted((path[0], path[-1])))
                require(pair not in pairs and not interior.intersection(path[1:-1]), "paths overlap")
                pairs.add(pair)
                interior.update(path[1:-1])
                used.extend(original[tuple(sorted(xy))] for xy in zip(path, path[1:]))
            branches = set(itertools.chain.from_iterable(pairs))
            require(len(branches) == k and not branches & interior and
                    set(itertools.combinations(sorted(branches), 2)) == pairs, "incorrect branch set")
            grounds.append((-1, used))
    blocks = [[v for v, line in enumerate(lines) if line[0] == i] for i in range(5)]
    formula = set()
    for order in ((0, 1, 2, 3, 4), (2, 1, 0, 4, 3)):
        for choices in itertools.product(*(itertools.permutations(blocks[i]) for i in order)):
            perm = list(itertools.chain.from_iterable(choices))
            require(set(perm) == set(range(13)), "vertex map is not a permutation")
            edge_map = [0] + [original[tuple(sorted((perm[a], perm[b])))] for a, b in host]
            require(set(edge_map) == set(range(45)), "edge map is not an automorphism")
            for sign, edges in grounds:
                formula.add(tuple(sorted(sign * edge_map[e] for e in edges)))
    return sorted(formula, key=lambda clause: (len(clause), clause))


def check_rup(formula, proof):
    clauses = dict(enumerate(formula, 1))
    last_id = len(clauses)
    empty = False
    additions = 0
    for line in proof:
        tokens = line.split()
        if not tokens:
            continue
        if tokens[1] == "d":
            require(tokens[-1] == "0", "bad deletion")
            for token in tokens[2:-1]:
                clauses.pop(int(token), None)
            continue
        step, *rest = map(int, tokens)
        require(step > last_id and rest[-1] == 0, "bad addition")
        stop = rest.index(0)
        clause, hints = rest[:stop], rest[stop + 1:-1]
        require(all(h > 0 for h in hints), "this proof uses a rule other than RUP")
        # Assume the added clause false. Ordered hints must force a contradiction.
        true = {-literal for literal in clause}
        conflict = any(-literal in true for literal in true)
        for h in hints:
            if conflict:
                break
            parent = clauses[h]
            require(not any(lit in true for lit in parent), "hint is already satisfied")
            free = {lit for lit in parent if -lit not in true}
            require(len(free) <= 1, "hint is neither unit nor a conflict")
            if free:
                true.update(free)
            else:
                conflict = True
        require(conflict, "addition has no contradiction")
        clauses[step] = clause
        last_id = step
        additions += 1
        empty |= not clause
    require(empty, "no empty clause derived")
    return additions


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("certificates", type=Path)
    parser.add_argument("proof", type=Path)
    args = parser.parse_args()
    data = json.loads(args.certificates.read_text())
    clauses = build_formula(data["k"], data["certificates"])
    opener = gzip.open if args.proof.suffix == ".gz" else open
    with opener(args.proof, "rt") as proof:
        additions = check_rup(clauses, proof)
    print(f"k={data['k']}: verified {len(clauses):,} necessary clauses, {additions:,} "
          f"proof additions, no counterexample among the {2 ** 44:,} spanning subgraphs.")


if __name__ == "__main__":
    main()
