"""Build six-chromatic candidates from five edge-color signals and paired gates."""
from itertools import combinations, permutations, product
from pathlib import Path
import argparse
import random
from four_terminal_trees import graph6


PAIRS=tuple(combinations(range(5),2))


def make_network(gates,omit=4,cap=True):
    # A dangling edge is specified by its sole non-leaf endpoint. Attaching
    # it later keeps that edge as an internal edge of the growing multigraph.
    ends=[0]*5
    edges=[]
    for i,(a,b) in enumerate(gates):
        u,v=2*i+1,2*i+2
        edges.extend([(ends[a],u),(ends[b],v),(u,v),(u,v),(u,v)])
        ends[a],ends[b]=u,v
    # Baseline has four terminals in positions 0..3 and the omitted edge can
    # always be restored with the fifth edge color at its unique endpoint.
    boundary=[w for w in range(5) if w!=omit]
    high=2*len(gates)+1
    primal=[(ends[w],high+i) for i,w in enumerate(boundary)]+edges
    n=len(primal);adj=[0]*(n+(2 if cap else 0))
    def edge(i,j):
        adj[i]|=1<<j
        adj[j]|=1<<i
    for j,(a,b) in enumerate(primal):
        for i,(c,d) in enumerate(primal[:j]):
            if a in (c,d) or b in (c,d):
                edge(i,j)
    if cap:
        edge(n,n+1)
        for j in (n,n+1):
            for i in range(4):
                edge(i,j)
    return adj


def canonical_sequences(length):
    # Each coordinate permutation that fixes the omitted signal gives an
    # isomorphism. Keep one member of each orbit, prefix by prefix.
    perms=[(*p,4) for p in permutations(range(4))]
    relabel=[[PAIRS.index(tuple(sorted((p[a],p[b])))) for a,b in PAIRS] for p in perms]
    def extend(prefix,remaining,group):
        if not remaining:
            yield tuple(PAIRS[i] for i in prefix)
            return
        for pair in range(10):
            if any(g[pair]<pair for g in group):
                continue
            yield from extend((*prefix,pair),remaining-1,[g for g in group if g[pair]==pair])
    yield from extend((),length,relabel)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('length',type=int)
    p.add_argument('graphs',type=Path)
    p.add_argument('--sample',type=int)
    p.add_argument('--seed',type=int,default=1183)
    p.add_argument('--uncapped',action='store_true')
    args=p.parse_args()
    rand=random.Random(args.seed)
    sequences=(tuple(rand.choice(PAIRS) for j in range(args.length)) for _ in range(args.sample)) if args.sample else canonical_sequences(args.length)
    seen=set()
    with args.graphs.open('w') as out:
        for gates in sequences:
            adj=make_network(gates,cap=not args.uncapped)
            row=graph6(adj)
            if row not in seen:
                seen.add(row)
                print(row,file=out)
    print(len(seen),'distinct labeled records')


if __name__=='__main__':
    main()
