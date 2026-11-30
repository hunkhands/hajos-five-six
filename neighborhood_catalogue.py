"""Enumerate allowed neighborhoods up to isomorphism; nauty tools are passed explicitly."""
import argparse
from itertools import combinations
from pathlib import Path
import subprocess


def adjacency(record,u,v):
    if u>v:
        u,v=v,u
    i=v*(v-1)//2+u
    return (ord(record[1+i//6])-63)>>(5-i%6)&1


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('directory',type=Path)
    p.add_argument('extender',type=Path)
    p.add_argument('nauty',type=Path)
    p.add_argument('--through', type=int, default=12)
    a=p.parse_args()
    a.directory.mkdir(parents=True,exist_ok=True)
    path=lambda n:a.directory/f'neighbors-{n}.g6'
    initial=subprocess.run([a.nauty/'geng','-q','5'],text=True,capture_output=True,check=True).stdout.splitlines()
    if len(initial)!=34:
        raise ValueError('wrong five-vertex catalogue size')
    with path(5).open('w') as out:
        for row in initial:
            if all(adjacency(row,u,v) for u,v in combinations(range(5),2)):
                continue
            if any(not any(adjacency(row,u,v) for u,v in combinations(four,2)) for four in combinations(range(5),4)):
                continue
            print(row,file=out)
    for n in range(5,a.through):
        raw=a.directory/f'neighbors-{n+1}.raw'
        with path(n).open('rb') as src,raw.open('wb') as dst:
            subprocess.run([a.extender,str(n),'0','5'],stdin=src,stdout=dst,check=True)
        with path(n+1).open('wb') as dst:
            canon=subprocess.Popen([a.nauty/'labelg','-q',raw],stdout=subprocess.PIPE)
            with canon.stdout:
                subprocess.run(['env','LC_ALL=C','sort','-u'],stdin=canon.stdout,stdout=dst,check=True)
            if canon.wait()!=0:
                raise RuntimeError('canonicalization failed')
        with path(n+1).open('rb') as out:
            print(f'order {n+1}: {sum(1 for _ in out)} representatives',flush=True)

if __name__=='__main__':
    main()
