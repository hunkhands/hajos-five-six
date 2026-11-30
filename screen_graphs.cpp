// Screen generated candidates. An unresolved graph is emitted only after an
// exact five-color search and an exhaustive search of six-branch subdivisions.
#define HAJOS_MAX_VERTICES 30
#include "five_coloring.hpp"
#include <cstdint>

int main(int argc,char** argv) {
    bool promised=argc==2 && std::string(argv[1])=="six-chromatic";
    if(argc>2 || (argc==2 && !promised)) throw std::runtime_error("unknown screening option");
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    uint64_t examined=0,color=0,paths=0;
    std::string row;
    while(std::getline(std::cin,row)) {
        Graph g(row);++examined;
        if(SmallColoring(g.neighbors,g.n).find()) {
            if(promised) throw std::runtime_error("synthesis yielded a five-colorable graph");
            ++color;continue;
        }
        if(checked_proof(g.neighbors,g.n)=="?") {std::cout<<row<<std::endl;return 3;}
        ++paths;
        if(examined%100000==0) std::cerr<<"checked "<<examined<<" graphs\n";
    }
    if(std::cin.bad() || examined!=color+paths) throw std::runtime_error("lost candidate");
    std::cerr<<"graphs="<<examined<<" five-colorings="<<color<<" verified subdivisions="<<paths<<'\n';
}
