// At order 15 and independence number at most three, every five-coloring
// partitions the vertices into five independent triples. Block all such
// partitions before asking for the first candidate graph.
#define SYNTHESIS_LIBRARY
#include "twin_synthesis.cpp"

struct ClauseTrie {
    struct Node {std::vector<std::pair<int,int>> children;bool end=false;};
    std::vector<Node> nodes{{}};
    bool contains(int node,const std::vector<int>& set,size_t pos) const {
        if(nodes[node].end) return true;
        for(auto [key,child]:nodes[node].children) {
            auto it=std::lower_bound(set.begin()+pos,set.end(),key);
            if(it!=set.end() && *it==key && contains(child,set,it-set.begin()+1)) return true;
        }
        return false;
    }
    void add(const std::vector<int>& set) {
        int node=0;
        for(int key:set) {
            auto& sons=nodes[node].children;
            auto it=std::find_if(sons.begin(),sons.end(),[&](auto a){return a.first==key;});
            if(it!=sons.end()) {node=it->second;continue;}
            int child=nodes.size();sons.emplace_back(key,child);nodes.emplace_back();node=child;
        }
        nodes[node].end=true;
    }
};
class FactorSearch : public Synthesis {
    std::array<std::vector<std::pair<Mask,std::vector<int>>>,15> triples;
    std::vector<std::vector<int>> formulas;
    std::set<Mask> hall_roots;
    void exclude_short_subdivisions(Mask roots) {
        // For these six branches, match each missing pair to a distinct
        // common neighbor outside the branches. No such matching can cover
        // all missing pairs. Hall gives a nonempty deficient set of pairs.
        Mask outside=(bit(15)-1)^roots;
        std::array<int,15> neighbor{};
        std::vector<int> threshold;
        for(Mask s=outside;s;s&=s-1) {
            int z=first(s);neighbor[z]=++last_var;threshold.push_back(-neighbor[z]);
        }
        for(Mask s=roots;s;s&=s-1) for(Mask t=s&(s-1);t;t&=t-1) {
            int u=first(s),v=first(t);
            if(fixed.a[u]&bit(v)) continue;
            int demand=++last_var;threshold.push_back(demand);
            if(ids[u][v]) clause({-demand,-ids[u][v]});
            for(Mask n=outside&host.a[u]&host.a[v];n;n&=n-1) {
                int z=first(n);std::vector<int> cover{-demand,neighbor[z]};
                for(int e:{ids[u][z],ids[v][z]}) if(e) cover.push_back(-e);
                clause(cover);
            }
        }
        at_least(threshold,count(outside)+1);
    }
    void partitions(Mask left,std::vector<int>& reason) {
        if(!left) {
            formulas.push_back(reason);
            std::sort(formulas.back().begin(),formulas.back().end());
            return;
        }
        for(const auto& [three,edges]:triples[first(left)]) if(!(three&~left)) {
            size_t initial=reason.size();reason.insert(reason.end(),edges.begin(),edges.end());
            partitions(left^three,reason);reason.resize(initial);
        }
    }
public:
    void require_vertex_critical() {
        for(int r=0;r<14;++r) {
            std::vector<int> vertices;
            for(int v=0;v<15;++v) if(v!=r) vertices.push_back(v);
            std::array<std::array<int,5>,15> mark{};
            std::array<std::vector<int>,5> previous,support;
            for(int v:vertices) {
                std::vector<int> row;
                for(int c=0;c<5;++c) {
                    int x=++last_var;mark[v][c]=x;row.push_back(x);
                    if(c) {
                        auto precedes=previous[c-1];precedes.push_back(-x);
                        clause(precedes);
                    }
                    if(fixed.a[r]&bit(v)) support[c].push_back(x);
                    else if(ids[r][v]) {
                        int both=++last_var;
                        clause({-both,x});clause({-both,ids[r][v]});support[c].push_back(both);
                    }
                }
                clause(row);
                for(int c=0;c<5;++c) {
                    for(int d=0;d<c;++d) clause({-row[c],-row[d]});
                    previous[c].push_back(row[c]);
                }
            }
            for(int c=0;c<5;++c) {
                clause(support[c]);
                for(size_t i=1;i<vertices.size();++i) for(size_t j=0;j<i;++j) {
                    int u=vertices[i],v=vertices[j];if(!(host.a[u]&bit(v))) continue;
                    std::vector<int> edge{-mark[u][c],-mark[v][c]};
                    if(ids[u][v]) edge.push_back(-ids[u][v]);clause(edge);
                }
            }
        }
    }
    FactorSearch(const std::array<int,5>& counts,int symmetries):Synthesis(counts,symmetries) {
        for(int a=0;a<15;++a) for(int b=a+1;b<15;++b) for(int c=b+1;c<15;++c) {
            if((fixed.a[a]&(bit(b)|bit(c))) || (fixed.a[b]&bit(c))) continue;
            std::vector<int> edges;
            for(int e:{ids[a][b],ids[a][c],ids[b][c]}) if(e) edges.push_back(e);
            triples[a].emplace_back(bit(a)|bit(b)|bit(c),std::move(edges));
        }
        std::vector<int> reason;partitions(bit(15)-1,reason);
        std::sort(formulas.begin(),formulas.end(),[](const auto& a,const auto& b){
            return a.size()!=b.size()?a.size()<b.size():a<b;
        });
        size_t all=formulas.size(),retained=0;
        formulas.erase(std::unique(formulas.begin(),formulas.end()),formulas.end());
        ClauseTrie minimal;
        for(const auto& q:formulas) if(!minimal.contains(0,q,0)) {
            minimal.add(q);clause(q);++retained;
        }
        formulas.clear();formulas.shrink_to_fit();
        std::cerr<<"admissible partitions="<<all<<" minimal coloring exclusions="<<retained<<'\n';
    }
    int hall_search(int limit) {
        for(int t=1;t<=limit;++t) {
            int result=solver.solve();
            if(result==20) {std::cerr<<"exhausted iterations="<<t-1<<" Hall sets="<<hall_roots.size()<<'\n';return 0;}
            if(result!=10) throw std::runtime_error("search interrupted");
            State selected=fixed;
            for(size_t i=1;i<variables.size();++i)
                if(solver.val(i)>0) join_edge(selected,variables[i].first,variables[i].second);
            auto model=read_model(selected,true);
            if(model.proof=="?") {
                if(SmallColoring(selected.a,15).find()) throw std::runtime_error("factor constraint missed a coloring");
                std::cout<<graph6(selected.a,15)<<std::endl;return 3;
            }
            Mask roots=0;for(int i=0;i<6;++i) roots|=bit(model.proof[i]-'A');
            if(hall_roots.insert(roots).second) exclude_short_subdivisions(roots);
            std::vector<int> blockers;
            for(auto [u,v]:model.used) if(ids[u][v]) blockers.push_back(-ids[u][v]);
            strengthen(blockers);
            if(t%1000==0) std::cerr<<"iteration="<<t<<" Hall sets="<<hall_roots.size()<<" path exclusions="<<learned<<'\n';
        }
        std::cerr<<"iteration limit\n";return 1;
    }
};
int main(int argc,char** argv) {
    if(argc!=9 && argc!=10) throw std::runtime_error("supply five root counts, symmetry samples, seed, limit, optional hall");
    std::array<int,5> counts;
    for(int i=0;i<5;++i) counts[i]=std::stoi(argv[i+1]);
    rng.seed(std::stoull(argv[7]));
    FactorSearch search(counts,std::stoi(argv[6]));int limit=std::stoi(argv[8]);
    if(argc==9) return search.run(limit);
    std::string mode=argv[9];
    if(mode=="critical" || mode=="critical-hall") search.require_vertex_critical();
    if(mode=="critical") return search.run(limit);
    if(mode!="hall" && mode!="critical-hall") throw std::runtime_error("unknown search mode");
    return search.hall_search(limit);
}
