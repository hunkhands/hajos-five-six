// Check source subdivisions, or test remaining graphs for a verified coloring.
#include "five_coloring.hpp"
#include <fstream>

int main(int argc,char**argv) {
    std::ios::sync_with_stdio(false);
    if(argc<2) throw std::runtime_error("use verify or color");
    std::string mode=argv[1],line,proof;
    if(mode=="color" && argc==2) {
        uint64_t inputs=0,uncolored=0;
        while(std::getline(std::cin,line)) {
            Graph g(line);
            ++inputs;
            if(!SmallColoring(g.neighbors,g.n).find()) {++uncolored;std::cout<<line<<'\n';}
        }
        if(std::cin.bad()||!std::cout) throw std::runtime_error("I/O error");
        std::cerr<<"graphs="<<inputs<<" five-colored="<<inputs-uncolored<<" uncolored="<<uncolored<<'\n';
        return uncolored?1:0;
    }
    if(mode!="verify" || argc!=5) throw std::runtime_error("use verify n count proofs < catalogue");
    int n=std::stoi(argv[2]);auto expected=std::stoull(argv[3]);
    std::ifstream proofs(argv[4]);if(!proofs)throw std::runtime_error("cannot open proofs");
    unsigned long long inputs=0,unresolved=0;
    while(std::getline(std::cin,line)) {
        Graph g(line);
        if(g.n!=n||!std::getline(proofs,proof)) throw std::runtime_error("misaligned data");
        ++inputs;
        if(proof=="?") {std::cout<<line<<'\n';++unresolved;}
        else hajos_verify::verify(n,6,line,proof);
    }
    if(std::cin.bad()||!std::cout||proofs.bad()||std::getline(proofs,proof)||inputs!=expected)
        throw std::runtime_error("incomplete input");
    std::cerr<<"catalogue="<<inputs<<" verified="<<inputs-unresolved<<" unresolved="<<unresolved<<'\n';
}
