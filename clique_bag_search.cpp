// Four-clique bags with arbitrary cross edges. A missing perfect matching
// between adjacent bags can be put on the diagonal along a spanning tree.
#define SYNTHESIS_LIBRARY
#include "twin_synthesis.cpp"

class CliqueBagSearch : public Synthesis {
    std::vector<Edge> base;
    std::array<std::vector<unsigned>,2> obstructions;

    static std::vector<unsigned> local_obstructions(bool diagonal_missing) {
        State local;
        local.n=8;
        for(int i=0;i<4;++i) for(int j=i+1;j<4;++j) {
            join_edge(local,i,j);
            join_edge(local,4+i,4+j);
        }
        std::vector<Edge> possible;
        for(int i=0;i<4;++i) for(int j=0;j<4;++j)
            if(!diagonal_missing || i!=j) possible.emplace_back(i,4+j);
        unsigned limit=1u<<possible.size();
        std::vector<bool> excluded(limit);
        std::vector<unsigned> minimal;
        for(unsigned f=0;f<limit;++f) {
            for(unsigned s=f;s;s&=s-1) if(excluded[f^(s&-s)]) {
                excluded[f]=true;break;
            }
            if(excluded[f]) continue;
            auto g=local;
            for(size_t i=0;i<possible.size();++i) if(f>>i&1)
                join_edge(g,possible[i].first,possible[i].second);
            bool clique=false;
            for(int s=1;s<256 && !clique;++s) if(count(s)==5) {
                bool complete=true;
                for(int t=s;t;t&=t-1) if((s&~bit(first(t)))&~g.a[first(t)]) {complete=false;break;}
                clique=complete;
            }
            if(!clique && checked_proof(g.a,8,6,true)=="?") continue;
            excluded[f]=true;minimal.push_back(f);
        }
        return minimal;
    }
public:
    CliqueBagSearch(int bags,const std::vector<Edge>& connections) : base(connections) {
        if(bags<2 || 4*bags>max_vertices) throw std::runtime_error("invalid number of bags");
        fixed.n=4*bags;
        for(int a=0;a<bags;++a) for(int i=0;i<4;++i) for(int j=0;j<i;++j)
            join_edge(fixed,4*a+i,4*a+j);
        host=fixed;
        std::vector<int> parent(bags);std::iota(parent.begin(),parent.end(),0);
        auto root=[&](int u){while(parent[u]!=u) u=parent[u];return u;};
        obstructions[0]=local_obstructions(false);
        obstructions[1]=local_obstructions(true);
        for(auto [a,b]:base) {
            if(a<0 || b<0 || a>=bags || b>=bags || a==b || (host.a[4*a]&bit(4*b+1)))
                throw std::runtime_error("invalid base edge");
            int x=root(a),y=root(b);
            bool tree=x!=y;
            if(tree) parent[x]=y;
            std::vector<int> choices;
            for(int i=0;i<4;++i) for(int j=0;j<4;++j) if(!tree || i!=j) {
                int u=4*a+i,v=4*b+j;
                ids[u][v]=ids[v][u]=variables.size();
                choices.push_back(variables.size());
                variables.emplace_back(u,v);join_edge(host,u,v);
            }
            for(unsigned mask:obstructions[tree]) {
                std::vector<int> forbid;
                for(unsigned s=mask;s;s&=s-1) forbid.push_back(-choices[__builtin_ctz(s)]);
                clause(forbid);
            }
        }
        last_var=variables.size()-1;
        // Cliques across more than two bags are possible in triangular bases.
        exclude_cliques(0,bit(host.n)-1,5);
        std::array<int,4> perm{0,1,2,3};
        do {
            std::vector<int> map(variables.size());
            for(size_t j=1;j<variables.size();++j) {
                auto [u,v]=variables[j];
                map[j]=ids[4*(u/4)+perm[u%4]][4*(v/4)+perm[v%4]];
                if(!map[j]) throw std::runtime_error("invalid simultaneous permutation");
            }
            actions.push_back(std::move(map));
        } while(std::next_permutation(perm.begin(),perm.end()));
    }
};
int main(int argc,char** argv) {
    if(argc<5) throw std::runtime_error("supply bags, iteration limit, then base edges as 0-1");
    std::vector<Edge> edges;
    for(int i=3;i<argc;++i) {
        std::string pair=argv[i];auto dash=pair.find('-');
        if(dash==std::string::npos) throw std::runtime_error("missing edge separator");
        edges.emplace_back(std::stoi(pair.substr(0,dash)),std::stoi(pair.substr(dash+1)));
    }
    return CliqueBagSearch(std::stoi(argv[1]),edges).run(std::stoi(argv[2]));
}
