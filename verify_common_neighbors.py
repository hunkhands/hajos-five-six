"""Check Claude's obstruction to a common cycle and its five-branch certificate."""
from itertools import combinations, product


def main():
    vertices = ('p', 'q', 'm', 'm2', 'z1', 'z2', 'z3')
    edges = {frozenset(pair) for pair in (
        ('p','q'), ('p','m'), ('q','m'), ('p','m2'), ('q','m2'),
        ('p','z1'), ('q','z1'), ('p','z2'), ('m','z2'), ('q','z3'), ('m2','z3'))}

    def adjacent(u, v):
        return frozenset((u, v)) in edges

    colorings = []
    for remaining in product(range(3), repeat=5):
        c = dict(zip(vertices, (0, 1, *remaining)))
        if all(c[u]!=c[v] for u,v in map(tuple,edges)):
            colorings.append(c)
    assert len(colorings)==1 and len({colorings[0][v] for v in vertices[-3:]})==3

    def common_cycle(path):
        end = path[-1]
        if len(path)>2 and adjacent(end,path[0]) and all(z in path for z in vertices[-3:]):
            return True
        return any(common_cycle(path+(v,)) for v in vertices if v not in path and adjacent(end,v))

    assert not common_cycle(('z1',))
    edges.update(frozenset(('x', v)) for v in (*vertices, 'y'))
    edges.update(frozenset(('y', z)) for z in vertices[-3:])
    # Fix x and y to distinct colors; the universal x forbids its color on W.
    for assignment in product((1,2,3), repeat=7):
        c = dict(zip(vertices, assignment), x=0, y=1)
        assert any(c[u]==c[v] for u,v in map(tuple,edges))
    branches = ('x','y','z1','z2','q')
    routes = {frozenset(('y','q')): ('y','z3','q'),
              frozenset(('z1','z2')): ('z1','p','z2'),
              frozenset(('z2','q')): ('z2','m','q')}
    used = set(branches)
    for a,b in combinations(branches,2):
        path = routes.get(frozenset((a,b)), (a,b))
        assert {path[0],path[-1]}=={a,b} and all(adjacent(u,v) for u,v in zip(path,path[1:]))
        assert not used.intersection(path[1:-1])
        used.update(path[1:-1])
    print('Unique three-coloring, no cycle through all three marks, no four-coloring, ten valid paths.')


if __name__=='__main__':
    main()
