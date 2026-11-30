// Search all graphs formed by adding two arbitrary vertices to one plane base.
// The new vertices must be adjacent in a six-chromatic example.
#define HAJOS_MAX_VERTICES 30
#include "five_coloring.hpp"
#include <cstdint>

using Edges=uint64_t;
int size64(Edges a) {return __builtin_popcountll(a);}
struct Totals {uint64_t graphs=0,three=0,models=0,colors=0,paths=0;};

class TwoApex {
    const Graph& p;
    int n;
    Mask full;
    Edges domain;
    std::vector<Edges> hits,avoids;

    Edges pack(Mask x,Mask y) const {return Edges(x)|(Edges(y)<<n);}
    Edges swapped(Edges a) const {return pack(Mask(a>>n),Mask(a)&full);}
    Matrix graph(Edges a) const {
        auto g=add_vertex(p.neighbors,n,Mask(a)&full);
        return add_vertex(g,n+1,Mask(a>>n)|bit(n));
    }
    bool model(Edges chosen,Edges allowed,Edges& out) const {
        for(auto s:avoids) if((chosen&s)==s) return false;
        Edges next=0;int score=2*n+1;
        for(auto s:hits) if(!(chosen&s)) {
            auto available=allowed&s;
            int weight=size64(available);
            if(!weight) return false;
            if(weight<score) {next=available;score=weight;}
        }
        if(!next) {out=chosen;return true;}
        for(;next;next &= next-1) {
            Edges v=next & -next;
            if(model(chosen|v,allowed,out)) return true;
            allowed &= ~v;
        }
        return false;
    }
    // A valid 4-color class in the planar base must meet each new neighborhood.
    // Every 4-coloring of a base plus one apex would extend by a fifth color.
    void independent_classes(Mask available,Mask selected) {
        if(!available) {
            if(!selected) return;
            for(Edges clause:hits) if((clause&selected)==clause) return;
            Matrix a=p.neighbors;
            for(int v=0;v<n;++v) a[v]=(selected&bit(v))?0:a[v]&~selected;
            if(SmallColoring(a,n,3).find()) {
                hits.push_back(selected);hits.push_back(Edges(selected)<<n);
            }
            return;
        }
        int v=first(available);Mask rest=available^bit(v);
        independent_classes(rest,selected);
        independent_classes(rest&~p.neighbors[v],selected|bit(v));
    }
    Edges path_edges(const Graph& g,const std::string& cert) const {
        Mask left=0,right=0;
        auto use=[&](int u,int v) {
            if(u>v) std::swap(u,v);
            if(u<n && v==n) left |= bit(u);
            if(u<n && v==n+1) right |= bit(u);
        };
        size_t pos=6;
        for(int i=0;i<6;++i) for(int j=i+1;j<6;++j) {
            int u=cert[i]-'A',v=cert[j]-'A';
            if(!(g.neighbors[u]&bit(v))) {
                while(cert.at(pos)!='.') {int w=cert[pos++]-'A';use(u,w);u=w;}
                ++pos;
            }
            use(u,v);
        }
        if(pos!=cert.size()) throw std::runtime_error("bad witness length");
        auto support=pack(left,right);
        hajos_verify::verify(n+2,6,graph6(graph(support),n+2),cert);
        return support;
    }
public:
    explicit TwoApex(const Graph& base):p(base),n(base.n),full(bit(n)-1),domain(pack(full,full)) {
        if(n+2>max_vertices) throw std::runtime_error("insufficient vertex capacity");
    }
    std::string solve(Totals& c) {
        ++c.graphs;
        if(SmallColoring(p.neighbors,n,3).find()) {++c.three;return {};}
        independent_classes(full,0);
        Edges forced=0;
        for(auto s:hits) if(size64(s)==1) forced|=s;
        Edges a=0;
        while(model(forced,domain,a)) {
            ++c.models;auto adj=graph(a);
            SmallColoring color(adj,n+2);
            if(color.find()) {
                Edges support=pack(color.class_of(n)&full,color.class_of(n+1)&full);
                if(!support || (a&support)) throw std::runtime_error("invalid initial color clause");
                for(Edges left=support;left;left &= left-1) {
                    Edges e=left & -left;
                    auto top=graph(domain^(support^e));
                    if(SmallColoring(top,n+2).find()) support^=e;
                }
                if(!support || !SmallColoring(graph(domain^support),n+2).find())
                    throw std::runtime_error("invalid strengthened coloring");
                hits.push_back(support);
                if(swapped(support)!=support) hits.push_back(swapped(support));
                ++c.colors;
            } else {
                auto cert=checked_proof(adj,n+2);
                if(cert=="?") return graph6(adj,n+2);
                Edges support=path_edges(Graph(graph6(adj,n+2)),cert);
                if(!support || (support&~a)) throw std::runtime_error("invalid path clause");
                avoids.push_back(support);
                if(swapped(support)!=support) avoids.push_back(swapped(support));
                ++c.paths;
            }
        }
        return {};
    }
};

int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    std::string line;Totals c;
    while(std::getline(std::cin,line)) {
        Graph p(line);auto out=TwoApex(p).solve(c);
        if(!out.empty()) {std::cout<<out<<std::endl;return 3;}
        if(c.graphs%1000==0) std::cerr<<"closed "<<c.graphs<<" bases, "<<c.models<<" models\n";
    }
    if(std::cin.bad() || c.models!=c.colors+c.paths) throw std::runtime_error("incomplete run");
    std::cerr<<"bases="<<c.graphs<<" three-colorable="<<c.three<<" models="<<c.models
             <<" colors="<<c.colors<<" paths="<<c.paths<<'\n';
}
