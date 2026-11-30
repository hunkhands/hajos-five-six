// Search edge subgraphs of a line graph. A near-proper coloring of the
// host forces at least one of its monochromatic conflicts to be retained.
#define SYNTHESIS_LIBRARY
#include "twin_synthesis.cpp"

class ConflictSearch : public Synthesis {
    std::set<std::vector<int>> short_clauses;
    std::array<Mask,5> classes{};
    void color_with_defects(Mask left,int used,int budget) {
        if(!left) {
            std::vector<int> edges;
            for(auto group:classes) for(Mask s=group;s;s&=s-1)
                for(Mask t=(s&(s-1))&host.a[first(s)];t;t&=t-1)
                    edges.push_back(ids[first(s)][first(t)]);
            std::sort(edges.begin(),edges.end());
            if(short_clauses.insert(edges).second) clause(edges);
            return;
        }
        int best=-1,score=-1,lower=0;
        for(Mask s=left;s;s&=s-1) {
            int v=first(s),min_cost=host.n,blocked=0;
            for(int c=0;c<5;++c) {
                int cost=count(host.a[v]&classes[c]);min_cost=std::min(min_cost,cost);blocked+=(cost>0);
            }
            lower+=min_cost;if(lower>budget) return;
            int rank=32*blocked+count(left&host.a[v]);
            if(rank>score){score=rank;best=v;}
        }
        for(int c=0;c<std::min(5,used+1);++c) {
            int cost=count(host.a[best]&classes[c]);if(cost>budget) continue;
            classes[c]|=bit(best);
            color_with_defects(left^bit(best),std::max(used,c+1),budget-cost);
            classes[c]^=bit(best);
        }
    }
public:
    ConflictSearch(const std::vector<Edge>& base,int defect) {
        if(base.size()>max_vertices || base.size()<6) throw std::runtime_error("unsupported edge count");
        fixed.n=base.size();host=fixed;
        for(size_t j=1;j<base.size();++j) for(size_t i=0;i<j;++i) {
            auto [a,b]=base[i];auto [c,d]=base[j];
            if(a!=c && a!=d && b!=c && b!=d) continue;
            ids[i][j]=ids[j][i]=variables.size();variables.emplace_back(i,j);join_edge(host,i,j);
        }
        last_var=variables.size()-1;std::vector<int> active;
        for(int v=0;v<host.n;++v) {
            int on=++last_var;active.push_back(on);std::vector<int> neighbors;
            for(Mask s=host.a[v];s;s&=s-1) {
                int e=ids[v][first(s)];neighbors.push_back(e);clause({-e,on});
            }
            at_least(neighbors,5,on);
        }
        at_least(active,14);
        std::vector<int> identity(variables.size());std::iota(identity.begin(),identity.end(),0);
        actions.push_back(identity);
        color_with_defects(bit(host.n)-1,0,defect);
        std::cerr<<"host order="<<host.n<<" optional edges="<<variables.size()-1
                 <<" initial coloring clauses="<<short_clauses.size()<<'\n';
    }
};
int main(int argc,char** argv) {
    if(argc<5) throw std::runtime_error("supply defect, limit and base edges as u-v");
    std::vector<Edge> edges;
    for(int i=3;i<argc;++i) {
        std::string item=argv[i];size_t dash=item.find('-');if(dash==std::string::npos)throw std::runtime_error("bad edge");
        int a=std::stoi(item.substr(0,dash)),b=std::stoi(item.substr(dash+1));
        if(a<0||b<0||a==b)throw std::runtime_error("loop or negative endpoint");
        edges.emplace_back(a,b);
    }
    return ConflictSearch(edges,std::stoi(argv[1])).run(std::stoi(argv[2]));
}
