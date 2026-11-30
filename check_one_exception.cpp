// Check the two relay constructions on every 2-connected input graph.
#include "certified_graph.hpp"
#include <cstdint>

bool connected_on(const Graph& g, Mask active) {
    if (!active) return true;
    Mask reached = bit(first(active)), previous = 0;
    while (previous != reached) {
        previous = reached;
        for (Mask vs = previous; vs; vs &= vs-1)
            reached |= active & g.neighbors[first(vs)];
    }
    return reached == active;
}

int main() {
    uint64_t graphs = 0, blocks = 0, assignments = 0;
    std::string row;
    while (std::getline(std::cin, row)) {
        Graph g(row);
        if (g.n < 3 || g.n + 4 > max_vertices) throw std::runtime_error("unsupported order");
        ++graphs;
        Mask all = bit(g.n)-1;
        bool block = connected_on(g, all);
        for (int v=0; block && v<g.n; ++v) block = connected_on(g, all ^ bit(v));
        if (!block) continue;
        ++blocks;
        int x=g.n, y=x+1, u=y+1;
        for (Mask fixed=all; fixed; fixed &= fixed-1) {
            int a=first(fixed);
            for (Mask second=fixed & (fixed-1); second; second &= second-1) {
                int b=first(second);
                Mask pair=bit(a)|bit(b);
                for (Mask third=all^pair; third; third &= third-1) {
                    Mask c=bit(first(third)), other=all ^ (pair|c);
                    for (Mask side=other;;side=(side-1)&other) {
                        // H1. The two marked vertices see both hubs, c sees x,
                        // and the second access to c goes along y-extra-u-c.
                        Matrix h1=add_vertex(g.neighbors,x,pair|c|side);
                        h1=add_vertex(h1,y,pair|(other^side)|bit(x));
                        h1=add_vertex(h1,u,c);
                        h1=add_vertex(h1,u+1,bit(y)|bit(u));
                        if (!certified(h1,g.n+4,5)) throw std::runtime_error("H1 has no witness");
                        // H2. Here the paired vertices see x and u; x-extra-u
                        // joins those hubs. The third vertex sees u and either apex.
                        for (bool cx : {false,true}) {
                            Matrix h2=add_vertex(g.neighbors,x,pair|side|(cx?c:0));
                            h2=add_vertex(h2,y,(other^side)|bit(x)|(cx?0:c));
                            h2=add_vertex(h2,u,pair|c);
                            h2=add_vertex(h2,u+1,bit(x)|bit(u));
                            if (!certified(h2,g.n+4,5)) throw std::runtime_error("H2 has no witness");
                        }
                        ++assignments;
                        if (!side) break;
                    }
                }
            }
        }
    }
    if (std::cin.bad()) throw std::runtime_error("incomplete input");
    std::cout<<"bases="<<graphs<<" blocks="<<blocks<<" H1="<<assignments
             <<" H2="<<2*assignments<<'\n';
}
