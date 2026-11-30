"""Check reductions of leaf pieces in the one-exception edge neighborhood."""
from collections import Counter
from functools import lru_cache
from itertools import combinations, product
from pathlib import Path
import argparse
import json
import subprocess
import tempfile
from four_terminal_profiles import members
from four_terminal_trees import graph6, plus_vertex


def join(adj, a, b):
    adj[a] |= 1 << b
    adj[b] |= 1 << a


def pieces():
    # H vertices are numbered from 3. The first b are the boundary in H.
    for b in (0, 1, 2):
        for marks in product((1, 2, 3), repeat=b+1):
            if marks[0] == 2:
                continue  # interchange x and y
            yield from augment('vertex', b, list(marks), [(i,b) for i in range(b)])
        for n, name in ((4, 'K4'), (6, 'K33')):
            if n==4:
                marks_list = [[1 if i in red else 2 for i in range(n)]
                              for red in combinations(range(n),2) if 0 in red]
                edges = list(combinations(range(n),2))
            else:
                # Order the two shores alternately so a two-vertex boundary
                # is an edge of the torso, as required by the split.
                marks_list = [[1,2,1,2,1,2]]
                edges = [(i,j) for i,j in combinations(range(n),2) if i%2 != j%2]
            for marks in marks_list:
                yield from augment(name,b,marks,edges)


def augment(name,b,marks,edges):
    for edge in ((False,True) if b==2 else (False,)):
        for sees_u in range(1<<len(marks)):
            g=[0]*(3+len(marks))
            join(g,0,1)
            for i,j in edges:
                if (i,j)!=(0,1) or b!=2 or edge:
                    join(g,3+i,3+j)
            if edge:
                join(g,3,4)
            for i,mark in enumerate(marks):
                for apex in members(mark):
                    join(g,apex,3+i)
                if sees_u & (1<<i):
                    join(g,2,3+i)
            yield name,3+b,tuple(g)


def four_connected_to_outside(g,b):
    inside=((1<<len(g))-1)^((1<<b)-1)
    part=inside
    while part:
        around=0
        for v in members(part):
            around |= g[v]
        if (around & ~part).bit_count()<4:
            return False
        part=(part-1)&inside
    return True


@lru_cache(maxsize=16384)
def colorings(g,b):
    """All boundary assignments, using colors in their first-appearance order."""
    signatures=set()
    colors=[]
    def visit(v,used):
        if v==len(g):
            signatures.add(tuple(colors[:b]))
            return
        if v>=b and tuple(colors[:b]) in signatures:
            return
        blocked={colors[w] for w in members(g[v] & ((1<<v)-1))}
        for c in range(min(4,used+1)):
            if c in blocked:
                continue
            colors.append(c)
            visit(v+1,max(used,c+1))
            colors.pop()
    visit(0,0)
    return frozenset(signatures)


def reductions(g,b):
    """Remove one interior vertex, optionally retaining a path through it."""
    for v in range(b,len(g)):
        shrink=lambda m: (m & ((1<<v)-1)) | ((m>>(v+1))<<v)
        small=tuple(shrink(mask) for i,mask in enumerate(g) if i!=v)
        yield small
        for u,w in combinations(members(shrink(g[v])),2):
            if not small[u] & (1<<w):
                filled=list(small)
                join(filled,u,w)
                yield tuple(filled)


def reducible(g,b):
    good=colorings(g,b)
    level={g}
    while len(next(iter(level)))>b:
        level={child for parent in level for child in reductions(parent,b)}
        if any(colorings(child,b)<=good for child in level):
            return True
    return False


def outside_neighbors(g, min_five=False):
    """Minimal counts of external neighbors supplied by the color signature."""
    both=sum((m&3)==3 for m in g[3:])
    local_x=sum((m&7)==5 for m in g[3:])
    local_y=sum((m&7)==6 for m in g[3:])
    local_u=sum(bool(m&4) for m in g[3:])
    for total in range(both,3):
        for shared_u in range(total-both+1):
            if min_five and (total!=2 or shared_u!=total-both):
                continue
            min_x=max(0,3-total-local_x)
            min_y=max(0,3-total-local_y)
            min_u=(5 if min_five or total==1 else 4)-local_u-shared_u
            extra=max(0,min_u-min_x-min_y)
            for first in range(extra+1):
                yield ((5,)*(min_x+first)+(6,)*(min_y+extra-first)
                       +(7,)*shared_u+(3,)*(total-both-shared_u))


def star_graph(g, roles):
    expanded=list(g)
    for role in roles:
        plus_vertex(expanded,role)
    return expanded


