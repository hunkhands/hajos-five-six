// Test all graphs obtained from a fixed induced graph by adjoining an
// independent set of arbitrary size, with unrestricted neighborhoods.
#define HAJOS_MAX_VERTICES 62
#include "critical_search_graph.hpp"
#include "cadical.hpp"
#include <map>
#include <set>

using Coloring=std::vector<Mask>;
enum class Outcome { base, one_coloring, closure, unresolved, counter, local };

class IndependentExtensions {
    const State base;
    const int k;
    CaDiCaL::Solver sat;
    std::vector<int8_t> safe;
    std::vector<Mask> neighborhoods{0};
    std::vector<std::vector<int>> color_clauses;
    std::map<std::pair<std::vector<Mask>,int>,int> hall_gates;
    int variables=0;

    void clause(const std::vector<int>& q) {for(int u:q)sat.add(u);sat.add(0);}
    bool single(Mask neighbors) {
        auto& val=safe[neighbors];
        if(val<0)val=checked_proof(add_vertex(base.a,base.n,neighbors),base.n+1,k,true)=="?";
        return val;
    }
    Coloring colors(const SmallColoring& c,Mask set) const {
        Coloring out;
        while(set){Mask group=c.class_of(first(set))&set;out.push_back(group);set&=~group;}
        return out;
    }
    bool vulnerable(const Coloring& c,unsigned i=0,Mask representatives=0) {
        if(i==c.size())return single(representatives);
        for(Mask q=c[i];q;q&=q-1)if(vulnerable(c,i+1,representatives|(q&-q)))return true;
        return false;
    }
    bool one_coloring(const Coloring& c) {
        return int(c.size())<k-1 || !vulnerable(c);
    }
    void generate() {
        const unsigned end=1u<<base.n;
        for(unsigned n=1;n<end;++n) {
            int s=count(n);
            if(s==1){safe[n]=1;continue;}
            if(safe[n]<0) {
                bool allowed=true;
                for(unsigned a=n;a&&allowed;a&=a-1)allowed=safe[n^(a&-a)]==1;
                if(allowed && (s==2 || s==k-1))allowed=single(n);
                safe[n]=allowed;
            }
            if(s>=k-1 && safe[n])neighborhoods.push_back(n);
        }
        variables=int(neighborhoods.size())-1;
    }
    bool find_universal_coloring() const {
        CaDiCaL::Solver coloring;
        auto put=[&](const std::vector<int>& q){for(int lit:q)coloring.add(lit);coloring.add(0);};
        int q=k-1,high=base.n*q;
        auto cell=[&](int v,int c){return q*v+c+1;};
        for(int v=0;v<base.n;++v) {
            std::vector<int> row;
            for(int c=0;c<q;++c) {
                int x=cell(v,c);row.push_back(x);
                for(int d=0;d<c;++d)put({-x,-cell(v,d)});
                if(c) {
                    std::vector<int> earlier{-x};
                    for(int u=0;u<v;++u)earlier.push_back(cell(u,c-1));
                    put(earlier);
                }
                for(int u=0;u<v;++u)if(base.a[v]&bit(u))put({-x,-cell(u,c)});
            }
            put(row);
        }
        for(Mask t:neighborhoods)if(count(t)==q) {
            std::vector<int> missing;
            for(int c=0;c<q;++c) {
                int absent=++high;missing.push_back(absent);
                for(Mask m=t;m;m&=m-1)put({-absent,-cell(first(m),c)});
            }
            put(missing);
        }
        int status=coloring.solve();if(status==20)return false;
        if(status!=10)throw std::runtime_error("coloring solver interrupted");
        std::vector<int> grouped(base.n);
        for(int v=0;v<base.n;++v)for(int c=0;c<q;++c)
            if(coloring.val(cell(v,c))>0)grouped[v]=c;
        for(auto [u,v]:pairs(base,true))if(grouped[u]==grouped[v])throw std::runtime_error("invalid universal coloring");
        for(Mask t:neighborhoods) {
            int seen=0;for(Mask m=t;m;m&=m-1)seen|=1<<grouped[first(m)];
            if(count(seen)==q)throw std::runtime_error("a safe star blocks the universal coloring");
        }
        return true;
    }
    bool add_coloring(const Coloring& c) {
        if(int(c.size())!=k-1)return false;
        std::vector<int> candidates;
        for(size_t i=1;i<neighborhoods.size();++i) {
            bool rainbow=true;for(Mask part:c)if(!(part&neighborhoods[i])){rainbow=false;break;}
            if(rainbow)candidates.push_back(i);
        }
        if(candidates.empty())return false;
        clause(candidates);color_clauses.push_back(std::move(candidates));return true;
    }
    std::vector<int> small_cover() {
        // Take a subcover of this SAT assignment. Removing neighborhoods
        // preserves every subdivision exclusion learned by the solver.
        std::vector<std::vector<int>> incidence(neighborhoods.size());
        for(size_t j=0;j<color_clauses.size();++j)
            for(int i:color_clauses[j])if(sat.val(i)>0)incidence[i].push_back(j);
        std::vector<bool> uncovered(color_clauses.size(),true);
        std::vector<int> chosen;int pending=int(uncovered.size());
        while(pending) {
            int best=0,score=0;
            for(size_t i=1;i<incidence.size();++i) {
                int hits=0;for(int j:incidence[i])hits+=uncovered[j];
                if(hits>score || (hits && hits==score&&count(neighborhoods[i])<count(neighborhoods[best]))) {
                    score=hits;best=i;
                }
            }
            if(!best)throw std::runtime_error("SAT model missed a coloring clause");
            chosen.push_back(best);
            for(int j:incidence[best])if(uncovered[j]){uncovered[j]=false;--pending;}
        }
        return chosen;
    }
    int hall_gate(std::vector<Mask> demand,int threshold) {
        std::sort(demand.begin(),demand.end());
        demand.erase(std::unique(demand.begin(),demand.end()),demand.end());
        auto [where,fresh]=hall_gates.emplace(std::make_pair(demand,threshold),0);
        if(!fresh)return where->second;
        int g=++variables;where->second=g;
        std::vector<int> seen(threshold+1);
        for(size_t i=1;i<neighborhoods.size();++i) {
            bool supplies=false;
            for(Mask d:demand)if(!(d&~neighborhoods[i])){supplies=true;break;}
            if(!supplies)continue;
            if(threshold==1){clause({-g,-int(i)});continue;}
            std::vector<int> next(threshold+1);
            for(int h=1;h<=threshold;++h) {
                if(h>1&&!seen[h-1])break;
                next[h]=++variables;
                if(seen[h])clause({-seen[h],next[h]});
                if(h==1)clause({-int(i),next[h]});
                else clause({-int(i),-seen[h-1],next[h]});
            }
            seen=std::move(next);
        }
        if(seen[threshold])clause({-g,-seen[threshold]});
        return g;
    }
    void exclude(const Model& model,const std::vector<int>& chosen) {
        std::vector<Mask> support(chosen.size());
        for(auto [u,v]:model.used)if(v>=base.n) {
            if(u>=base.n)throw std::runtime_error("outside vertices were adjacent");
            support[v-base.n]|=bit(u);
        }
        std::vector<int> exact;std::vector<Mask> demand;
        for(size_t i=0;i<chosen.size();++i)if(support[i]) {
            exact.push_back(-chosen[i]);demand.push_back(support[i]);
        }
        if(demand.size()<2)throw std::runtime_error("individually checked neighborhood acquired a subdivision");
        clause(exact);
        if(demand.size()>4 || neighborhoods.size()>3500)return;
        std::vector<int> obstruction;
        for(unsigned subset=1;subset<(1u<<demand.size());++subset) {
            std::vector<Mask> required;
            for(unsigned s=subset;s;s&=s-1)required.push_back(demand[first(s)]);
            obstruction.push_back(hall_gate(required,int(required.size())));
        }
        clause(obstruction);
    }
public:
    size_t safe_count()const{return neighborhoods.size()-1;}
    int rounds=0;
    bool no_common_coloring=false;
    IndependentExtensions(State g,int level):base(g),k(level),safe(size_t(1)<<g.n,-1) {}
    Outcome run(int limit,int local_limit=0) {
        if(checked_proof(base.a,base.n,k,true)!="?")return Outcome::base;
        SmallColoring low(base.a,base.n,k-2);if(low.find())return Outcome::one_coloring;
        SmallColoring normal(base.a,base.n,k-1);
        if(!normal.find()){std::cout<<graph6(base.a,base.n)<<std::endl;return Outcome::counter;}
        Mask all=bit(base.n)-1;
        Coloring initial=colors(normal,all);
        if(one_coloring(initial))return Outcome::one_coloring;
        for(int v=0;v<base.n;++v) {
            State without=base;
            for(Mask q=base.a[v];q;q&=q-1)cut(without,v,first(q));
            SmallColoring rest(without.a,base.n,k-2);
            if(rest.find()) {
                auto c=colors(rest,all^bit(v));c.push_back(bit(v));
                if(one_coloring(c))return Outcome::one_coloring;
            }
        }
        generate();if(find_universal_coloring())return Outcome::one_coloring;
        no_common_coloring=true;
        if(!add_coloring(initial))throw std::runtime_error("inconsistent transversal oracle");
        while(rounds++<limit) {
            int status=sat.solve();if(status==20)return Outcome::closure;
            if(status!=10)throw std::runtime_error("SAT search interrupted");
            auto chosen=small_cover();
            if(base.n+int(chosen.size())>max_vertices)return Outcome::unresolved;
            State graph=base;
            for(int i:chosen){graph.a=add_vertex(graph.a,graph.n,neighborhoods[i]);++graph.n;}
            SmallColoring c(graph.a,graph.n,k-1);bool has_color=c.find();
            if(has_color && !add_coloring(colors(c,all)))return Outcome::one_coloring;
            auto proof=checked_proof(graph.a,graph.n,k,!has_color);
            if(proof!="?") {
                auto model=decode_model(graph,k,proof);
                if(!local_limit || count(model.vertices&~(bit(base.n)-1))<=local_limit)exclude(model,chosen);
                else if(!has_color) {
                    std::vector<int> subset;
                    auto test=[&](auto&& self,int first_index)->bool {
                        if(int(subset.size())==local_limit) {
                            State small=base;
                            for(int id:subset){small.a=add_vertex(small.a,small.n,neighborhoods[id]);++small.n;}
                            auto path=checked_proof(small.a,small.n,k,true);
                            if(path=="?")return false;
                            exclude(decode_model(small,k,path),subset);return true;
                        }
                        for(int a=first_index;a<=int(chosen.size())-(local_limit-int(subset.size()));++a){
                            subset.push_back(chosen[a]);if(self(self,a+1))return true;subset.pop_back();
                        }
                        return false;
                    };
                    if(!test(test,0)) {
                        std::cerr<<"local obstruction level="<<local_limit<<" base="<<graph6(base.a,base.n)
                            <<" whole="<<graph6(graph.a,graph.n)<<" outside="<<chosen.size()<<'\n';
                        return Outcome::local;
                    }
                }
            }
            else if(!has_color) {
                std::cout<<graph6(graph.a,graph.n)<<std::endl;return Outcome::counter;
            }
        }
        return Outcome::unresolved;
    }
};

