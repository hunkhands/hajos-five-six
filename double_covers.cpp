// Search signed two-sheet covers of a prescribed base. Switching the sheets
// over a base vertex lets us fix all signs on one spanning tree.
#define HAJOS_MAX_VERTICES 62
#include "critical_search_graph.hpp"
#include "cadical.hpp"
#include <set>

struct LiftEdge {int u,v,variable;};
State base_graph(const std::string& name) {
    State g;
    if(name=="catlin") {
        const std::array<int,13> group{0,0,1,1,1,2,2,3,3,3,4,4,4};g.n=group.size();
        for(int u=0;u<g.n;++u) for(int v=0;v<u;++v) {
            int d=std::abs(group[u]-group[v]);if(d<=1 || d==4) join_edge(g,u,v);
        }
    } else if(name.rfind("clique",0)==0) {
        g.n=std::stoi(name.substr(6));
        if(g.n<5 || 2*g.n>max_vertices) throw std::runtime_error("unsupported clique order");
        for(int u=0;u<g.n;++u) for(int v=0;v<u;++v) join_edge(g,u,v);
    } else g=from_record(name);
    if(2*g.n>max_vertices) throw std::runtime_error("lift too large");
    return g;
}
struct CoverSearch {
    State base;
    std::vector<LiftEdge> edges;
    std::array<std::array<int,max_vertices>,max_vertices> index{};
    CaDiCaL::Solver solver;
    int threshold,rank=0,colors=0,subdivisions=0;
    explicit CoverSearch(State graph,int k):base(graph),threshold(k) {
        if(k!=5 && k!=6) throw std::runtime_error("threshold must be five or six");
        std::vector<int> parent(base.n);std::iota(parent.begin(),parent.end(),0);
        auto root=[&](int a) {while(parent[a]!=a) a=parent[a];return a;};
        for(auto [u,v]:pairs(base,true)) {
            int a=root(u),b=root(v),var=0;
            if(a!=b) parent[a]=b;else var=++rank;
            index[u][v]=index[v][u]=edges.size();edges.push_back({u,v,var});
        }
        solver.reserve(rank);
    }
    void block(const std::vector<int>& clause) {
        for(int x:clause) solver.add(x);
        solver.add(0);
    }
    void exclude_coloring(const State& g,const SmallColoring& check,const std::vector<bool>& sign) {
        std::vector<int> labels(g.n);Mask assigned=0;int nk=0;
        for(int v=0;v<g.n;++v) if(!(assigned&bit(v))) {
            auto group=check.class_of(v);for(Mask m=group;m;m &= m-1) labels[first(m)]=nk;
            assigned|=group;++nk;
        }
        auto bad=[&](size_t i) {
            auto [u,v,id]=edges[i];int t=!sign[i];
            return id && (labels[2*u]==labels[2*v+t] || labels[2*u+1]==labels[2*v+1-t]);
        };
        auto count_bad=[&](int vertex) {
            int out=0;for(Mask m=base.a[vertex/2];m;m &= m-1) out+=bad(index[vertex/2][first(m)]);
            return out;
        };
        bool moved=true;
        while(moved) {
            moved=false;
            for(int v=0;v<g.n;++v) {
                int original=labels[v],best=original,score=count_bad(v);Mask taken=0;
                for(Mask m=g.a[v];m;m &= m-1) taken|=bit(labels[first(m)]);
                for(int c=0;c<threshold-1;++c) if(!(taken&bit(c))) {
                    labels[v]=c;int value=count_bad(v);if(value<score) {best=c;score=value;}
                }
                labels[v]=best;moved|=best!=original;
            }
        }
        std::vector<int> clause;
        for(size_t i=0;i<edges.size();++i) {
            auto [u,v,var]=edges[i];int t=sign[i];
            if(labels[2*u]==labels[2*v+t] || labels[2*u+1]==labels[2*v+1-t])
                throw std::runtime_error("improper coloring after optimization");
            if(bad(i)) clause.push_back(t?-var:var);
        }
        block(clause);++colors;
    }
    int run(int limit) {
        std::cerr<<"base order="<<base.n<<" sign variables="<<rank<<" threshold="<<threshold<<'\n';
        for(int t=1;t<=limit;++t) {
            int result=solver.solve();
            if(result==20) {std::cerr<<"exhausted iterations="<<t-1<<" colorings="<<colors<<" subdivisions="<<subdivisions<<'\n';return 0;}
            if(result!=10) throw std::runtime_error("solver interrupted");
            State g;g.n=2*base.n;std::vector<bool> sign;
            for(auto [u,v,id]:edges) {
                int s=id && solver.val(id)>0;sign.push_back(s);
                join_edge(g,2*u,2*v+s);join_edge(g,2*u+1,2*v+1-s);
            }
            SmallColoring check(g.a,g.n,threshold-1);bool yes=check.find();
            if(yes) exclude_coloring(g,check,sign);
            auto proof=checked_proof(g.a,g.n,threshold,!yes);
            auto model=decode_model(g,threshold,proof);
            if(proof!="?") {
                std::set<int> clause;
                for(auto [a,b]:model.used) {
                    int i=index[a/2][b/2],var=edges[i].variable;
                    if(var) clause.insert(sign[i]?-var:var);
                }
                block(std::vector<int>(clause.begin(),clause.end()));++subdivisions;
            } else if(!yes) {
                std::cout<<graph6(g.a,g.n)<<std::endl;std::cerr<<"candidate at iteration "<<t<<'\n';return 3;
            }
            if(t%10000==0) std::cerr<<"iteration="<<t<<" colorings="<<colors<<" subdivisions="<<subdivisions<<'\n';
        }
        std::cerr<<"iteration limit\n";return 1;
    }
};
#ifndef COVER_LIBRARY
int main(int argc,char** argv) {
    if(argc!=4) throw std::runtime_error("supply base, threshold, and iteration limit");
    return CoverSearch(base_graph(argv[1]),std::stoi(argv[2])).run(std::stoi(argv[3]));
}
#endif
