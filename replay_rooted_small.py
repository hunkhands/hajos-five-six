"""Fix a maximum-degree vertex and exhaust its nonneighbors at order 14 or 15."""
import argparse
from pathlib import Path
import subprocess
from four_terminal_trees import graph6
from neighborhood_catalogue import adjacency


def run(work, target, degree, family, catalogue, extender, labelg):
    far = target-1-degree
    if family == 'clique' and far >= 6:
        print(f'Far clique has {far} vertices and contains K6.', flush=True)
        return
    work.mkdir(parents=True, exist_ok=True)
    def stage(n):
        return work/f'order-{n}.g6'
    with catalogue.open() as inp, stage(degree+1).open('w') as out:
        for row in inp:
            if ord(row[0])-63 != degree:
                raise ValueError('wrong neighborhood order')
            near = [(1 << (degree+1))-2] + [1]*degree
            for v in range(degree):
                for u in range(v):
                    if adjacency(row, u, v):
                        near[v+1] |= 1 << (u+1)
                        near[u+1] |= 1 << (v+1)
            print(graph6(near), file=out)
    for n in range(degree+1, target):
        raw=work/f'order-{n+1}.raw'
        with stage(n).open('rb') as inp, raw.open('wb') as out:
            subprocess.run([extender, str(target), str(degree), family], stdin=inp, stdout=out, check=True)
        # Mark the second-to-last vertex so only the chosen pair has to be
        # nonadjacent. Existing color z permits arbitrary old relabelings.
        partition='A'+'z'*n
        if family=='pair' and n+1==target-1:
            partition='A'+'z'*(n-1)+'Y'
        with stage(n+1).open('wb') as out:
            lab=subprocess.Popen([labelg, '-q', '-f'+partition, raw], stdout=subprocess.PIPE)
            with lab.stdout:
                subprocess.run(['env','LC_ALL=C','sort','-u'],stdin=lab.stdout,stdout=out,check=True)
            if lab.wait():
                raise RuntimeError('canonicalization failed')
        with stage(n+1).open() as data:
            rows=0
            for record in data:
                if sum(adjacency(record,0,v) for v in range(1,n+1))!=degree:
                    raise ValueError('distinguished center lost')
                if family=='pair' and n+1==target-1 and adjacency(record,0,1):
                    raise ValueError('distinguished nonneighbor lost')
                rows+=1
        print(f'order {n+1}, target {target}, maximum {degree}, {family}: {rows} rooted graphs',flush=True)
        if not rows:
            break


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('work',type=Path)
    p.add_argument('target',type=int,choices=(14,15))
    p.add_argument('degree',type=int,choices=range(6,10))
    p.add_argument('family',choices=('pair','clique'))
    p.add_argument('catalogue',type=Path)
    p.add_argument('extender',type=Path)
    p.add_argument('labelg',type=Path)
    run(**vars(p.parse_args()))
