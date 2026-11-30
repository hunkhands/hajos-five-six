"""Run every deletion-color pattern for a chosen minimum degree on sixteen vertices."""
import argparse
from pathlib import Path
import subprocess
import sys


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('work',type=Path)
    p.add_argument('degree',type=int,choices=range(6,11))
    p.add_argument('alpha_two',type=Path)
    p.add_argument('extender',type=Path)
    p.add_argument('labelg',type=Path)
    p.add_argument('--maximum-eight',action='store_true',help='apply the completed maximum-degree-nine exclusion')
    a = p.parse_args()
    a.work.mkdir(parents=True,exist_ok=True)
    far=15-a.degree
    for pairs in range(max(0,far-5),far//2+1):
        singles=far-2*pairs
        empty=5-singles-pairs
        print(f'degree {a.degree}, far blocks: {empty} empty, {singles} single, {pairs} pairs',flush=True)
        folder=a.work/f'd{a.degree}-p{pairs}'
        job=[sys.executable,Path(__file__).with_name('ten_nonneighbors.py'),folder,a.alpha_two,
             a.extender,a.labelg,'--degree',str(a.degree),'--pairs',str(pairs),'--no-five']
        if a.maximum_eight:
            job.append('--maximum-eight')
        subprocess.run(job,check=True)
        if (folder/'center-at16.g6').stat().st_size:
            raise RuntimeError(f'unresolved graph in {folder}')


if __name__=='__main__':
    main()
