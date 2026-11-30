"""Seek a six-color counterexample obtained by attaching cliques to four terminals."""
import argparse
from dataclasses import dataclass
from functools import cache
from itertools import combinations
from pathlib import Path
import subprocess
from four_terminal_profiles import (PARTITIONS, EQUAL_PAIRS, PERMS, RELABELED, all_profiles,
                                   base_graph, can_extend, members, relabel_edges, routed_completions)
from four_terminal_trees import graph6


@dataclass(frozen=True)
class Piece:
    rows: tuple
    colors: int
    routes: frozenset
    dangerous: frozenset


def near_complete_six(adj):
    for subset in combinations(range(len(adj)),6):
        mask=sum(1<<v for v in subset)
        if sum((adj[v]&mask).bit_count() for v in subset)>=28:
            return True
    return False


@cache
def combine(first,second):
    return frozenset(a|b for a in first for b in second)


def checked_paths(records,solver):
    if not records:
        return []
    run=subprocess.run([solver,'6'],input=''.join(row+'\n' for row,adj in records),
                       text=True,capture_output=True)
    if run.returncode not in (0,1):
        raise RuntimeError(run.stderr)
    certificates=run.stdout.splitlines()
    if len(records)!=len(certificates):
        raise RuntimeError('missing path records')
    result=[]
    for (_,adj),cert in zip(records,certificates):
        if cert=='?':
            result.append(False)
            continue
        branches=[ord(c)-65 for c in cert[:6]]
        if len(set(branches))!=6 or any(not 0<=v<len(adj) for v in branches):
            raise ValueError('invalid branches')
        used=set(branches);pos=6
        for a,b in combinations(branches,2):
            if adj[a] & (1<<b):
                continue
            stop=cert.index('.',pos)
            inside=[ord(c)-65 for c in cert[pos:stop]]
            if any(v in used or not 0<=v<len(adj) for v in inside) or len(inside)!=len(set(inside)):
                raise ValueError('invalid interiors')
            path=[a,*inside,b]
            if any(not adj[u] & (1<<v) for u,v in zip(path,path[1:])):
                raise ValueError('missing path edge')
            used.update(inside);pos=stop+1
        if pos!=len(cert):
            raise ValueError('unused path data')
        result.append(True)
    return result


def profiles(solver):
    by_edges={}
    for a in range(2,6):
        tested=kept=0
        for edges,rows in all_profiles(a):
            tested+=1
            valid=[i for i,p in enumerate(PARTITIONS) if not edges&EQUAL_PAIRS[p]]
            rejected=[i for i in valid if not can_extend(rows,PARTITIONS[i])]
            if not rejected or near_complete_six(base_graph(edges,rows)):
                continue
            routes=routed_completions(edges,rows)
            # A routing that rules out every bad coloring pattern reduces
            # any proposed minimum counterexample by removing this piece.
            if any(all(fill&EQUAL_PAIRS[PARTITIONS[i]] for i in rejected) for fill in routes):
                continue
            missing=63^edges
            masks=[fill for fill in range(64) if not fill&~missing]
            records=[]
            for fill in masks:
                adj=base_graph(edges|fill,rows)
                records.append((graph6(adj),adj))
            bad={f for f,found in zip(masks,checked_paths(records,solver)) if found}
            if 0 in bad:
                continue
            kept+=1
            for perm in PERMS:
                if relabel_edges(edges,perm)!=edges:
                    continue
                translated=tuple(sorted(RELABELED[perm][row] for row in rows))
                colors=sum(1<<i for i in valid if can_extend(translated,PARTITIONS[i]))
                routed=frozenset(relabel_edges(fill,perm) for fill in routes)
                danger=frozenset(relabel_edges(fill,perm) for fill in bad)
                by_edges.setdefault(edges,{})[(colors,routed,danger)]=Piece(translated,colors,routed,danger)
        print(f'clique size {a}: {tested} canonical profiles, {kept} survived local tests',flush=True)
    return by_edges


def find_incompatible(edges,pieces):
    # A replacement with fewer colorings and weaker linkage can only help
    # a counterexample. All comparisons use the same labeled boundary.
    pieces=[p for p in pieces if not any(q!=p and not q.colors&~p.colors and
            q.routes<=p.routes and q.dangerous<=p.dangerous for q in pieces)]
    valid=sum(1<<i for i,p in enumerate(PARTITIONS) if not edges&EQUAL_PAIRS[p])
    choices={i:tuple(j for j,p in enumerate(pieces) if not p.colors&(1<<i)) for i in members(valid)}
    seen=set();empty=frozenset([0])
    def search(indices,possible):
        if indices in seen:
            return None
        seen.add(indices)
        for i in indices:
            outside=empty
            for j in indices:
                if j!=i:
                    outside=combine(outside,pieces[j].routes)
            if outside & pieces[i].dangerous:
                return None
        if not possible:
            return [pieces[i].rows for i in indices]
        i=min(members(possible),key=lambda j:len(choices[j]))
        for j in choices[i]:
            result=search(tuple(sorted((*indices,j))),possible&pieces[j].colors)
            if result is not None:
                return result
        return None
    found=search((),valid)
    print(f'terminal edges {edges}: {len(pieces)} undominated pieces, {len(seen)} combinations, '
          f'candidate={found}',flush=True)
    return found


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('path_solver',type=Path)
    args=parser.parse_args()
    classes=profiles(args.path_solver)
    for edges,options in sorted(classes.items()):
        if find_incompatible(edges,list(options.values())) is not None:
            raise SystemExit(3)
