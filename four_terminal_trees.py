"""Test the four possible reduced trees connecting all separator vertices through D."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile
from four_terminal_profiles import EQUAL_PAIRS, base_graph, classify, members


def graph6(adj):
    n = len(adj)
    words = [0] * ((n*(n-1)//2+5)//6)
    for v in range(n):
        for u in range(v):
            offset = v*(v-1)//2 + u
            words[offset//6] |= (adj[v] >> u & 1) << (5-offset%6)
    return ''.join(chr(63+x) for x in [n, *words])


def plus_vertex(adj, neighbors):
    v = len(adj)
    for w in members(neighbors):
        adj[w] |= 1 << v
    adj.append(neighbors)


def tree_graphs(item):
    adj = base_graph(item['edges'], item['rows'])
    star = adj.copy()
    plus_vertex(star, 15)
    yield graph6(star)
    for pair in (3, 5, 9):
        tree = adj.copy()
        plus_vertex(tree, pair)
        plus_vertex(tree, (15 ^ pair) | (1 << len(adj)))
        yield graph6(tree)


def filter_trees(profiles, finder, verifier):
    items = list(profiles)
    graphs = [g for item in items for g in tree_graphs(item)]
    proc = subprocess.run([finder, '6'], input='\n'.join(graphs)+'\n', text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if proc.returncode not in (0, 1):
        raise RuntimeError(proc.stderr)
    certs = proc.stdout.splitlines()
    if len(certs) != len(graphs):
        raise ValueError('a tree graph has no corresponding output')
    with tempfile.TemporaryDirectory() as temp:
        p = Path(temp)
        for n in sorted({ord(g[0])-63 for g in graphs}):
            positives = [(g,c) for g,c in zip(graphs,certs) if ord(g[0])-63==n and c!='?']
            if not positives:
                continue
            (p/'graphs').write_text(''.join(g+'\n' for g,c in positives))
            (p/'proofs').write_text(''.join(c+'\n' for g,c in positives))
            subprocess.run([verifier,str(n),'6',str(len(positives)),p/'graphs',p/'proofs'],
                           check=True, stdout=subprocess.PIPE)
    return [item for i,item in enumerate(items) if '?' in certs[4*i:4*i+4]]


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('finder')
    parser.add_argument('verifier')
    parser.add_argument('output', help='writes each surviving clique order, terminal edge mask, forced-apart nonedges, and clique-vertex neighborhood masks')
    parser.add_argument('--profiles', help='previous JSON from four_terminal_profiles.py')
    args=parser.parse_args()
    data=json.loads(Path(args.profiles).read_text()) if args.profiles else {str(a):classify(a)[1] for a in range(2,6)}
    with open(args.output,'w') as out:
        for a in range(2,6):
            result=filter_trees(data[str(a)],args.finder,args.verifier)
            print(f'clique size {a}: {len(result)} of {len(data[str(a)])} profiles remain')
            for it in result:
                possible_equal = 0
                for partition in it['possible_partitions']:
                    possible_equal |= EQUAL_PAIRS[tuple(partition)]
                forced = 63 & ~(possible_equal | it['edges'])
                print(a,it['edges'],forced,*it['rows'],file=out)