int main(int argc,char** argv) {
    if(argc!=3&&argc!=4)throw std::runtime_error("supply threshold, per-base iteration limit, and optionally a local star limit; input is graph6");
    int k=std::stoi(argv[1]),limit=std::stoi(argv[2]);
    int local_limit=argc==4?std::stoi(argv[3]):0;
    if(k<5||k>6||limit<1||local_limit<0||local_limit>6)throw std::runtime_error("invalid search parameters");
    std::array<size_t,6> counts{};std::string record;size_t n=0;
    while(std::getline(std::cin,record)) {
        State base=from_record(record);if(base.n>20)throw std::runtime_error("base order exceeds mask budget");
        IndependentExtensions search(base,k);auto result=search.run(limit,local_limit);++counts[int(result)];++n;
        if(search.no_common_coloring && counts[2]+counts[3]<=4)
            std::cerr<<"no common coloring base="<<record<<" safe neighborhoods="<<search.safe_count()<<" rounds="<<search.rounds<<'\n';
        if(result==Outcome::counter)return 3;
        if(result==Outcome::unresolved)std::cerr<<"inconclusive base="<<record<<" safe neighborhoods="<<search.safe_count()<<" rounds="<<search.rounds<<'\n';
        if(n<=3 || n%100==0)std::cerr<<"bases="<<n<<" base subdivisions="<<counts[0]<<" common colorings="<<counts[1]<<" SAT closures="<<counts[2]<<" unresolved="<<counts[3]<<'\n';
    }
    std::cerr<<"complete bases="<<n<<" base subdivisions="<<counts[0]<<" common colorings="<<counts[1]<<" SAT closures="<<counts[2]<<" unresolved="<<counts[3]<<'\n';
}
