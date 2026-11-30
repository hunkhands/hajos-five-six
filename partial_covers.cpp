// All subgraphs of all two-sheet covers of a supplied graph fit this host.
// Between two fibers the selected edges must be a matching.
#define COVER_LIBRARY
#include "double_covers.cpp"
#define SYNTHESIS_LIBRARY
#include "twin_synthesis.cpp"

class PartialCover: public Synthesis {
    int level;
public:
    PartialCover(const std::string& name,int level,int samples):level(level) {
        if(level!=5 && level!=6) throw std::runtime_error("expected threshold five or six");
        auto base=base_graph(name);fixed.n=2*base.n;host=fixed;
        for(auto [u,v]:pairs(base,true)) for(int i=0;i<2;++i) for(int j=0;j<2;++j) {
            int a=2*u+i,b=2*v+j;ids[a][b]=ids[b][a]=variables.size();variables.emplace_back(a,b);join_edge(host,a,b);
        }
        last_var=variables.size()-1;
        for(auto [u,v]:pairs(base,true)) for(int i=0;i<2;++i) {
            clause({-ids[2*u+i][2*v],-ids[2*u+i][2*v+1]});
            clause({-ids[2*u][2*v+i],-ids[2*u+1][2*v+i]});
        }
        std::vector<int> active;
        for(int v=0;v<host.n;++v) {
            int on=++last_var;active.push_back(on);std::vector<int> incident;
            for(int u=0;u<host.n;++u) if(ids[u][v]) {
                incident.push_back(ids[u][v]);clause({-ids[u][v],on});
            }
            at_least(incident,level-1,on);
        }
        // Every counterexample contains a critical core on at least 14
        // vertices. Smaller examples were separately checked in the census.
        at_least(active,14);
        for(int u=0;u<base.n;++u) order_rows(2*u,2*u+1);
        std::vector<std::vector<int>> twins;
        for(int v=0;v<base.n;++v) {
            bool added=false;
            for(auto& group:twins) {
                int u=group.front();if((base.a[u]^base.a[v])&~(bit(u)|bit(v))) continue;
                group.push_back(v);added=true;break;
            }
            if(!added) twins.push_back({v});
        }
        for(int j=0;j<std::max(1,samples);++j) {
            std::vector<int> perm(base.n);std::iota(perm.begin(),perm.end(),0);
            std::vector<int> flip(base.n);
            if(j) {
                for(auto& group:twins) {
                    auto order=group;std::shuffle(order.begin(),order.end(),rng);
                    for(size_t i=0;i<order.size();++i) perm[group[i]]=order[i];
                }
                for(int& v:flip) v=draw(2);
            }
            std::vector<int> map(variables.size());
            for(size_t i=1;i<variables.size();++i) {
                auto [u,v]=variables[i];int a=2*perm[u/2]+((u%2)^flip[u/2]),b=2*perm[v/2]+((v%2)^flip[v/2]);
                if(!(map[i]=ids[a][b])) throw std::runtime_error("bad cover symmetry");
            }
            actions.push_back(std::move(map));
        }
    }
    int search(int limit) {
        std::vector<int> vertices(host.n);std::iota(vertices.begin(),vertices.end(),0);
        for(int t=1;t<=limit;++t) {
            int result=solver.solve();
            if(result==20) {std::cerr<<"exhausted iterations="<<t-1<<" colorings="<<colors<<" models="<<models<<" clauses="<<learned<<'\n';return 0;}
            if(result!=10) throw std::runtime_error("SAT interrupted");
            auto g=fixed;
            for(size_t i=1;i<variables.size();++i) if(solver.val(i)>0) join_edge(g,variables[i].first,variables[i].second);
            SmallColoring coloring(g.a,g.n,level-1);bool yes=coloring.find();
            if(yes) add_scoped_colors(g,coloring,vertices,0,level-1);
            auto model=decode_model(g,level,checked_proof(g.a,g.n,level,!yes));
            if(model.proof!="?") {
                std::vector<int> cut;for(auto [u,v]:model.used) cut.push_back(-ids[u][v]);
                strengthen(cut);++models;
            } else if(!yes) {
                std::cout<<graph6(g.a,g.n)<<std::endl;std::cerr<<"candidate at iteration "<<t<<'\n';return 3;
            }
            if(t%1000==0) std::cerr<<"iterations="<<t<<" colorings="<<colors<<" models="<<models<<" clauses="<<learned<<'\n';
        }
        std::cerr<<"iteration limit\n";return 1;
    }
};
int main(int argc,char** argv) {
    if(argc!=6) throw std::runtime_error("supply host, threshold, symmetry samples, seed, iteration limit");
    rng.seed(std::stoull(argv[4]));return PartialCover(argv[1],std::stoi(argv[2]),std::stoi(argv[3])).search(std::stoi(argv[5]));
}
