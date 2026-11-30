// Test three path-decomposition arms glued on the same five terminals.
#define FIVE_PIECES_LIBRARY
#include "five_pieces.cpp"
#include <map>

std::vector<int> maximal_masks(const Family& f) {
    std::vector<int> out;
    for(int i=0;i<1024;++i) if(f.has(i)) {
        bool maximal=true;
        for(int m=1023^i;m && maximal;m &= m-1) maximal=!f.has(i|(m&-m));
        if(maximal) out.push_back(i);
    }
    return out;
}
struct Arm {
    const Profile* p;
    std::vector<int> routes,fans;
    explicit Arm(const Profile& state):p(&state),routes(maximal_masks(state.route)),fans(maximal_masks(state.fan)) {}
};
bool supplies(const Family& target,const std::vector<int>& a,const std::vector<int>& b) {
    for(int x:a) for(int y:b) if(target.has(x|y)) return true;
    return false;
}
bool hosts(const Arm& a,const Arm& b,const Arm& c) {
    return supplies(a.p->danger,b.routes,c.routes) || supplies(a.p->apex,b.fans,c.routes) ||
           supplies(a.p->apex,c.fans,b.routes);
}
#ifndef FIVE_STARS_LIBRARY
int main(int argc,char** argv) {
    if(argc!=2) throw std::runtime_error("supply the reduced canonical library");
    setup();std::ifstream in(argv[1]);if(!in) throw std::runtime_error("missing path library");
    OrientedBank library;Profile p;
    while(read_profile(in,p)) library.add(p);
    std::vector<Arm> arms;for(const auto& b:library.states) arms.emplace_back(b);
    uint64_t choices=0,pairwise_free=0;
    for(size_t anchor=0;anchor<library.canonical_states.size();++anchor) {
        Arm a(library.canonical_states[anchor]);std::map<U,std::vector<int>> groups;
        for(size_t j=0;j<arms.size();++j) {
            auto& b=*arms[j].p;U common=a.p->color&b.color;
            if(common && common!=a.p->color && common!=b.color && !glue_contains(*a.p,b)) groups[common].push_back(j);
        }
        for(auto i=groups.begin();i!=groups.end();++i) for(auto j=groups.begin();j!=i;++j) {
            if(i->first&j->first) continue;
            for(int bi:i->second) for(int ci:j->second) {
                ++choices;const auto& b=arms[bi];const auto& c=arms[ci];
                if(glue_contains(*b.p,*c.p)) continue;
                ++pairwise_free;
                if(!hosts(a,b,c) && !hosts(b,a,c) && !hosts(c,a,b)) {
                    std::cerr<<"three-arm candidate\n";
                    for(const auto* q:{a.p,b.p,c.p}) write_profile(*q,std::cout);
                    return 3;
                }
            }
        }
        if((anchor+1)%100==0) std::cerr<<"anchors="<<anchor+1<<" triple tests="<<choices<<" pairwise free="<<pairwise_free<<'\n';
    }
    std::cerr<<"exhausted triple tests="<<choices<<" pairwise free="<<pairwise_free<<" candidates=0\n";
    return 0;
}
#endif
