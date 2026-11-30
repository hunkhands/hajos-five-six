"""Search edge-minimal independence-three counterexamples by their maximum degree."""
import argparse
import subprocess
from pathlib import Path
from four_terminal_trees import graph6
from neighborhood_catalogue import adjacency


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('work', type=Path)
    p.add_argument('degree', type=int, choices=range(6, 11))
    p.add_argument('bases', type=Path, help='all graphs with independence at most two on 15-degree vertices')
    p.add_argument('extender', type=Path)
    p.add_argument('labelg', type=Path)
    p.add_argument('--through', type=int, default=16)
    a = p.parse_args()
    a.work.mkdir(parents=True, exist_ok=True)
    far = 15 - a.degree
    def data(n):
        return a.work / f'max{a.degree}-at{n}.g6'
    with a.bases.open() as src, data(far + 1).open('w') as dst:
        for row in src:
            if ord(row[0])-63 != far:
                raise ValueError('wrong base order')
            adj = [0] * (far + 1)
            for v in range(far):
                for u in range(v):
                    if adjacency(row, u, v):
                        adj[u+1] |= 1 << (v+1)
                        adj[v+1] |= 1 << (u+1)
            print(graph6(adj), file=dst)
    for n in range(far+1, a.through):
        raw = a.work / f'max{a.degree}-at{n+1}.raw'
        with data(n).open('rb') as inp, raw.open('wb') as out:
            subprocess.run([a.extender,str(n),'-3','6',f'max-degree-{a.degree}'],stdin=inp,stdout=out,check=True)
        # Fix the center and each vertex of its fully known nonneighborhood.
        # Thus numerical neighbor masks on the latter keep their ordering.
        partition = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'[:far+1] + 'z'*(n-far)
        with data(n+1).open('wb') as dst:
            canon = subprocess.Popen([a.labelg,'-q','-f'+partition,raw],stdout=subprocess.PIPE)
            with canon.stdout:
                subprocess.run(['env','LC_ALL=C','sort','-u'],stdin=canon.stdout,stdout=dst,check=True)
            if canon.wait():
                raise RuntimeError('canonicalization failed')
        with data(n+1).open() as src:
            count = 0
            for row in src:
                if any(adjacency(row,0,v) != (v>far) for v in range(1,n+1)):
                    raise ValueError('canonicalization moved a distinguished vertex')
                count += 1
        print(f'maximum degree {a.degree}, order {n+1}: {count} candidates',flush=True)
        if not count:
            break


if __name__ == '__main__':
    main()
