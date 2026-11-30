// Independent finite checks of the coloring and the three-common-neighbor lemmas.
#include "five_coloring.hpp"
#include <cstdint>

bool connected(const Graph& g, Mask active) {
    if(!active) return true;
    Mask reached=bit(first(active)), previous=0;
    while(reached!=previous) {
        previous=reached;
        for(Mask s=previous;s;s &= s-1) reached |= active & g.neighbors[first(s)];
    }
    return reached==active;
}

int main() {
    std::ios::sync_with_stdio(false);
    uint64_t bases=0, full=0, colors=0, forced=0, blocks=0, exception=0;
    std::string line;
    while(std::getline(std::cin,line)) {
        Graph g(line);
        ++bases;
        const Mask all=bit(g.n)-1;
        bool block=g.n>=3 && connected(g,all);
        for(int v=0;block && v<g.n;++v) block=connected(g,all ^ bit(v));
        bool three=SmallColoring(g.neighbors,g.n,3).find();
        if(!block && !three) continue;
        auto expanded=[&](Mask x,Mask y) {
            return add_vertex(add_vertex(g.neighbors,g.n,x),g.n+1,y|bit(g.n));
        };
        for(Mask z=0;z<=all;++z) {
            if(!three && count(z)<3) continue;
            Mask rest=all^z;
            for(Mask one=rest;;one=(one-1)&rest) {
                Matrix graph=expanded(z|one,z|(rest^one));
                bool need=false;
                if(three) {
                    ++full;
                    if(SmallColoring(graph,g.n+2,4).find()) ++colors;
                    else {++forced;need=true;}
                }
                if(block && count(z)>=3) {++blocks;need=true;}
                if(need && !certified(graph,g.n+2,5)) throw std::runtime_error("missing dominating-edge certificate");
                if(!one) break;
            }
            // It is enough to test exactly three marked vertices; adding
            // edges to the endpoints of the distinguished edge preserves paths.
            if(!block || count(z)!=3) continue;
            for(Mask holes=rest;holes;holes &= holes-1) {
                Mask others=rest ^ bit(first(holes));
                for(Mask one=others;;one=(one-1)&others) {
                    if(!certified(expanded(z|one,z|(others^one)),g.n+2,5))
                        throw std::runtime_error("missing one-exception certificate");
                    ++exception;
                    if(!one) break;
                }
            }
        }
    }
    if(std::cin.bad() || full!=colors+forced) throw std::runtime_error("invalid totals");
    std::cout<<"bases="<<bases<<" full="<<full<<" four-colored="<<colors<<" five-branches="<<forced
             <<" block-checks="<<blocks<<" one-exception="<<exception<<'\n';
}
