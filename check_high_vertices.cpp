// Check the low-degree argument against a stream of known six-critical graphs.
#include "five_coloring.hpp"
#include <cstdint>
#include <map>

int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    std::map<std::pair<int,int>,uint64_t> classes;
    uint64_t total=0,checked=0;
    std::string row;
    while(std::getline(std::cin,row)) {
        ++total;Graph g(row);Mask high=0;
        for(int v=0;v<g.n;++v) if(count(g.neighbors[v])>=6) high|=bit(v);
        int nh=count(high);if(nh>3) continue;
        int twice=0;
        for(Mask s=high;s;s &= s-1) twice+=count(high&g.neighbors[first(s)]);
        if(twice%2 || SmallColoring(g.neighbors,g.n).find() ||
           checked_proof(g.neighbors,g.n)=="?") throw std::runtime_error("failed independent graph check");
        ++classes[{nh,twice/2}];++checked;
    }
    if(std::cin.bad()) throw std::runtime_error("input error");
    for(auto [p,n]:classes) std::cout<<p.first<<" high, "<<p.second<<" edges: "<<n<<'\n';
    std::cout<<total<<" input graphs, "<<checked<<" with at most three high vertices\n";
}
