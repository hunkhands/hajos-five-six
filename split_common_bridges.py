"""Use connectivity of the dominated remainder in the residual identification models."""
from collections import Counter
from itertools import combinations
from pathlib import Path
import argparse
from edge_neighborhood_leaves import certificates, graph6, join, plus_vertex
from neighborhood_catalogue import adjacency


def subdivide(g,a,b):
    if not g[a] & (1<<b):
        raise ValueError('missing modeled path')
    g[a] ^= 1<<b
    g[b] ^= 1<<a
    plus_vertex(g,(1<<a)|(1<<b))
    return len(g)-1


def variants(row,marks):
    n=ord(row[0])-63
    g=[0]*n
    for i,j in combinations(range(n),2):
        if adjacency(row,i,j):
            join(g,i,j)
    all_marks=(1<<n)-32
    if marks not in (0,all_marks):
        raise ValueError('new residual marking')
    favored=1 if marks else 0
    other=1-favored
    if g[other]!=(1<<favored)|(1<<2)|(1<<3)|(1<<4) or g[favored]&(1<<2):
        raise ValueError('different exceptional hub configuration')
    # All edges incident to either split vertex, xy and the one known
    # vertex-to-apex incidence of every dominated vertex are actual edges.
    virtual=[]
    for i,j in combinations(range(n),2):
        if not g[i]&(1<<j) or i in (3,4) or j in (3,4):
            continue
        if i<3 and j<3 or i==favored and j>=5:
            continue
        virtual.append((i,j))
    # After removing the unfavored hub, u and the two split vertices, all
    # remaining displayed vertices belong to the component of the favored
    # hub. No other virtual edge has both endpoints among the four removed.
    removed=(1<<other)|(1<<2)|(1<<3)|(1<<4)
    if any(removed&(1<<i) and removed&(1<<j) for i,j in virtual):
        raise ValueError('unrepresented virtual path between deleted vertices')
    active=((1<<n)-1)^removed
    seen=1<<favored
    while True:
        old=seen
        for i in range(n):
            if seen&(1<<i):
                seen|=g[i]&active
        if old==seen:
            break
    if seen!=active:
        raise ValueError('different residual components')
    for t_mark in (0,1):
        base=g.copy()
        t=subdivide(base,other,2)
        join(base,t,t_mark)
        for s in range(n):
            if not active&(1<<s):
                continue
            augmented=base.copy()
            join(augmented,t,s)
            yield graph6(augmented)
        for i,j in virtual:
            for s_mark in (0,1):
                augmented=base.copy()
                s=subdivide(augmented,i,j)
                join(augmented,s,s_mark)
                join(augmented,t,s)
                yield graph6(augmented)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('cases',type=Path)
    p.add_argument('finder',type=Path)
    p.add_argument('verifier',type=Path)
    a=p.parse_args()
    models=[]
    for line in a.cases.read_text().splitlines():
        if line.startswith('unresolved '):
            _,row,mark=line.split()
            models.append((row,int(mark)))
    if len(models)!=16:
        raise ValueError('incomplete input of residual models')
    counts=Counter(case for row,mark in models for case in variants(row,mark))
    checked=certificates(list(counts),a.finder,a.verifier)
    missing=[r for r in counts if r not in checked]
    print('models',len(models),'attachments',sum(counts.values()),'unresolved',
          sum(counts[row] for row in missing),'distinct unresolved',len(missing))
    if missing:
        raise RuntimeError('unresolved marked attachment: '+missing[0])

if __name__=='__main__':
    main()