def contains_four_clique(g):
    return any(all(g[u] & (1<<v) for u,v in combinations(clique,2))
               for clique in combinations(range(len(g)),4))


def exterior_paths(g, roles):
    """A path outside the interior joins a nonedge boundary pair.

    A selected external neighbor may be on the path. Retain exactly those
    selected neighbors in path order, or one other marked vertex if none are
    on the path. Equal roles are interchangeable.
    """
    star=star_graph(g,roles)
    for mark in (1,2):
        graph=star.copy()
        plus_vertex(graph,mark|8|16)
        yield graph6(graph)
    def visit(start,available,graph):
        seen=set()
        for i in available:
            if roles[i] in seen:
                continue
            seen.add(roles[i])
            current=len(g)+i
            extended=graph.copy()
            join(extended,start,current)
            closed=extended.copy()
            join(closed,current,4)
            yield graph6(closed)
            yield from visit(current,available-{i},extended)
    yield from visit(3,set(range(len(roles))),star)


def certificates(records, finder, verifier):
    if not records:
        return set()
    rows=sorted(set(records))
    completed=subprocess.run([finder,'5'],input=''.join(row+'\n' for row in rows),
                             text=True,capture_output=True)
    if completed.returncode not in (0,1):
        raise RuntimeError(completed.stderr)
    proofs=completed.stdout.splitlines()
    if len(rows)!=len(proofs):
        raise ValueError('incomplete witness stream')
    pairs=[(g,p) for g,p in zip(rows,proofs) if p!='?']
    with tempfile.TemporaryDirectory() as name:
        folder=Path(name)
        for order in sorted({ord(g[0])-63 for g,p in pairs}):
            group=[(g,p) for g,p in pairs if ord(g[0])-63==order]
            (folder/'graphs').write_text(''.join(g+'\n' for g,p in group))
            (folder/'proofs').write_text(''.join(p+'\n' for g,p in group))
            subprocess.run([verifier,str(order),'5',str(len(group)),folder/'graphs',folder/'proofs'],
                           capture_output=True,check=True)
    return {g for g,p in pairs}


def exterior_trees(g,b):
    # A component outside the displayed graph attaches to at least four
    # distinct boundary vertices. For each possible four include every
    # reduced tree with those four terminal leaves.
    for ports in combinations(range(b),4):
        whole=sum(1<<i for i in ports)
        enlarged=list(g)
        plus_vertex(enlarged,whole)
        yield graph6(enlarged)
        for v in ports[1:]:
            pair=(1<<ports[0])|(1<<v)
            enlarged=list(g)
            plus_vertex(enlarged,pair)
            plus_vertex(enlarged,(whole ^ pair)|(1<<len(g)))
            yield graph6(enlarged)


def two_color_links(g,colors,first_color,second_color,neighbors):
    """Possible internally disjoint excursions outside the displayed graph."""
    active={v for v,c in enumerate(colors) if c in (first_color,second_color)}
    components=[]
    while active:
        component={min(active)}
        old=set()
        while old!=component:
            old=component.copy()
            for v in old:
                component.update(active.intersection(members(g[v])))
        components.append(component)
        active-=component
    starts={i for i,comp in enumerate(components)
            if any(v in neighbors and colors[v]==first_color for v in comp)}
    ends={i for i,comp in enumerate(components)
          if any(v in neighbors and colors[v]==second_color for v in comp)}
    if starts & ends:
        return {()}
    def travel(i,used):
        if i in ends:
            yield ()
            return
        for j,comp in enumerate(components):
            if j in used or j in starts:
                continue
            for rest in travel(j,used|{j}):
                for a in components[i]:
                    for b in comp:
                        yield ((a,b),)+rest
    return {path for i in starts for path in travel(i,{i})}


