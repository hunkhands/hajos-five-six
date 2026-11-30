// Synthesize a rainbow-forcing piece over a planted five-color palette.
// The two additional vertices are adjacent twins with precisely four distinct
// common neighbors. A five-coloring or an actual subdivision cuts off a whole
// interval of edge selections. The SAT solver keeps these clauses incrementally.
#define HAJOS_MAX_VERTICES 62
#include "critical_search_graph.hpp"
#include "cadical.hpp"
#include <set>

constexpr std::array<Edge,6> terminal_pairs={{{0,1},{0,2},{0,3},{1,2},{1,3},{2,3}}};
class Synthesis {
protected:
    Synthesis()=default;
    CaDiCaL::Solver solver;
    State fixed,host;
    std::vector<Edge> variables{{-1,-1}};
    std::array<std::array<int,max_vertices>,max_vertices> ids{};
    std::array<std::vector<int>,5> blocks;
    std::vector<int> planted;
    std::vector<std::vector<int>> actions;
    int last_var=0,colors=0,models=0;
    unsigned long long learned=0;

    void clause(const std::vector<int>& literals) {
        for(int lit:literals) solver.add(lit);
        solver.add(0);
    }
    void at_least(const std::vector<int>& variables,int k,int guard=0) {
        if(k<=0) return;
        std::vector<int> prev(k+1);
        int size=0;
        for(int variable:variables) {
            std::vector<int> curr(k+1);++size;
            for(int j=1;j<=std::min(k,size);++j) {
                curr[j]=++last_var;
                std::vector<int> a{-curr[j]},b{-curr[j]};
                if(prev[j]) {a.push_back(prev[j]);b.push_back(prev[j]);}
                a.push_back(variable);clause(a);
                if(j>1) {if(prev[j-1]) b.push_back(prev[j-1]);clause(b);}
            }
            prev=std::move(curr);
        }
        std::vector<int> conclusion;
        if(prev[k]) conclusion.push_back(prev[k]);
        if(guard) conclusion.push_back(-guard);
        clause(conclusion);
    }
    void kempe_cuts(int x,int y,int c,int d,bool deleted_edge=false) {
        if(!deleted_edge && (fixed.a[x]&bit(y))) return;
        std::vector<int> rest;
        for(int k:{c,d}) for(int v:blocks[k]) if(v!=x && v!=y) rest.push_back(v);
        if(rest.size()>16) return;
        for(Mask mask=0;mask<bit(rest.size());++mask) {
            Mask left=bit(x);
            for(size_t i=0;i<rest.size();++i) if(mask&bit(i)) left|=bit(rest[i]);
            std::vector<int> cut;
            bool already=false;
            for(int u:blocks[c]) for(int v:blocks[d]) if(bool(left&bit(u))!=bool(left&bit(v))) {
                if(ids[u][v]) cut.push_back(ids[u][v]);
                else if(fixed.a[u]&bit(v)) already=true;
            }
            if(!already) clause(cut);
        }
    }
    void exclude_cliques(Mask set,Mask possible,int need) {
        if(!need) {
            std::vector<int> block;
            for(Mask s=set;s;s &= s-1) for(Mask t=s&(s-1);t;t &= t-1) {
                int id=ids[first(s)][first(t)];if(id) block.push_back(-id);
            }
            clause(block);return;
        }
        while(count(possible)>=need) {
            int v=first(possible);possible ^= bit(v);
            exclude_cliques(set|bit(v),possible&host.a[v],need-1);
        }
    }
    void limit_independence(Mask set,Mask possible,int need) {
        if(!need) {
            std::vector<int> clause_edges;
            for(Mask s=set;s;s &= s-1) for(Mask t=s&(s-1);t;t &= t-1) {
                int id=ids[first(s)][first(t)];if(id) clause_edges.push_back(id);
            }
            clause(clause_edges);return;
        }
        while(count(possible)>=need) {
            int v=first(possible);possible ^= bit(v);
            limit_independence(set|bit(v),possible&~fixed.a[v],need-1);
        }
    }
    void order_rows(int u,int v) {
        int prefix=0;
        for(int w=0;w<host.n;++w) {
            int a=ids[u][w],b=ids[v][w];
            if(!a && !b) continue;
            if(!a || !b) throw std::runtime_error("inequivalent rows");
            std::vector<int> order{-a,b};
            if(prefix) order.push_back(-prefix);
            clause(order);
            int next=++last_var;
            std::vector<int> zero{a,b,next},both{-a,-b,next};
            if(prefix) {zero.push_back(-prefix);both.push_back(-prefix);clause({-next,prefix});}
            clause(zero);clause(both);clause({-next,-a,b});clause({-next,a,-b});
            prefix=next;
        }
    }
    void twelve_need_four() {
        std::vector<std::pair<Mask,int>> fours;
        Mask all=bit(host.n)-1;
        for(Mask m=1;m<=all;++m) if(count(m)==4) {
            bool possible=true;
            for(Mask q=m;q;q &= q-1) if((q&(q-1))&~host.a[first(q)]) possible=false;
            if(!possible) continue;
            int id=++last_var;fours.emplace_back(m,id);
            for(Mask q=m;q;q &= q-1) for(Mask t=q&(q-1);t;t &= t-1) {
                int e=ids[first(q)][first(t)];if(e) clause({-id,e});
            }
        }
        for(Mask m=1;m<=all;++m) if(count(m)==12) {
            std::vector<int> available;
            for(auto [q,id]:fours) if(!(q&~m)) available.push_back(id);
            clause(available);
        }
    }
    void common_non_neighbors() {
        for(int u=0;u<host.n;++u) for(int v=u+1;v<host.n;++v) if(host.a[u]&bit(v)) {
            std::vector<int> choices;
            int edge=ids[u][v];if(edge) choices.push_back(-edge);
            bool already=false;
            for(int z=0;z<host.n;++z) if(z!=u && z!=v && !((fixed.a[u]|fixed.a[v])&bit(z))) {
                int a=ids[u][z], b=ids[v][z];
                if(!a && !b) {already=true;break;}
                if(!a || !b) choices.push_back(-std::max(a,b));
                else {int w=++last_var;clause({-w,-a});clause({-w,-b});choices.push_back(w);}
            }
            if(!already) clause(choices);
        }
    }
    void exclude_near_cliques(Mask set,Mask possible,int need,int missing) {
        if(!need) {
            std::vector<int> support;
            for(Mask s=set;s;s &= s-1) for(Mask t=s&(s-1);t;t &= t-1) {
                int id=ids[first(s)][first(t)];if(id) support.push_back(-id);
            }
            if(missing) {clause(support);return;}
            if(support.empty()) {clause({});return;}
            for(size_t i=0;i<support.size();++i) {
                auto c=support;c.erase(c.begin()+i);clause(c);
            }
            return;
        }
        while(count(possible)>=need) {
            int v=first(possible);possible^=bit(v);int loss=count(set&~host.a[v]);
            if(loss+missing<=1) exclude_near_cliques(set|bit(v),possible,need-1,loss+missing);
        }
    }
    void strengthen(const std::vector<int>& reason) {
        std::set<std::vector<int>> translated;
        for(const auto& shift:actions) {
            std::vector<int> c;
            for(int lit:reason) c.push_back(lit>0?shift[lit]:-shift[-lit]);
            std::sort(c.begin(),c.end());
            if(translated.insert(c).second) {clause(c);++learned;}
        }
    }
    void add_scoped_colors(const State& selected,const SmallColoring& cert,
                           const std::vector<int>& vertices,int locked,int color_limit=5) {
        int n=vertices.size();std::vector<int> label(n);std::array<Mask,5> groups{};
        int used=0;Mask assigned=0;
        for(int v=0;v<n;++v) if(!(assigned&bit(v))) {
            groups[used]=cert.class_of(v);assigned|=groups[used];
            for(Mask s=groups[used];s;s &= s-1) label[first(s)]=used;
            ++used;
        }
        std::vector<Mask> local_host(n);
        if(n==host.n && std::is_sorted(vertices.begin(),vertices.end()))
            std::copy_n(host.a.begin(),n,local_host.begin());
        else for(int u=0;u<n;++u) for(int v=0;v<n;++v)
                if(host.a[vertices[u]]&bit(vertices[v])) local_host[u]|=bit(v);
        bool changed=true;
        while(changed) {
            changed=false;
            for(int v=locked;v<n;++v) {
                int best=label[v],score=count(local_host[v]&groups[best]);
                for(int c=0;c<color_limit;++c) if(!(selected.a[v]&groups[c]) && count(local_host[v]&groups[c])<score) {
                    best=c;score=count(local_host[v]&groups[c]);
                }
                if(best!=label[v]) {groups[label[v]]^=bit(v);groups[best]|=bit(v);label[v]=best;changed=true;}
            }
        }
        std::vector<int> cut;
        for(int v=0;v<n;++v) for(int u=0;u<v;++u) if(label[u]==label[v]) {
            if(selected.a[u]&bit(v)) throw std::runtime_error("invalid restricted coloring");
            int id=ids[vertices[u]][vertices[v]];if(id) cut.push_back(id);
        }
        strengthen(cut);++colors;
    }
    void add_colors(const State& selected,const SmallColoring& cert) {
        std::vector<int> vertices(host.n);std::iota(vertices.begin(),vertices.end(),0);
        add_scoped_colors(selected,cert,vertices,0);
    }
public:
    // A vertex-deleted coloring at order 15 consists of four triples and
    // one pair. Root 14 has maximum degree and sees every color.
    Synthesis(const std::array<int,5>& root_counts,int repetitions) {
        std::array<int,5> sizes{2,3,3,3,3};
        std::vector<std::vector<int>> equivalent;
        int d=std::accumulate(root_counts.begin(),root_counts.end(),0);
        int next=0;fixed.n=15;planted.resize(14);
        for(int c=0;c<5;++c) {
            if(root_counts[c]<1 || root_counts[c]>sizes[c]) throw std::runtime_error("bad root distribution");
            std::vector<int> near,far;
            for(int i=0;i<sizes[c];++i) {
                int v=next++;blocks[c].push_back(v);planted[v]=c;
                if(i<root_counts[c]) {join_edge(fixed,14,v);near.push_back(v);}
                else far.push_back(v);
            }
            equivalent.push_back(near);equivalent.push_back(far);
        }
        host=fixed;
        for(int v=0;v<14;++v) for(int u=0;u<v;++u) if(planted[u]!=planted[v]) {
            ids[u][v]=ids[v][u]=variables.size();variables.emplace_back(u,v);join_edge(host,u,v);
        }
        last_var=variables.size()-1;
        for(int v=0;v<14;++v) {
            std::vector<int> neighbors;
            for(int u=0;u<14;++u) if(ids[u][v]) neighbors.push_back(ids[u][v]);
            at_least(neighbors,5-count(fixed.a[v]));
            for(auto& id:neighbors) id=-id;
            at_least(neighbors,int(neighbors.size())-d+count(fixed.a[v]));
        }
        for(int c=0;c<5;++c) for(int k=c+1;k<5;++k) if(root_counts[c]==1 && root_counts[k]==1)
            kempe_cuts(blocks[c][0],blocks[k][0],c,k);
        limit_independence(0,bit(15)-1,4);
        exclude_cliques(0,bit(15)-1,5);
        twelve_need_four();
        common_non_neighbors();
        for(const auto& b:equivalent) for(size_t j=1;j<b.size();++j) order_rows(b[j-1],b[j]);
        for(int j=0;j<repetitions;++j) {
            std::vector<int> perm(15);std::iota(perm.begin(),perm.end(),0);
            if(j) {
                std::array<int,5> group{0,1,2,3,4};
                for(int c=1;c<5;) {
                    int end=c+1;while(end<5 && root_counts[c]==root_counts[end]) ++end;
                    std::shuffle(group.begin()+c,group.begin()+end,rng);c=end;
                }
                for(int c=0;c<5;++c) {
                    auto b=blocks[group[c]];
                    std::shuffle(b.begin(),b.begin()+root_counts[c],rng);
                    std::shuffle(b.begin()+root_counts[c],b.end(),rng);
                    for(size_t i=0;i<b.size();++i) perm[blocks[c][i]]=b[i];
                }
            }
            std::vector<int> map(variables.size());
            for(size_t i=1;i<variables.size();++i) {
                auto [u,v]=variables[i];map[i]=ids[perm[u]][perm[v]];
                if(!map[i]) throw std::runtime_error("bad rooted symmetry");
            }
            actions.push_back(std::move(map));
        }
    }
    Synthesis(const std::array<int,5>& sizes,int boundary,int repetitions,const std::string& mode) {
        bool bounded=mode=="apex4" || mode=="edge4";
        bool twin=mode=="twins",apex=mode=="apex" || mode=="apex4",edge=mode=="edge" || mode=="edge4";
        if(!twin && !apex && !edge) throw std::runtime_error("unknown planted configuration");
        int roots=twin?4:(apex?5:2);
        if(boundary<0 || boundary>=(1<<(roots*(roots-1)/2))) throw std::runtime_error("invalid boundary");
        int n=std::accumulate(sizes.begin(),sizes.end(),0);
        if(n+twin*2+apex>max_vertices || *std::min_element(sizes.begin(),sizes.end())<1 || (edge && sizes[0]<2)) throw std::runtime_error("invalid five class sizes");
        planted.resize(n);int next=roots;
        for(int v=0;v<roots;++v) {int c=edge?0:v;blocks[c].push_back(v);planted[v]=c;}
        auto reserved=blocks;
        for(int c=0;c<5;++c) {
            while(int(blocks[c].size())<sizes[c]) {blocks[c].push_back(next);planted[next++]=c;}
        }
        fixed.n=n+(twin?2:apex?1:0);
        if(twin) join_edge(fixed,n,n+1);
        if(edge) join_edge(fixed,0,1);
        if(!edge) for(int v=0;v<roots;++v) {
            join_edge(fixed,n,v);if(twin) join_edge(fixed,n+1,v);
        }
        int j=0;
        for(int u=0;u<roots;++u) for(int v=u+1;v<roots;++v,++j)
            if(boundary&bit(j)) join_edge(fixed,u,v);
        host=fixed;
        for(int v=roots;v<n;++v) for(int u=0;u<v;++u) if(planted[u]!=planted[v]) {
            ids[u][v]=ids[v][u]=variables.size();variables.emplace_back(u,v);join_edge(host,u,v);
        }
        last_var=variables.size()-1;
        for(int v=0;v<n;++v) {
            std::vector<int> neighbor;
            for(int w=0;w<n;++w) if(ids[v][w]) neighbor.push_back(ids[v][w]);
            at_least(neighbor,5-count(fixed.a[v]));
        }
        if(edge) for(int c=1;c<5;++c) kempe_cuts(0,1,0,c,true);
        else for(int u=0;u<roots;++u) for(int v=u+1;v<roots;++v) kempe_cuts(u,v,u,v);
        // The apex and critical-edge modes target a globally minimum
        // counterexample, for which the five-clique reduction applies.
        if(twin) exclude_near_cliques(0,bit(host.n)-1,6,0);
        else exclude_cliques(0,bit(host.n)-1,5);
        if(bounded) limit_independence(0,bit(host.n)-1,5);
        for(int j=0;j<std::max(1,repetitions);++j) {
            std::vector<int> p(n);std::iota(p.begin(),p.end(),0);
            if(j) for(int c=0;c<5;++c) {
                auto b=blocks[c];std::shuffle(b.begin()+reserved[c].size(),b.end(),rng);
                for(size_t i=0;i<b.size();++i) p[blocks[c][i]]=b[i];
            }
            std::vector<int> map(variables.size());
            for(size_t i=1;i<variables.size();++i) {
                auto [u,v]=variables[i];map[i]=ids[p[u]][p[v]];
                if(!map[i]) throw std::runtime_error("bad host symmetry");
            }
            actions.push_back(std::move(map));
        }
    }
    int run(int limit) {
        for(int t=1;t<=limit;++t) {
            int result=solver.solve();
            if(result==20) {std::cerr<<"exhausted at iteration "<<t<<" colors="<<colors<<" paths="<<models<<" clauses="<<learned<<'\n';return 0;}
            if(result!=10) throw std::runtime_error("SAT search interrupted");
            State selected=fixed;
            for(size_t i=1;i<variables.size();++i) if(solver.val(i)>0) join_edge(selected,variables[i].first,variables[i].second);
            SmallColoring check(selected.a,selected.n);bool colorable=check.find();
            auto m=read_model(selected,!colorable);
            if(!colorable && m.proof=="?") {
                std::cout<<graph6(selected.a,selected.n)<<std::endl;
                std::cerr<<"candidate at iteration "<<t<<'\n';return 3;
            }
            if(colorable) add_colors(selected,check);
            if(m.proof!="?") {
                std::vector<int> blockers;for(auto [u,v]:m.used) if(ids[u][v]) blockers.push_back(-ids[u][v]);
                strengthen(blockers);++models;
            }
            if(t%1000==0) std::cerr<<"iterations="<<t<<" colors="<<colors<<" paths="<<models<<" clauses="<<learned<<'\n';
        }
        std::cerr<<"iteration limit colors="<<colors<<" paths="<<models<<" clauses="<<learned<<'\n';return 1;
    }
};
#ifndef SYNTHESIS_LIBRARY
int main(int argc,char** argv) {
    if(argc==10 && std::string(argv[1])=="fifteen") {
        std::array<int,5> counts;for(int i=0;i<5;++i) counts[i]=std::stoi(argv[i+2]);
        rng.seed(std::stoull(argv[8]));return Synthesis(counts,std::stoi(argv[7])).run(std::stoi(argv[9]));
    }
    if(argc!=10 && argc!=11) throw std::runtime_error("supply 5 planted class sizes, boundary edge mask, symmetry samples, seed, iteration limit and optional twins, apex or edge mode");
    std::array<int,5> sizes;for(int i=0;i<5;++i) sizes[i]=std::stoi(argv[i+1]);
    rng.seed(std::stoull(argv[8]));return Synthesis(sizes,std::stoi(argv[6]),std::stoi(argv[7]),argc==11?argv[10]:"twins").run(std::stoi(argv[9]));
}
#endif
