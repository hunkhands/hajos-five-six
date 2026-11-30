"""Generate overlapping five-critical graphs as bases for an exhaustive one-vertex extension."""
import argparse
import random
from itertools import combinations
from pathlib import Path
from four_terminal_trees import graph6
from neighborhood_catalogue import adjacency


def adjacency_list(record):
    n=ord(record[0])-63
    result=[0]*n
    for i,j in combinations(range(n),2):
        if adjacency(record,i,j):
            result[i] |= 1<<j
            result[j] |= 1<<i
    return result


def boundary(adj, subset):
    return tuple((adj[a] >> b) & 1 for a,b in combinations(subset,2))


def glue(left, right, first, second):
    mapping=dict(zip(second,first))
    for v in range(len(right)):
        if v not in mapping:
            mapping[v]=len(left)+len(mapping)-len(first)
    merged=left.copy()+[0]*(len(right)-len(first))
    for i,j in combinations(range(len(right)),2):
        if right[i] & (1<<j):
            a,b=mapping[i],mapping[j]
            merged[a] |= 1<<b
            merged[b] |= 1<<a
    return merged


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('pool',type=Path)
    p.add_argument('--seed',type=int,required=True)
    p.add_argument('--count',type=int,required=True)
    a=p.parse_args()
    rng=random.Random(a.seed)
    by_order={}
    for row in a.pool.read_text().splitlines():
        adj=adjacency_list(row)
        by_order.setdefault(len(adj),[]).append(adj)
    orders=list(by_order)
    made=0
    while made<a.count:
        left=rng.choice(by_order[rng.choice(orders)])
        right=rng.choice(by_order[rng.choice(orders)])
        t=rng.choice((2,3,3,4,4,4,5,5,6,7))
        if t>=min(len(left),len(right)) or len(left)+len(right)-t<13:
            continue
        first=rng.sample(range(len(left)),t)
        pattern=boundary(left,first)
        # Matching the two induced boundary graphs avoids accidentally
        # adding extra edges to the known critical pieces. Also sample
        # some unmatched boundaries, which give a broader range of bases.
        matched=rng.random()<0.8
        for _ in range(32 if matched else 1):
            second=rng.sample(range(len(right)),t)
            if not matched or boundary(right,second)==pattern:
                print(graph6(glue(left,right,first,second)))
                made+=1
                break


if __name__=='__main__':
    main()
