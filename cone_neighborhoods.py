"""Use an independently generated TK5-free neighborhood as the link of vertex 0."""
import argparse
from pathlib import Path
import subprocess
from four_terminal_trees import graph6
from neighborhood_catalogue import adjacency


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('work',type=Path)
    p.add_argument('degree',type=int)
    p.add_argument('catalogue',type=Path)
    p.add_argument('extender',type=Path)
    p.add_argument('color',type=Path)
    p.add_argument('labelg',type=Path)
    p.add_argument('--through',type=int,default=16)
    p.add_argument('--bounded',action='store_true',help='apply the independently established twelve-core and maximum-degree-ten bounds')
    p.add_argument('--sixteen',action='store_true',help='fix maximum degree and use the minimum-edge sixteen-vertex bounds')
    a=p.parse_args();a.work.mkdir(parents=True,exist_ok=True)
    def data(n): return a.work/f'cone{a.degree}-at{n}.g6'
    with a.catalogue.open() as inp,data(a.degree+1).open('w') as out:
        for record in inp:
            if ord(record[0])-63!=a.degree: raise ValueError('wrong neighborhood order')
            adj=[(1<<(a.degree+1))-2]+[1]*a.degree
            for v in range(a.degree):
                for u in range(v):
                    if adjacency(record,u,v):
                        adj[v+1]|=1<<(u+1);adj[u+1]|=1<<(v+1)
            print(graph6(adj),file=out)
    # The optional criticality filter in the extender discards every K6 minus
    # one edge, including those already present at the start of a stage.
    for n in range(a.degree+1,a.through):
        raw=a.work/f'cone{a.degree}-at{n+1}.raw'
        with data(n).open('rb') as inp,raw.open('wb') as out:
            bounds='-3' if a.sixteen else '-2' if a.bounded else '-1'
            mode=f'cone-sixteen-{a.degree}' if a.sixteen else 'fixed-apex'
            subprocess.run([a.extender,str(n),bounds,'6',mode],stdin=inp,stdout=out,check=True)
        with data(n+1).open('wb') as out:
            canon=subprocess.Popen([a.labelg,'-q','-fA'+'z'*n,raw],stdout=subprocess.PIPE)
            with canon.stdout:
                subprocess.run(['env','LC_ALL=C','sort','-u'],stdin=canon.stdout,stdout=out,check=True)
            if canon.wait()!=0:raise RuntimeError('canonicalization failed')
        with data(n+1).open() as f:
            count=0
            for row in f:
                if sum(adjacency(row,0,v) for v in range(1,n+1))!=a.degree:
                    raise ValueError('canonicalization failed to preserve the distinguished vertex')
                count+=1
        print(f'degree {a.degree} at order {n+1}: {count} rooted types',flush=True)
        if n+1>=14 and (not a.sixteen or n+1==16):
            with data(n+1).open('rb') as inp,(a.work/f'cone{a.degree}-at{n+1}.candidates').open('wb') as out:
                subprocess.run([a.color,'color'],stdin=inp,stdout=out,check=True)

if __name__=='__main__':main()
