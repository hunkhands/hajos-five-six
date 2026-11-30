// Decide whether any subset of the vertices of a fixed graph can be joined
// to one new vertex to give a graph that needs k colors and excludes TK_k.
#define HAJOS_MAX_VERTICES 30
#include "five_coloring.hpp"
#include <cstdint>

struct Counters {
    uint64_t bases=0, base_paths=0, lower_color=0, closed=0, tests=0, positive=0, negative=0;
};

// Positive clauses hit every observed apex color class. Negative clauses
// forbid the edges at the apex used by each observed subdivision.
class Neighborhoods {
    const Graph& base;
    int n,k;
    Mask all;
    std::vector<Mask> positive,negative;

    bool model(Mask chosen,Mask permitted,Mask& result) const {
        for(Mask bad:negative) if((chosen&bad)==bad) return false;
        Mask first_clause=0;
        int best=n+1;
        for(Mask clause:positive) {
            if(chosen&clause) continue;
            Mask options=permitted&clause;
            int size=count(options);
            if(!size) return false;
            if(size<best) {best=size;first_clause=options;}
        }
        if(!first_clause) {result=chosen;return true;}
        for(Mask left=first_clause;left;left &= left-1) {
            Mask next=left&-left;
            if(model(chosen|next,permitted,result)) return true;
            permitted &= ~next;
        }
        return false;
    }

    bool lower_coloring_after_deletion(Mask deleted) const {
        Matrix adj=base.neighbors;
        for(int v=0;v<n;++v) adj[v]=(deleted&bit(v))?0:adj[v]&~deleted;
        return SmallColoring(adj,n,k-2).find();
    }

    Mask used_at_apex(const Graph& graph,const std::string& proof) const {
        Mask support=0;
        auto edge=[&](int a,int b) {
            if(a==n) support |= bit(b);
            if(b==n) support |= bit(a);
        };
        size_t pos=k;
        for(int i=0;i<k;++i) for(int j=i+1;j<k;++j) {
            int a=proof[i]-'A', b=proof[j]-'A';
            if(!(graph.neighbors[a]&bit(b))) {
                while(proof.at(pos)!='.') {
                    int v=proof[pos++]-'A';edge(a,v);a=v;
                }
                ++pos;
            }
            edge(a,b);
        }
        if(pos!=proof.size()) throw std::runtime_error("malformed subdivision");
        auto minimal=graph6(add_vertex(base.neighbors,n,support),n+1);
        hajos_verify::verify(n+1,k,minimal,proof);
        return support;
    }

public:
    Neighborhoods(const Graph& graph,int threshold) : base(graph),n(graph.n),k(threshold),all(bit(n)-1) {}

    std::string solve(Counters& c,bool planar_core) {
        if(n>=max_vertices) throw std::runtime_error("no room for apex");
        ++c.bases;
        if(!planar_core && checked_proof(base.neighbors,n,k,false)!="?") {++c.base_paths;return {};}
        if(SmallColoring(base.neighbors,n,k-2).find()) {++c.lower_color;return {};}
        // This optional input contract is for a plane graph from plantri (k=5)
        // or such a graph plus one vertex (k=6). Removing any one vertex of
        // a K6 subdivision leaves a K5 subdivision, which cannot be planar.
        if(!planar_core && checked_proof(base.neighbors,n,k)!="?") {++c.base_paths;return {};}
        Mask forced=0;
        for(int v=0;v<n;++v) if(lower_coloring_after_deletion(bit(v))) forced |= bit(v);
        Mask neighbors=0;
        while(model(forced,all,neighbors)) {
            auto adj=add_vertex(base.neighbors,n,neighbors);
            ++c.tests;
            SmallColoring coloring(adj,n+1,k-1);
            if(coloring.find()) {
                Mask support=coloring.class_of(n)&all;
                if(!support || (support&neighbors)) throw std::runtime_error("invalid apex color class");
                for(Mask vs=support;vs;vs &= vs-1) {
                    Mask v=vs&-vs;
                    if(lower_coloring_after_deletion(support^v)) support ^= v;
                }
                if(!support) throw std::runtime_error("base unexpectedly has a lower coloring");
                positive.push_back(support);
                ++c.positive;
                continue;
            }
            auto proof=checked_proof(adj,n+1,k);
            if(proof=="?") return graph6(adj,n+1);
            auto record=graph6(adj,n+1);
            Mask support=used_at_apex(Graph(record),proof);
            if(!support || (support&~neighbors)) throw std::runtime_error("invalid negative clause");
            negative.push_back(support);
            ++c.negative;
        }
        ++c.closed;
        return {};
    }
};

int main(int argc,char** argv) {
    int k=argc==1?6:std::stoi(argv[1]);
    bool planar_core=argc==3 && std::string(argv[2])=="planar-core";
    if(argc>3 || (argc==3 && !planar_core) || (k!=5 && k!=6)) throw std::runtime_error("choose threshold five or six");
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Counters c;std::string row;
    while(std::getline(std::cin,row)) {
        Graph graph(row);
        std::string candidate=Neighborhoods(graph,k).solve(c,planar_core);
        if(!candidate.empty()) {std::cout<<candidate<<std::endl;return 3;}
        if(c.bases%10000==0) std::cerr<<"processed "<<c.bases<<" bases; "<<c.closed<<" exhaustive neighborhood searches\n";
    }
    if(std::cin.bad() || c.bases!=c.closed+c.lower_color+c.base_paths ||
       c.tests!=c.positive+c.negative) throw std::runtime_error("coverage mismatch");
    std::cerr<<"k="<<k<<" bases="<<c.bases<<" lower-colorable="<<c.lower_color<<" base-subdivisions="<<c.base_paths
             <<" exhaustive="<<c.closed<<" color-clauses="<<c.positive<<" path-clauses="<<c.negative<<'\n';
}