def kempe_options(g,vertex,twins_after=None):
    # All neighbors of the degree-four/five vertex lie in this graph.
    others=[i for i in range(len(g)) if i!=vertex]
    small=tuple(sum(1<<j for j,w in enumerate(others) if g[v]&(1<<w)) for v in others)
    neighbors={i for i,v in enumerate(others) if g[vertex]&(1<<v)}
    for colors in colorings(small,len(small)):
        if twins_after is not None and any(
                colors[i]>colors[j] for i,j in combinations(range(len(others)),2)
                if others[i]>=twins_after and small[i]==small[j]):
            continue
        if len({colors[v] for v in neighbors})!=4:
            continue
        pairings=[]
        for second in (1,2,3):
            third,fourth=sorted({1,2,3}-{second})
            one=two_color_links(small,colors,0,second,neighbors)
            two=two_color_links(small,colors,third,fourth,neighbors)
            options=set()
            for left in one:
                for right in two:
                    graph=list(g)
                    for a,b in left+right:
                        join(graph,others[a],others[b])
                    options.add(graph6(graph))
            if not options:
                raise ValueError('no possible path between distinct color classes')
            pairings.append(options)
        yield pairings


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('finder',type=Path)
    parser.add_argument('verifier',type=Path)
    parser.add_argument('--survivors',type=Path)
    parser.add_argument('--extra-relays',type=int,default=2)
    a=parser.parse_args()
    items=list(pieces())
    totals=Counter()
    keep=[]
    for name,b,g in items:
        if four_connected_to_outside(g,b):
            keep.append((name,b,g))
    models=certificates([graph6(g) for _,_,g in keep],a.finder,a.verifier)
    remaining=[]
    for name,b,g in keep:
        if contains_four_clique(g):
            totals[name,'four-clique']+=1
        elif graph6(g) in models:
            totals[name,'subdivision']+=1
        elif reducible(g,b):
            totals[name,'reducible']+=1
        else:
            remaining.append((name,b,g))
    trees={item:list(exterior_trees(item[2],item[1])) for item in remaining}
    found=certificates([row for rows in trees.values() for row in rows],a.finder,a.verifier)
    star_checks={item:[graph6(star_graph(item[2],roles)) for roles in outside_neighbors(item[2])]
                 for item,rows in trees.items()
                 if not rows or not all(row in found for row in rows)}
    witnessed=certificates([row for rows in star_checks.values() for row in rows],a.finder,a.verifier)
    paths={}
    for item,rows in star_checks.items():
        name,b,g=item
        if b==5 and not (g[3]&16) and any(row not in witnessed for row in rows):
            paths[item]=[path for roles in outside_neighbors(g) if graph6(star_graph(g,roles)) not in witnessed
                         for path in exterior_paths(g,roles)]
    routed=certificates([p for graphs in paths.values() for p in graphs],a.finder,a.verifier)
    kempe={}
    for item,rows in star_checks.items():
        name,b,g=item
        if name=='vertex' and any(row not in witnessed for row in rows) and (
                item not in paths or any(p not in routed for p in paths[item])):
            kempe[item]=list(kempe_options(g,b))
    linked=certificates([p for cases in kempe.values() for case in cases
                         for pairing in case for p in pairing],a.finder,a.verifier)
    @lru_cache(maxsize=None)
    def relay_kempe(g,b,roles):
        graph=tuple(star_graph(g,roles))
        if contains_four_clique(graph):
            return True
        cases=list(kempe_options(graph,b,len(g)))
        checked=certificates([p for case in cases for pairing in case for p in pairing],a.finder,a.verifier)
        return all(any(options<=checked for options in case) for case in cases)
    survivors=[]
    high=[]
    for item,rows in trees.items():
        name,b,g=item
        if rows and all(row in found for row in rows):
            totals[name,'tree']+=1
        elif all(row in witnessed for row in star_checks[item]):
            totals[name,'neighbors']+=1
        elif item in paths and all(p in routed for p in paths[item]):
            totals[name,'path']+=1
        elif item in kempe and all(any(options<=linked for options in case) for case in kempe[item]):
            totals[name,'Kempe']+=1
        elif item in kempe and all(
                graph6(star_graph(g,roles)) in witnessed or
                any(relay_kempe(g,b,choice) for size in range(1,min(a.extra_relays,len(roles))+1)
                    for choice in sorted(set(combinations(roles,size))))
                for roles in outside_neighbors(g)):
            totals[name,'relay-Kempe']+=1
        else:
            totals[name,'open']+=1
            survivors.append(dict(piece=name,boundary=b,graph=g))
            if name=='vertex' and g[-1].bit_count()==5:
                unclosed=[]
                for roles in outside_neighbors(g,True):
                    if not any(relay_kempe(g,b,choice)
                               for size in range(1,min(3,len(roles))+1)
                               for choice in sorted(set(combinations(roles,size)))):
                        unclosed.append(roles)
                if unclosed:
                    high.append((g,unclosed))
    if a.survivors:
        a.survivors.write_text(json.dumps(survivors))
    print('profiles',len(items),'meet connectivity',len(keep))
    for name in ('vertex','K4','K33'):
        print(name,{stage:totals[name,stage] for stage in ('four-clique','subdivision','reducible','tree','neighbors','path','Kempe','relay-Kempe','open')})
    print('Minimum degree five, both degree-two vertices common:',len(high),'unresolved profiles')
    for g,roles in high:
        print('  terminals',[s&7 for s in g[3:-1]],'terminal edge',bool(g[3]&16),'external roles',roles)

if __name__=='__main__':
    main()
