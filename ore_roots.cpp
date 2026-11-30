// All six-Ore graphs of each requested order. A rooted two-terminal piece
// is quotiented by isomorphisms preserving its unordered pair of terminals.
#include "critical_search_graph.hpp"
#include <set>

extern "C" void hajos_marked_labels(const uint32_t*,int,int,int,int*);
std::string key(const State& g,int x=-1,int y=-1) {
    int order[max_vertices];hajos_marked_labels(g.a.data(),g.n,x,y,order);
    std::vector<int> labels(g.n);
    for(int v=0;v<g.n;++v) labels[order[v]]=v;
    auto copy=project(g,labels,g.n);return graph6(copy.a,copy.n);
}
std::string terminal_key(const State& g,int a,int b) {
    return std::min(key(g,a,b),key(g,b,a));
}
struct Pieces {std::set<std::string> edge_side,split_side;};
Pieces terminals(const std::set<std::string>& records) {
    Pieces p;
    for(const auto& row:records) {
        auto g=from_record(row);
        for(auto [v,w]:pairs(g,true)) {
            cut(g,v,w);p.edge_side.insert(terminal_key(g,v,w));join_edge(g,v,w);
        }
        for(int h=0;h<g.n;++h) {
            Mask neighbors=g.a[h];
            for(Mask part=(neighbors-1)&neighbors;part;part=(part-1)&neighbors) {
                if(part>(neighbors^part)) continue;
                State t=g;t.n=g.n+1;
                for(Mask vs=part;vs;vs &= vs-1) {
                    int v=first(vs);cut(t,h,v);join_edge(t,g.n,v);
                }
                p.split_side.insert(terminal_key(t,h,g.n));
            }
        }
    }
    return p;
}
State glue(const State& left,const State& right,bool swap) {
    State g=left;g.n=left.n+right.n-2;
    auto id=[&](int v){return v<2?(swap?1-v:v):left.n+v-2;};
    for(auto [v,w]:pairs(right,true)) join_edge(g,id(v),id(w));
    return g;
}
int main(int argc,char** argv) {
    if(argc!=3) throw std::runtime_error("supply output directory and largest order");
    std::string directory=argv[1];int max_n=std::stoi(argv[2]);
    if(max_n<6 || max_n>26 || (max_n-6)%5) throw std::runtime_error("unsupported order");
    std::vector<std::set<std::string>> roots(max_n+1);
    std::vector<Pieces> pieces(max_n+1);
    State base;base.n=6;
    for(int v=1;v<6;++v) for(int w=0;w<v;++w) join_edge(base,v,w);
    roots[6].insert(key(base));
    for(int n=6;n<=max_n;n+=5) {
        if(n>6) for(int l=6;l<n;l+=5) {
            int r=n-l+1;
            for(const auto& a:pieces[l].edge_side) for(const auto& b:pieces[r].split_side) {
                auto x=from_record(a),y=from_record(b);
                for(bool swap:{false,true}) roots[n].insert(key(glue(x,y,swap)));
            }
        }
        std::ofstream out(directory+"/ore-"+std::to_string(n)+".g6");
        for(const auto& s:roots[n]) {
            auto g=from_record(s);
            if(SmallColoring(g.a,g.n).find()) throw std::runtime_error("colorable Ore root");
            out<<s<<'\n';
        }
        out.close();if(!out) throw std::runtime_error("could not write roots");
        std::cerr<<"order="<<n<<" roots="<<roots[n].size()<<std::endl;
        if(n<max_n) pieces[n]=terminals(roots[n]);
    }
}
