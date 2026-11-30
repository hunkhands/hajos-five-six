// Compare the four-terminal profile prediction with direct searches on whole
// glued graphs. Different filenames may supply different types of pieces.
#define HAJOS_MAX_VERTICES 62
#include "critical_search_graph.hpp"
#include <set>

using Bits=uint64_t;
using Label=std::array<int,4>;
constexpr std::array<Edge,6> ports={{{0,1},{0,2},{0,3},{1,2},{1,3},{2,3}}};
struct Piece {unsigned colors;Bits route,danger;State g;};
struct Placed {const Piece* p;Label labeling;std::array<int,64> into{};Bits route=0;};

void partitions(Label a,int pos,int used,std::vector<Label>& all) {
    if(pos==4) {all.push_back(a);return;}
    for(int i=0;i<=used;++i) {a[pos]=i;partitions(a,pos+1,std::max(used,i+1),all);}
}
Placed place(const Piece& p,State& g) {
    Placed out{&p,{0,1,2,3}};std::shuffle(out.labeling.begin(),out.labeling.end(),rng);
    auto map=[&](int v){return v<4?out.labeling[v]:g.n+v-4;};
    for(auto [u,v]:pairs(p.g,true)) join_edge(g,map(u),map(v));
    g.n+=p.g.n-4;
    for(int mask=0;mask<64;++mask) {
        int transform=0;
        for(int i=0;i<6;++i) if(mask&(1<<i)) {
            auto [u,v]=ports[i];int a=out.labeling[u],b=out.labeling[v];
            auto edge=Edge{std::min(a,b),std::max(a,b)};
            int j=std::find(ports.begin(),ports.end(),edge)-ports.begin();
            transform|=1<<j;
        }
        out.into[transform]=mask;
        if((p.route>>mask)&1) out.route|=Bits(1)<<transform;
    }
    return out;
}
int main(int argc,char** argv) {
    if(argc<4) throw std::runtime_error("supply trials, seed and profile lists");
    rng.seed(std::stoull(argv[2]));std::vector<Piece> pool;
    for(int i=3;i<argc;++i) {
        std::ifstream f(argv[i]);unsigned colors;Bits route,danger;std::string row;
        while(f>>colors>>route>>danger>>row) pool.push_back({colors,route,danger,from_record(row)});
        if(!f.eof()) throw std::runtime_error("invalid profile source");
    }
    if(pool.empty()) throw std::runtime_error("empty pool");
    std::vector<int> small;
    for(int i=0;i<int(pool.size());++i) if(pool[i].g.n<=8) small.push_back(i);
    std::vector<Label> all;partitions({},0,0,all);int colorable=0,models=0;
    int trials=std::stoi(argv[1]);
    for(int t=0;t<trials;++t) {
        State g;g.n=4;int boundary=t%3==0?draw(64):0;
        for(int j=0;j<6;++j) if(boundary&(1<<j)) join_edge(g,ports[j].first,ports[j].second);
        std::vector<Placed> pieces;int n=2+(t%4==0);
        for(int j=0;j<n;++j) {
            int index=!small.empty() && t%2==0?small[draw(small.size())]:draw(pool.size());
            pieces.push_back(place(pool[index],g));
        }
        bool pred_color=false,pred_tk=false;
        for(auto pattern:all) {
            bool ok=true;
            for(int j=0;j<6;++j) if((boundary&(1<<j)) && pattern[ports[j].first]==pattern[ports[j].second]) ok=false;
            for(const auto& side:pieces) {
                Label normalized{},names{-1,-1,-1,-1};int next=0;
                for(int i=0;i<4;++i) {
                    int c=pattern[side.labeling[i]];if(names[c]<0) names[c]=next++;
                    normalized[i]=names[c];
                }
                int index=std::find(all.begin(),all.end(),normalized)-all.begin();
                if(!(side.p->colors&(1u<<index))) ok=false;
            }
            if(ok) pred_color=true;
        }
        for(size_t i=0;i<pieces.size();++i) {
            Bits out=Bits(1)<<boundary;
            for(size_t j=0;j<pieces.size();++j) if(i!=j) {
                Bits next=0;
                for(Bits x=out;x;x &= x-1) for(Bits y=pieces[j].route;y;y &= y-1)
                    next|=Bits(1)<<(first(x)|first(y));
                out=next;
            }
            for(;out;out &= out-1) if((pieces[i].p->danger>>pieces[i].into[first(out)])&1) pred_tk=true;
        }
        bool observed_color=SmallColoring(g.a,g.n).find(),observed_tk=certified(g.a,g.n);
        if(observed_color!=pred_color || observed_tk!=pred_tk)
            throw std::runtime_error("profile disagreement for "+graph6(g.a,g.n));
        colorable+=observed_color;models+=observed_tk;
    }
    std::cerr<<"verified assemblies="<<trials<<" colorable="<<colorable<<" subdivisions="<<models<<'\n';
}
