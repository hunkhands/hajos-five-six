// Explore all edge deletions within a bounded number of added edges of
// a graph with few proper colorings. Every forbidden interval is certified.
#define SYNTHESIS_LIBRARY
#include "twin_synthesis.cpp"

class Neighborhood : public Synthesis {
    State base;int k;std::array<Mask,5> classes{};
    size_t preload=0;
    void exclude_coloring(const std::array<Mask,5>& parts) {
        std::vector<int> defect;
        for(Mask group:parts) for(Mask a=group;a;a&=a-1)for(Mask b=a&(a-1);b;b&=b-1)
            defect.push_back(ids[first(a)][first(b)]);
        clause(defect);
    }
    void near_colors(Mask left,int used,int budget) {
        if(!left){exclude_coloring(classes);++preload;return;}
        int best=-1,score=-1,lower=0;
        for(Mask s=left;s;s&=s-1) {
            int v=first(s),minimum=base.n,forbidden=0;
            for(int c=0;c<k-1;++c){int d=count(base.a[v]&classes[c]);minimum=std::min(minimum,d);forbidden+=(d>0);}
            if((lower+=minimum)>budget)return;
            int rank=64*forbidden+count(base.a[v]&left);if(rank>score){score=rank;best=v;}
        }
        for(int c=0;c<std::min(k-1,used+1);++c) {
            int cost=count(base.a[best]&classes[c]);if(cost>budget)continue;
            classes[c]|=bit(best);near_colors(left^bit(best),std::max(used,c+1),budget-cost);classes[c]^=bit(best);
        }
    }
    void cap_additions(const std::vector<int>& extras,int radius) {
        if(!radius){for(int e:extras)clause({-e});return;}
        std::vector<int> reached(radius+1);
        for(int edge:extras) {
            std::vector<int> next(radius+1);
            for(int j=1;j<=radius;++j) {
                next[j]=++last_var;
                if(reached[j])clause({-reached[j],next[j]});
                if(j==1)clause({-edge,next[j]});
                if(j>1&&reached[j-1])clause({-edge,-reached[j-1],next[j]});
            }
            if(reached[radius])clause({-edge,-reached[radius]});
            reached=std::move(next);
        }
    }
    void coloring_reason(const State& selected,const SmallColoring& coloring) {
        std::array<Mask,5> groups{};Mask remaining=bit(base.n)-1;
        int i=0;while(remaining){groups[i]=coloring.class_of(first(remaining));remaining&=~groups[i++];}
        bool moved=true;
        while(moved) {
            moved=false;
            for(int v=0;v<base.n;++v) {
                int old=0;while(!(groups[old]&bit(v)))++old;
                int best=old,loss=count(base.a[v]&groups[old]);
                for(int c=0;c<k-1;++c)if(!(selected.a[v]&groups[c])&&count(base.a[v]&groups[c])<loss) {
                    best=c;loss=count(base.a[v]&groups[c]);
                }
                if(best!=old){groups[old]^=bit(v);groups[best]|=bit(v);moved=true;}
            }
        }
        exclude_coloring(groups);
    }
public:
    Neighborhood(State g,int level,int radius,int defects,bool smallest):base(g),k(level) {
        if(k<5||k>6||radius<0)throw std::runtime_error("invalid neighborhood");
        fixed.n=host.n=base.n;std::vector<int> extra;
        for(int v=0;v<base.n;++v)for(int u=0;u<v;++u) {
            int id=variables.size();ids[v][u]=ids[u][v]=id;variables.emplace_back(u,v);
            join_edge(host,u,v);if(!(base.a[v]&bit(u)))extra.push_back(id);
        }
        last_var=variables.size()-1;cap_additions(extra,radius);
        std::vector<int> active;
        for(int v=0;v<base.n;++v) {
            int on=++last_var;active.push_back(on);std::vector<int> incident;
            for(int u=0;u<base.n;++u)if(u!=v){int e=ids[v][u];clause({-e,on});incident.push_back(e);}
            at_least(incident,k-1,on);
        }
        at_least(active,14);
        if(smallest)exclude_cliques(0,bit(base.n)-1,k-1);
        near_colors(bit(base.n)-1,0,defects);
        std::cerr<<"preloaded colorings="<<preload<<" optional additions="<<extra.size()<<'\n';
    }
    int search(int limit) {
        for(int t=0;t<limit;++t) {
            int result=solver.solve();
            if(result==20){std::cerr<<"exhausted iterations="<<t<<" colorings="<<colors<<" subdivisions="<<models<<'\n';return 0;}
            if(result!=10)throw std::runtime_error("search interrupted");
            State selected=fixed;
            for(size_t i=1;i<variables.size();++i)if(solver.val(i)>0)join_edge(selected,variables[i].first,variables[i].second);
            SmallColoring colors_found(selected.a,selected.n,k-1);bool yes=colors_found.find();
            if(yes){coloring_reason(selected,colors_found);++colors;}
            State core=selected;
            if(!yes) {
                auto edges=pairs(core,true);std::shuffle(edges.begin(),edges.end(),rng);
                for(auto [u,v]:edges) {
                    cut(core,u,v);if(SmallColoring(core.a,core.n,k-1).find())join_edge(core,u,v);
                }
            }
            auto model=decode_model(core,k,checked_proof(core.a,core.n,k,!yes));
            if(model.proof!="?"){
                std::vector<int> cut;for(auto [u,v]:model.used)cut.push_back(-ids[u][v]);clause(cut);++models;
            }else if(!yes){std::cout<<graph6(core.a,core.n)<<std::endl;return 3;}
            if((t+1)%2000==0)std::cerr<<"iterations="<<t+1<<" colors="<<colors<<" models="<<models<<'\n';
        }
        std::cerr<<"iteration limit\n";return 1;
    }
};
int main(int argc,char** argv) {
    if(argc!=6&&argc!=7)throw std::runtime_error("supply graph6 file, k, addition radius, preload defects, limit and optionally smallest");
    std::ifstream file(argv[1]);std::string row;if(!(file>>row))throw std::runtime_error("missing graph");
    rng.seed(8937);
    if(argc==7&&std::string(argv[6])!="smallest")throw std::runtime_error("unknown search mode");
    return Neighborhood(from_record(row),std::stoi(argv[2]),std::stoi(argv[3]),std::stoi(argv[4]),argc==7).search(std::stoi(argv[5]));
}
