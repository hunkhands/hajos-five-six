// Build exact four-terminal color and path profiles for sampled graph pieces.
#include "critical_search_graph.hpp"
#include <map>
#include <set>
#include <cstdint>

using Bits=uint64_t;
using Labels=std::array<int,4>;
const std::array<Edge,6> links={{{0,1},{0,2},{0,3},{1,2},{1,3},{2,3}}};
std::vector<Labels> partitions;
std::array<unsigned,64> compatible{};

void setup(Labels a,int v,int used) {
    if(v==4) {
        unsigned equal=0;
        for(int i=0;i<6;++i) if(a[links[i].first]==a[links[i].second]) equal|=bit(i);
        int index=partitions.size();
        for(int f=0;f<64;++f) if(!(f&equal)) compatible[f]|=bit(index);
        partitions.push_back(a);return;
    }
    for(int c=0;c<=used;++c) {a[v]=c;setup(a,v+1,std::max(used,c+1));}
}
State boundary_first(const State& g,std::vector<int> boundary) {
    std::vector<int> labels(g.n,-1);
    if(boundary.size()!=4) throw std::runtime_error("need four roots");
    for(int v=0;v<4;++v) {
        if(labels[boundary[v]]>=0) throw std::runtime_error("repeated root");
        labels[boundary[v]]=v;
    }
    int next=4;for(int& x:labels) if(x<0) x=next++;
    State out=project(g,labels,g.n);
    for(auto [a,b]:links) cut(out,a,b);
    // A private vertex of degree at most four extends any five-coloring. Its
    // deletion preserves the color restriction and weakens available paths.
    Mask live=bit(out.n)-1;
    bool changed=true;
    while(changed) {
        changed=false;
        for(Mask s=live&~15u;s;s &= s-1) {
            int v=first(s);
            if(count(out.a[v]&live)<5) {live^=bit(v);changed=true;}
        }
    }
    next=0;
    for(int v=0;v<out.n;++v) labels[v]=live&bit(v)?next++:-1;
    return project(out,labels,next);
}
State fill_edges(State g,int mask) {
    for(int i=0;i<6;++i) if(mask&bit(i)) join_edge(g,links[i].first,links[i].second);
    return g;
}
class Routing {
    const State& g;
    std::array<std::vector<Mask>,6> resources;
    void paths(int pair,int v,int target,Mask allowed,Mask used) {
        if(g.a[v]&bit(target)) {resources[pair].push_back(used);return;}
        for(Mask s=allowed&g.a[v];s;s &= s-1) {
            int w=first(s);
            paths(pair,w,target,allowed&~g.a[v],used|bit(w));
        }
    }
    bool pack(int required,Mask free) const {
        if(!required) return true;
        int chosen=-1,best=1000000;
        for(Mask s=required;s;s &= s-1) {
            int i=first(s),possible=0;
            for(Mask m:resources[i]) if(!(m&~free)) ++possible;
            if(!possible) return false;
            if(possible<best) {best=possible;chosen=i;}
        }
        for(Mask m:resources[chosen]) if(!(m&~free) && pack(required^bit(chosen),free^m)) return true;
        return false;
    }
public:
    explicit Routing(const State& data):g(data) {
        for(int i=0;i<6;++i) {
            auto [a,b]=links[i];paths(i,a,b,(bit(g.n)-1)&~15u,0);
            auto& sets=resources[i];std::sort(sets.begin(),sets.end());
            sets.erase(std::unique(sets.begin(),sets.end()),sets.end());
        }
    }
    Bits masks() const {
        Bits result=1;
        for(int f=1;f<64;++f) if(pack(f,(bit(g.n)-1)&~15u)) result|=Bits(1)<<f;
        return result;
    }
};
class Catalogue {
    std::map<std::pair<unsigned,Bits>,int> tested;
    std::set<std::tuple<unsigned,Bits,Bits>> kept;
public:
    size_t size() const {return kept.size();}
    void submit(const State& g) {
        if(g.n<=4 || g.n>18) return;
        unsigned col=0;
        for(int i=0;i<15;++i) if(SmallColoring(g.a,g.n).precolored(partitions[i])) col|=bit(i);
        if(col==32767) return;
        if(!col) {
            if(checked_proof(g.a,g.n)=="?") {std::cout<<"COUNTER "<<graph6(g.a,g.n)<<std::endl;std::exit(3);}
            return;
        }
        if(checked_proof(g.a,g.n)!="?") return;
        Routing routing(g);Bits route=routing.masks();
        for(int f=1;f<64;++f) if((route&(Bits(1)<<f)) && !(compatible[f]&~col)) return;
        int& seen=tested[{col,route}];
        // Sample alternate interiors with the same colors and routings, since
        // their behavior after adding edges can still differ.
        if(++seen>20 && draw(std::min(seen/20,100))!=0) return;
        Bits danger=0;
        for(int f=1;f<64;++f) {
            bool found=false;
            for(Mask e=f;e;e &= e-1) if((danger>>(f^(e&-e)))&1) {found=true;break;}
            if(!found) {auto h=fill_edges(g,f);found=checked_proof(h.a,h.n)!="?";}
            if(found) danger|=Bits(1)<<f;
        }
        if(kept.emplace(col,route,danger).second)
            std::cout<<col<<' '<<route<<' '<<danger<<' '<<graph6(g.a,g.n)<<std::endl;
    }
};
std::vector<State> read_pool(const char* path) {
    std::ifstream in(path);if(!in) throw std::runtime_error("missing input pool");
    std::vector<State> result;std::string line;
    while(std::getline(in,line)) result.push_back(from_record(line));
    if(result.empty()) throw std::runtime_error("empty input pool");
    return result;
}
// Split a vertex into two nonadjacent copies with collectively its original
// neighborhood. Separating both copies in a coloring can then be necessary.
int split(State& g,int u) {
    auto ns=g.a[u];int w=g.n++;
    Mask to_w=0,to_u=0;
    for(Mask s=ns;s;s &= s-1) {
        int v=first(s),kind=draw(100);
        if(kind<58) to_w|=bit(v);
        if(kind>=42) to_u|=bit(v);
    }
    if(!to_w) to_w=ns&-ns;
    if(!to_u) to_u=ns&-ns;
    for(Mask s=ns;s;s &= s-1) {
        int v=first(s);if(to_w&bit(v)) join_edge(g,w,v);if(!(to_u&bit(v))) cut(g,u,v);
    }
    return w;
}
int main(int argc,char** argv) {
    if(argc==2 && std::string(argv[1])=="fixed") {
        setup({},0,0);Catalogue catalogue;std::string input;unsigned total=0;
        while(std::getline(std::cin,input)) {
            auto g=from_record(input);
            if(g.n<4) throw std::runtime_error("fixed piece has fewer than four terminals");
            catalogue.submit(boundary_first(g,{0,1,2,3}));
            ++total;
        }
        if(std::cin.bad()) throw std::runtime_error("input error");
        std::cerr<<"fixed pieces="<<total<<" profiles="<<catalogue.size()<<'\n';return 0;
    }
    if(argc!=5) throw std::runtime_error("supply six-critical pool, other input pool, trial count, seed");
    auto six=read_pool(argv[1]),other=read_pool(argv[2]);int trials=std::stoi(argv[3]);rng.seed(std::stoull(argv[4]));
    setup({},0,0);if(partitions.size()!=15) throw std::runtime_error("partition count");
    Catalogue c;
    for(int trial=0;trial<trials;++trial) {
        int kind=draw(6);
        const auto& pool=kind<4?six:other;
        auto g=pool[draw(pool.size())];
        if(g.n>17) continue;
        std::vector<int> roots;
        if(kind==1 || kind==2 || kind==3) {
            int u=draw(g.n);int w=split(g,u);roots={u,w};
            if(kind==2) {
                int z;
                do {z=draw(g.n);} while(z==u || z==w || count(g.a[z])<2);
                int t=split(g,z);roots.push_back(z);roots.push_back(t);
            }
        }
        if(kind==5) {
            int v=g.n++;
            for(int w=0;w<v;++w) if(draw(100)<75) join_edge(g,v,w);
        }
        while(roots.size()<4) {
            int v=draw(g.n);if(std::find(roots.begin(),roots.end(),v)==roots.end()) roots.push_back(v);
        }
        std::shuffle(roots.begin(),roots.end(),rng);
        c.submit(boundary_first(g,roots));
        if((trial+1)%100000==0) std::cerr<<"trials="<<trial+1<<" profiles="<<c.size()<<'\n';
    }
    std::cerr<<"completed trials="<<trials<<" profiles="<<c.size()<<'\n';
}
