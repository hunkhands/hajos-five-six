"""Synthesize six-chromatic graphs from conflicting restrictions on a small color palette."""
import argparse
from itertools import combinations
import random
import sys
from pathlib import Path
from four_terminal_trees import graph6
from glued_bases import adjacency_list


def palette(adj):
    colors=[]
    partitions=[]
    def visit(v,used):
        if v==len(adj):
            partitions.append(tuple(colors));return
        for c in range(min(5,used+1)):
            if any(colors[u]==c and adj[v]&(1<<u) for u in range(v)):
                continue
            colors.append(c);visit(v+1,max(used,c+1));colors.pop()
    visit(0,0)
    universe=(1<<len(partitions))-1
    options=[[universe]*5 for _ in range(1<<len(adj))]
    for i,pattern in enumerate(partitions):
        for mask in range(1,1<<len(adj)):
            for v,c in enumerate(pattern):
                if mask & (1<<v):
                    options[mask][c] &= ~(1<<i)
    return universe,options


def possible_colors(rows,options,universe):
    states={0:universe}
    for row in rows:
        following={}
        for used,patterns in states.items():
            left=31^used
            while left:
                bit=left&-left;left^=bit
                good=patterns&options[row][bit.bit_length()-1]
                if good:
                    target=used|bit
                    following[target]=following.get(target,0)|good
        states=following
    result=0
    for m in states.values():
        result |= m
    return result


def dense_sets(adj):
    out=[]
    for mask in range(1<<len(adj)):
        k=mask.bit_count()
        if not 1<=k<=6: continue
        missing=sum((mask&~adj[v]).bit_count()-1 for v in range(len(adj)) if mask&(1<<v))//2
        if missing<=1:
            out.append((mask,6-k,1-missing))
    return out


def has_dense_six(rows,dense):
    for mask,need,spare in dense:
        if need>len(rows): continue
        if not need: return True
        full=almost=0
        for row in rows:
            lost=(mask&~row).bit_count()
            full+=lost==0;almost+=lost==1
        if full>=need or (spare and full==need-1 and almost):
            return True
    return False


def assemble(adj,collection):
    graph=adj.copy()
    for rows in collection:
        start=len(graph)
        for row in rows:
            v=len(graph)
            mask=row|(((1<<v)-1)^((1<<start)-1))
            for u in range(v):
                if mask&(1<<u): graph[u] |= 1<<v
            graph.append(mask)
    return graph


def generate(adj,rng,attempts,limit):
    t=len(adj);universe,options=palette(adj)
    dense=dense_sets(adj)
    if not universe or has_dense_six((),dense): return
    available={a:[m for m in range(1<<t) if m.bit_count()>=6-a] for a in range(1,6)}
    pool=[];seen_rows=set()
    choices={i:[] for i in range(universe.bit_length())}
    for _ in range(attempts):
        a=rng.randrange(1,6)
        if not available[a]: continue
        rows=tuple(sorted(rng.choices(available[a],k=a)))
        if rows in seen_rows: continue
        seen_rows.add(rows)
        if has_dense_six(rows,dense): continue
        good=possible_colors(rows,options,universe)
        if good in (0,universe): continue
        ident=len(pool);pool.append((rows,good))
        bad=universe^good
        while bad:
            b=bad&-bad;bad^=b;choices[b.bit_length()-1].append(ident)
    if any(not opts for opts in choices.values()): return
    seen=set()
    for _ in range(limit*16):
        if len(seen)>=limit: break
        selected=[];possible=universe
        while possible:
            # Bias toward the most difficult remaining coloring, varying
            # which restrictions are selected from the available pieces.
            bits=[i for i in choices if possible&(1<<i)]
            i=min(rng.sample(bits,min(4,len(bits))),key=lambda j:len(choices[j]))
            pick=rng.choice(choices[i]);selected.append(pick)
            possible &= pool[pick][1]
        rng.shuffle(selected)
        for p in selected.copy():
            other=universe
            for q in selected:
                if q!=p: other &= pool[q][1]
            if not other: selected.remove(p)
        key=tuple(sorted(selected))
        if key in seen: continue
        seen.add(key)
        rows=[pool[p][0] for p in key]
        if not 14<=t+sum(map(len,rows))<=30: continue
        yield graph6(assemble(adj,rows))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('graphs',type=Path)
    p.add_argument('--seed',type=int,required=True)
    p.add_argument('--attempts',type=int,default=10000)
    p.add_argument('--limit',type=int,default=1500)
    a=p.parse_args();rng=random.Random(a.seed)
    data=a.graphs.read_text().splitlines();rng.shuffle(data)
    total=0
    for idx,row in enumerate(data):
        start=total
        for graph in generate(adjacency_list(row),rng,a.attempts,a.limit):
            print(graph);total+=1
        if idx%5==0:
            print(f'terminal graph {idx+1}/{len(data)}, new {total-start}, cumulative {total}',file=sys.stderr,flush=True)
    print(f'generated {total} six-chromatic graphs',file=sys.stderr)
