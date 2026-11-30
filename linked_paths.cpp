// A second exact subdivision solver. Branch vertices need k-1 internally
// disjoint connecting paths pairwise. For each viable branch set, reproduce
// missing edges by packing induced paths with disjoint interior vertex sets.
#define HAJOS_MAX_VERTICES 30
#include "certified_graph.hpp"

int main(int argc,char** argv) {
    if(argc!=2) throw std::runtime_error("supply threshold five or six");
    int k=std::stoi(argv[1]);if(k!=5 && k!=6) throw std::runtime_error("unsupported threshold");
    std::string row;int hits=0,misses=0;
    while(std::getline(std::cin,row)) {
        Graph g(row);auto path=Linkages(g,k).solve();
        if(path=="?") ++misses;else {hajos_verify::verify(g.n,k,row,path);++hits;}
        std::cout<<path<<std::endl;
    }
    if(std::cin.bad()) throw std::runtime_error("input error");
    std::cerr<<"verified="<<hits<<" absent="<<misses<<'\n';return misses?1:0;
}
