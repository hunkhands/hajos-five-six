// Exhaust homomorphic images of supplied six-chromatic roots. If a smaller
// six-chromatic subgraph suffices, proving the claim for its images suffices.
#include "critical_search_graph.hpp"
#include <unordered_set>
#include <cstdint>

extern "C" void hajos_canonical_labels(const uint32_t*,int,int*);
std::string canonical(const State& g) {
    int order[max_vertices];hajos_canonical_labels(g.a.data(),g.n,order);
    std::vector<int> label(g.n);
    for(int v=0;v<g.n;++v) label[order[v]]=v;
    auto out=project(g,label,g.n);
    return graph6(out.a,out.n);
}
bool contains_clique(const Matrix& a,Mask left,int deficit) {
    if(deficit==0) return true;
    while(count(left)>=deficit) {
        int u=first(left);left^=bit(u);
        if(contains_clique(a,left&a[u],deficit-1)) return true;
    }
    return false;
}
State remove_vertex(const State& g,int v) {
    std::vector<int> label(g.n);
    for(int x=0;x<g.n;++x) label[x]=x==v?-1:x-(x>v);
    return project(g,label,g.n-1);
}
struct ImageSearch {
    std::unordered_set<std::string> seen;
    uint64_t nodes=0,cliques=0,restrictions=0,leaves=0,folds=0;
    std::string counter;

    bool search(State g) {
        // Every image of such a root still needs six colors. At these orders
        // the independently checked complete critical catalogue supplies TK6.
        if(g.n<=13) {++leaves;return true;}
        if(contains_clique(g.a,bit(g.n)-1,6)) {++cliques;return true;}
        if(seen.size()>600000) seen.clear();
        if(!seen.insert(canonical(g)).second) return true;
        ++nodes;
        for(int v=0;v<g.n;++v) {
            auto sub=remove_vertex(g,v);
            if(!SmallColoring(sub.a,sub.n).find()) {
                ++restrictions;
                return search(sub);
            }
        }
        auto m=read_model(g,true);
        if(m.proof=="?") {
            if(SmallColoring(g.a,g.n).find()) throw std::runtime_error("root lost six colors");
            counter=graph6(g.a,g.n);
            return false;
        }
        if(g.n==14) return true;
        Mask branches=0;
        for(int i=0;i<6;++i) branches|=bit(m.proof[i]-'A');
        std::array<Mask,max_vertices> same_path{};
        for(const auto& path:m.routes) {
            Mask s=0;
            for(int v:path) s|=bit(v);
            for(int v:path) same_path[v]|=s;
        }
        for(Mask end=m.vertices;end;end &= end-1) {
            int u=first(end);Mask later=end&(end-1);
            Mask disallowed=same_path[u];
            if(bit(u)&branches) disallowed &= ~branches;
            for(Mask s=later&~g.a[u]&~disallowed;s;s &= s-1) {
                ++folds;
                if(!search(identify(g,u,first(s)))) return false;
            }
        }
        return true;
    }
};

int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    ImageSearch s;std::string row;int roots=0;
    while(std::getline(std::cin,row)) {
        auto g=from_record(row);
        if(SmallColoring(g.a,g.n).find()) throw std::runtime_error("root is five-colorable");
        if(!s.search(g)) {std::cout<<s.counter<<std::endl;return 3;}
        ++roots;
        if(roots<=5 || roots%100==0)
            std::cerr<<"roots="<<roots<<" canonical nodes="<<s.nodes<<" folds="<<s.folds<<'\n';
    }
    if(std::cin.bad()) throw std::runtime_error("input error");
    std::cerr<<"completed roots="<<roots<<" nodes="<<s.nodes<<" small="<<s.leaves
             <<" restrictions="<<s.restrictions<<" cliques="<<s.cliques<<" folds="<<s.folds<<'\n';
}
