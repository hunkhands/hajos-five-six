"""Extend a marked vertex's nonneighbors to order sixteen using five independent color triples."""
import argparse
import shutil
from pathlib import Path
import subprocess
from four_terminal_trees import graph6
from neighborhood_catalogue import adjacency


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('work',type=Path)
    p.add_argument('base',type=Path,help='verified remaining alpha-two graphs on 15 minus degree vertices')
    p.add_argument('extender',type=Path)
    p.add_argument('labelg',type=Path)
    p.add_argument('--degree',type=int,choices=range(5,11),default=5)
    p.add_argument('--pairs',type=int,help='number of nonneighbor pairs among the five color triples')
    p.add_argument('--bounded',action='store_true',help='apply the twelve-core and maximum-degree-ten exclusions')
    p.add_argument('--no-five',action='store_true',help='use the sixteen-vertex 5-connectivity and five-clique exclusion')
    p.add_argument('--maximum-eight',action='store_true',help='use after excluding maximum degree nine at order sixteen')
    p.add_argument('--seed',type=Path,help='resume from a completed rooted stage for this shape')
    a=p.parse_args();a.work.mkdir(parents=True,exist_ok=True)
    if a.degree>6 and (a.pairs is None or not a.no_five):
        p.error('above degree six supply --pairs and --no-five')
    far=15-a.degree
    def file(n):return a.work/f'center-at{n}.g6'
    with a.base.open() as data,file(far+1).open('w') as out:
        for row in data:
            if ord(row[0])-63!=far:raise ValueError('wrong base order')
            adj=[0]*(far+1)
            for v in range(far):
                for u in range(v):
                    if adjacency(row,u,v):adj[v+1]|=1<<(u+1);adj[u+1]|=1<<(v+1)
            print(graph6(adj),file=out)
    start=far+1
    if a.seed:
        with a.seed.open() as data:
            first=data.readline()
        if not first:
            raise ValueError('a nonempty rooted seed is required')
        start=ord(first[0])-63
        if not far+1<=start<=15:
            raise ValueError('invalid seed order')
        shutil.copyfile(a.seed,file(start))
    for n in range(start,16):
        raw=a.work/f'center-at{n+1}.raw'
        with file(n).open('rb') as inp,raw.open('wb') as out:
            mode='degree-five' if a.degree==5 else 'degree-six'
            if a.pairs is not None:
                mode=('tight-triples' if a.maximum_eight else 'triples')+f'-{a.degree}-{a.pairs}'
            bounds='-3' if a.no_five else '-2' if a.bounded else '-1'
            subprocess.run([a.extender,str(n),bounds,'6',mode],stdin=inp,stdout=out,check=True)
        with file(n+1).open('wb') as out:
            canon=subprocess.Popen([a.labelg,'-q','-fA'+'z'*n,raw],stdout=subprocess.PIPE)
            with canon.stdout:
                subprocess.run(['env','LC_ALL=C','sort','-u'],stdin=canon.stdout,stdout=out,check=True)
            if canon.wait()!=0:raise RuntimeError('canonicalization failed')
        with file(n+1).open() as data:
            count=0
            for row in data:
                if sum(adjacency(row,0,v) for v in range(1,n+1))!=n-far:
                    raise ValueError('distinguished center lost')
                count+=1
        print(f'order {n+1}: {count} rooted candidates',flush=True)

if __name__=='__main__':main()
