"""Look for a five- or six-color Hajós counterexample in a subgraph of Catlin's graph.

The host is the line graph of the tripled 5-cycle, with two nonadjacent
vertices removed (Catlin 1979, p.269). One Boolean variable selects each
remaining edge. Valid colorings and subdivisions exclude entire sets of models.
"""

import argparse
import itertools
import json
import shutil
import subprocess
from pathlib import Path

from search import small_coloring


GROUPS = ((0, 1), (2, 3, 4), (5, 6), (7, 8, 9), (10, 11, 12))
GROUP = {v: i for i, block in enumerate(GROUPS) for v in block}
EDGES = [e for e in itertools.combinations(range(13), 2) if (GROUP[e[0]] - GROUP[e[1]]) % 5 in (0, 1, 4)]
EDGE_ID = {edge: i + 1 for i, edge in enumerate(EDGES)}


def edge_id(a, b):
    return EDGE_ID[min(a, b), max(a, b)]


def automorphisms():
    result = []
    for reflection in (False, True):
        targets = [GROUPS[(2 - i) % 5] if reflection else block for i, block in enumerate(GROUPS)]
        for images in itertools.product(*(itertools.permutations(t) for t in targets)):
            perm = dict(zip(range(13), itertools.chain.from_iterable(images)))
            result.append([0] + [edge_id(perm[a], perm[b]) for a, b in EDGES])
    return result


def neighbors(selected):
    graph = [set() for _ in range(13)]
    for index in selected:
        a, b = EDGES[index - 1]
        graph[a].add(b)
        graph[b].add(a)
    return graph


def improve_color(graph, k, colors):
    """Reduce the number of host edges that would break this valid coloring."""
    host = neighbors(range(1, len(EDGES) + 1))
    changed = True
    while changed:
        changed = False
        for v in range(13):
            forbidden = {colors[u] for u in graph[v]}
            counts = [sum(colors[u] == c for u in host[v]) for c in range(k - 1)]
            available = [c for c in range(k - 1) if c not in forbidden]
            best = min(available, key=counts.__getitem__)
            if counts[best] < counts[colors[v]]:
                colors[v] = best
                changed = True
    return colors


def exact_paths(graph, k):
    """Exact for one host graph. For a fixed branch set direct edges suffice
    for adjacent pairs. Try all simple paths for nonadjacent pairs, reserving
    one interior vertex for every other nonadjacent pair still to be joined.
    """
    eligible = [v for v in range(13) if len(graph[v]) >= k - 1]
    branch_sets = list(itertools.combinations(eligible, k))
    branch_sets.sort(key=lambda s: sum(b not in graph[a] for a, b in itertools.combinations(s, 2)))
    for branch in branch_sets:
        free = set(range(13)) - set(branch)
        direct, missing = [], []
        for a, b in itertools.combinations(branch, 2):
            (direct if b in graph[a] else missing).append([a, b])
        if len(missing) > len(free):
            continue
        missing.sort(key=lambda e: len(graph[e[0]] & graph[e[1]] & free))

        def connect(i, available):
            if i == len(missing):
                return []
            a, b = missing[i]
            limit = len(available) - (len(missing) - i - 1)
            pending = [[a]]
            for path in pending:
                internal = path[1:]
                if b in graph[path[-1]]:
                    tail = connect(i + 1, available.difference(internal))
                    if tail is not None:
                        return [path + [b], *tail]
                    # Extending this path only consumes more free vertices.
                    continue
                if len(internal) < limit:
                    pending.extend(path + [u] for u in sorted((graph[path[-1]] & available).difference(internal)))
            return None

        found = connect(0, free)
        if found is not None:
            return direct + found
    return None


def necessary_clause(k, cert):
    """A counterexample must invalidate this coloring or break this subdivision."""
    if set(cert) == {"color"}:
        color = cert["color"]
        if len(color) != 13 or any(type(c) is not int or not 0 <= c < k - 1 for c in color):
            raise ValueError("bad color certificate")
        return [i for i, (a, b) in enumerate(EDGES, 1) if color[a] == color[b]]
    paths = cert["paths"]
    endpoints = sorted(tuple(sorted([path[0], path[-1]])) for path in paths)
    branch = sorted({v for pair in endpoints for v in pair})
    if len(branch) != k or endpoints != list(itertools.combinations(branch, 2)):
        raise ValueError("incomplete subdivision")
    seen = set(branch)
    used = []
    for path in paths:
        if len(path) != len(set(path)) or seen.intersection(path[1:-1]):
            raise ValueError("paths overlap")
        used.extend(-edge_id(a, b) for a, b in itertools.pairwise(path))
        seen.update(path[1:-1])
    return used


def dimacs(filename, clauses):
    with filename.open("w") as file:
        print(f"p cnf {len(EDGES)} {len(clauses)}", file=file)
        for clause in sorted(clauses, key=lambda c: (len(c), c)):
            print(*clause, 0, file=file)


def run_sat(exe, formula, proof=None):
    args = [exe, "--quiet", "--plain"]
    if proof:
        args.extend(["--lrat", "--no-binary"])
    proc = subprocess.run([*args, str(formula), *([str(proof)] if proof else [])],
                          capture_output=True, text=True, check=False)
    if proc.returncode == 20:
        return None
    if proc.returncode != 10:
        raise RuntimeError(proc.stdout + proc.stderr)
    return {int(s) for line in proc.stdout.splitlines() if line.startswith("v ")
            for s in line.split()[1:] if int(s) > 0}


def search(k, exe, directory):
    group = automorphisms()
    clauses, certificates = set(), []
    scratch = directory / f"catlin-{k}.cnf"
    proof = directory / f"catlin-{k}.lrat"
    while True:
        dimacs(scratch, clauses)
        selected = run_sat(exe, scratch)
        if selected is None:
            if run_sat(exe, scratch, proof) is not None:
                raise ValueError("final SAT runs disagree")
            break
        graph = neighbors(selected)
        color = small_coloring([sum(1 << x for x in row) for row in graph], k - 1, 100000)
        if color:
            cert = {"color": improve_color(graph, k, color)}
        else:
            paths = exact_paths(graph, k)
            if paths is None:
                candidate = directory / f"catlin-{k}-candidate.json"
                candidate.write_text(json.dumps(sorted(selected)))
                raise RuntimeError(f"candidate requires independent chromatic-number verification: {candidate}")
            cert = {"paths": paths}
        clause = necessary_clause(k, cert)
        if any((x in selected) if x > 0 else (-x not in selected) for x in clause):
            raise ValueError("certificate fails to exclude its graph")
        certificates.append(cert)
        for perm in group:
            clauses.add(tuple(sorted(perm[x] if x > 0 else -perm[-x] for x in clause)))
        if len(certificates) % 100 == 0:
            print(k, len(certificates), len(clauses), flush=True)
    (directory / f"catlin-{k}.json").write_text(json.dumps({"k": k, "certificates": certificates}))
    print(f"k={k}: exhausted all subgraphs, {len(certificates)} base certificates, "
          f"{len(clauses)} clauses", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("k", type=int, choices=[5, 6])
    parser.add_argument("directory", type=Path)
    parser.add_argument("--cadical", default=shutil.which("cadical"))
    args = parser.parse_args()
    if not args.cadical:
        parser.error("supply a CaDiCaL executable with --cadical")
    args.directory.mkdir(parents=True, exist_ok=True)
    search(args.k, args.cadical, args.directory)


if __name__ == "__main__":
    main()
