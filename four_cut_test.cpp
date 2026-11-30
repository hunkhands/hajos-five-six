// Necessary conditions on the two sides of a four-cut in a smallest
// counterexample. A satisfying assignment is an abstract pair of profiles.
#define main assembly_driver
#include "assemble_boundary.cpp"
#undef main
#include "cadical.hpp"
#include <numeric>

struct Bounds {
    std::array<int,15> color;
    std::array<int,64> route,danger;
    std::array<std::array<int,5>,4> degree{};
};
struct Tests {
    CaDiCaL::Solver sat;
    int variables=0,edges;
    Bounds side[2];
    explicit Tests(int edges):edges(edges) {
        for(auto& b:side) {
            for(int& v:b.color) v=++variables;
            for(int& v:b.route) v=++variables;
            for(int& v:b.danger) v=++variables;
            for(auto& thresholds:b.degree) for(int i=1;i<=4;++i) thresholds[i]=++variables;
        }
    }
    void clause(std::vector<int> vs) {
        std::sort(vs.begin(),vs.end());
        vs.erase(std::unique(vs.begin(),vs.end()),vs.end());
        for(int v:vs) sat.add(v);
        sat.add(0);
    }
    static int index(P p) {
        std::array<int,5> renaming{-1,-1,-1,-1,-1};int next=0;
        for(auto& c:p) {if(renaming[c]<0) renaming[c]=next++;c=renaming[c];}
        return std::find(patterns.begin(),patterns.end(),p)-patterns.begin();
    }
    void list_extensions(Bounds& b) {
        // For one realized boundary coloring, keep its actual interior
        // coloring fixed. Every proper choice from the four remaining
        // terminal lists must also be realized by this same side.
        for(int c=0;c<15;++c) if(valid[edges]&(1<<c)) {
            std::array<std::array<int,5>,4> available{};
            for(int v=0;v<4;++v) {
                for(int& var:available[v]) var=++variables;
                clause({available[v][patterns[c][v]]});
                int others=31^(1<<patterns[c][v]);
                for(int f=others;f;f=(f-1)&others) {
                    std::vector<int> q{b.degree[v][pop(f)]};
                    for(int m=f;m;m &= m-1) q.push_back(available[v][low(m)]);
                    clause(q);
                }
            }
            for(int word=0;word<625;++word) {
                int base=word;P p;std::vector<int> q{-b.color[c]};
                for(int v=0;v<4;++v) {p[v]=base%5;base/=5;q.push_back(-available[v][p[v]]);}
                int result=index(p);
                if(valid[edges]&(1<<result)) {q.push_back(b.color[result]);clause(q);}
            }
        }
    }
    void structural() {
        std::array<int,4> stars{};
        for(int i=0;i<6;++i) for(int v:pairs[i]) stars[v]|=1<<i;
        for(auto& b:side) {
            std::vector<int> any;
            for(int c=0;c<15;++c) {
                if(valid[edges]&(1<<c)) any.push_back(b.color[c]);
                else clause({-b.color[c]});
            }
            clause(any);clause({-b.danger[0]});
            for(int f=0;f<64;++f) {
                for(int m=f;m;m &= m-1) {
                    int smaller=f^(m&-m);
                    clause({-b.route[f],b.route[smaller]});
                    clause({-b.danger[smaller],b.danger[f]});
                }
                clause({-b.route[f&~edges],b.route[f]});
                clause({-b.danger[f|edges],b.danger[f]});
                int extra=f&~edges;
                if(std::all_of(stars.begin(),stars.end(),[&](int s){return pop(s&extra)<=1;}))
                    clause({b.route[f]});
                for(int v=0;v<4;++v) if(extra && !(extra&~stars[v]))
                    clause({-b.degree[v][pop(extra)],b.route[f]});
            }
            std::vector<int> doubled;
            for(int v=0;v<4;++v) {
                auto& degree=b.degree[v];clause({degree[1]});doubled.push_back(degree[2]);
                for(int j=2;j<=4;++j) clause({-degree[j],degree[j-1]});
            }
            clause(doubled);list_extensions(b);
        }
        for(int c=0;c<15;++c) clause({-side[0].color[c],-side[1].color[c]});
        for(int f=0;f<64;++f) for(int i=0;i<2;++i) clause({-side[i].route[f],-side[1-i].danger[f]});
        for(int v=0;v<4;++v) {
            int needed=5-pop(stars[v]&edges);
            for(int t=1;t<needed;++t) if(t<=4 && needed+1-t<=4)
                clause({side[0].degree[v][t],side[1].degree[v][needed+1-t]});
        }
    }
    void gadget(unsigned c,U r,U d) {
        for(const auto& b:side) {
            std::vector<int> q;
            for(U m=c;m;m &= m-1) q.push_back(b.color[low(m)]);
            for(U m=r;m;m &= m-1) {
                int f=low(m);bool maximal=true;
                for(int a=63^f;a;a &= a-1) if(r&unit(f|(a&-a))) maximal=false;
                if(maximal) q.push_back(b.danger[f]);
            }
            for(U m=d;m;m &= m-1) {
                int f=low(m);bool minimal=true;
                for(int a=f;a;a &= a-1) if(d&unit(f^(a&-a))) minimal=false;
                if(minimal) q.push_back(b.route[f]);
            }
            clause(q);
        }
    }
    bool witness() {
        if(sat.solve()!=10) return false;
        for(auto& b:side) {
            unsigned c=0;U r=0,d=0;
            for(int i=0;i<15;++i) if(sat.val(b.color[i])>0) c|=1<<i;
            for(int i=0;i<64;++i) {
                if(sat.val(b.route[i])>0) r|=unit(i);
                if(sat.val(b.danger[i])>0) d|=unit(i);
            }
            std::cout<<" ["<<c<<' '<<r<<' '<<d<<" degrees";
            for(auto& v:b.degree) {int k=0;for(int i=1;i<=4;++i) if(sat.val(v[i])>0) k=i;std::cout<<' '<<k;}
            std::cout<<']';
        }
        return true;
    }
};
int main(int argc,char** argv) {
    if(argc<3) throw std::runtime_error("supply order limit and branch gadget file, optionally sampled profile files");
    setup();int order_limit=std::stoi(argv[1]);
    using Key=std::tuple<unsigned,U,U>;std::set<Key> all;
    std::ifstream branch(argv[2]);unsigned c;U r,d;int n;
    while(branch>>c>>r>>d>>n) if(n<=order_limit) all.emplace(c,r,d);
    if(!branch.eof() || all.empty()) throw std::runtime_error("missing branch gadget catalogue");
    if(argc>3) for(const auto& p:read_pieces(argc-2,argv+2))
        if(p.graph[0]-63<=order_limit) all.emplace(p.color,p.route,p.danger);
    std::cerr<<"labeled gadgets="<<all.size()<<" maximum order="<<order_limit<<'\n';
    for(int e=0;e<64;++e) {
        if(std::any_of(motions.begin(),motions.end(),[&](const auto& m){return m.fill[e]<e;})) continue;
        Tests model(e);model.structural();
        for(auto [c,r,d]:all) model.gadget(c,r,d);
        std::cout<<"edges="<<e;
        bool sat=model.witness();std::cout<<(sat?" abstract pair":" excluded")<<std::endl;
    }
    return 0;
}
