"""Reproduce the 12-vertex K4-free core theorem against McKay's source data."""
import argparse
import gzip
import hashlib
from pathlib import Path
import shutil
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
EXPECTED_SOURCE = '4cc7e477d544808d260c61422fe7017dd57d683ac7cc56262dbe991f8463e18f'
EXPECTED_REMAINDERS = {12:226219, 13:386156, 14:97860, 15:5883, 16:0}


def run(source, destination, command, allowed=(0,)):
    with source.open('rb') as inp, destination.open('wb') as out:
        result = subprocess.run(command, stdin=inp, stdout=out)
    if result.returncode not in allowed:
        raise RuntimeError(f'{command[0]} exited with {result.returncode}')


def records(path):
    with path.open('rb') as stream:
        return sum(1 for _ in stream)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('catalogue', type=Path, help='published r44_12.g6.gz')
    parser.add_argument('--compiler', default='c++')
    args = parser.parse_args()
    if hashlib.sha256(args.catalogue.read_bytes()).hexdigest() != EXPECTED_SOURCE:
        raise ValueError('source catalogue hash mismatch')
    with tempfile.TemporaryDirectory() as temp:
        scratch = Path(temp)
        binaries = {}
        for name in ('critical','ramsey_frontier','extend_independence_three'):
            binaries[name] = scratch/name
            subprocess.run([args.compiler,'-std=c++17','-O3',HERE/(name+'.cpp'),'-o',binaries[name]],check=True)
        graphs = scratch/'12.g6'
        with gzip.open(args.catalogue,'rb') as inp, graphs.open('wb') as out:
            shutil.copyfileobj(inp,out)
        proofs = scratch/'12.paths'
        run(graphs, proofs, [binaries['critical'],'6'], (0,1))
        frontier = scratch/'12.remaining'
        run(graphs,frontier,[binaries['ramsey_frontier'],'verify','12','1449166',proofs])
        for n,expected in EXPECTED_REMAINDERS.items():
            if records(frontier) != expected:
                raise ValueError(f'wrong number of remaining graphs on {n} vertices')
            if n in (14,15):
                candidates=scratch/f'{n}.uncolored'
                run(frontier,candidates,[binaries['ramsey_frontier'],'color'])
            if n<16:
                next_frontier=scratch/f'{n+1}.remaining'
                run(frontier,next_frontier,[binaries['extend_independence_three'],str(n)])
                frontier=next_frontier
        print('All graph, path, coloring and frontier counts verified.')

if __name__=='__main__':
    main()
