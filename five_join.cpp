// Join two graph pieces on five labeled terminals without forgetting any of them.
#define FIVE_STARS_LIBRARY
#include "five_stars.cpp"

std::array<Family,1024> upper,lower;
void join_setup() {
    for(int f=0;f<1024;++f) for(int g=f;;g=(g-1)&f) {
        upper[g].add(f);lower[f].add(g);if(!g) break;
    }
}
void include(Family& target,const Family& source) {
    for(int i=0;i<16;++i) target.words[i]|=source.words[i];
}
std::vector<int> minimal_masks(const Family& family) {
    std::vector<int> result;
    for(int f=0;f<1024;++f) if(family.has(f)) {
        bool minimal=true;
        for(int m=f;m && minimal;m &= m-1) minimal=!family.has(f^(m&-m));
        if(minimal) result.push_back(f);
    }
    return result;
}
struct JoinArm : Arm {
    std::vector<int> needed,with_apex;
    explicit JoinArm(const Profile& q) : Arm(q),needed(minimal_masks(q.danger)),with_apex(minimal_masks(q.apex)) {}
};
void complete_with(Family& out,const std::vector<int>& needs,const std::vector<int>& routes) {
    for(int d:needs) for(int f:routes) include(out,upper[d&~f]);
}
void combine_routes(Family& out,const std::vector<int>& a,const std::vector<int>& b) {
    for(int f:a) for(int g:b) include(out,lower[f|g]);
}
Profile joined(const JoinArm& a,const JoinArm& b) {
    Profile p;p.color=a.p->color&b.p->color;
    combine_routes(p.route,a.routes,b.routes);
    combine_routes(p.fan,a.fans,b.routes);
    combine_routes(p.fan,a.routes,b.fans);
    complete_with(p.danger,a.needed,b.routes);complete_with(p.danger,b.needed,a.routes);
    complete_with(p.danger,a.with_apex,b.fans);complete_with(p.danger,b.with_apex,a.fans);
    // If the extra hub is internal it can supply any one boundary edge.
    // As a branch it either faces a strict branch on one side, or the other
    // five branches are precisely the terminals.
    p.apex=p.danger;
    for(int d:minimal_masks(p.danger)) for(int m=d;m;m &= m-1) include(p.apex,upper[d^(m&-m)]);
    complete_with(p.apex,a.with_apex,b.routes);complete_with(p.apex,b.with_apex,a.routes);
    for(int f:a.routes) for(int g:b.routes) include(p.apex,upper[1023^(f|g)]);
    return p;
}
class Lookup {
    const OrientedBank& library;
    std::unordered_map<U,std::vector<int>> candidates;
public:
    explicit Lookup(const OrientedBank& bank):library(bank) {}
    bool represents(const Profile& p) {
        auto [it,fresh]=candidates.try_emplace(p.color);
        if(fresh) {
            for(size_t i=0;i<library.states.size();++i)
                if(!(library.states[i].color&~p.color)) it->second.push_back(i);
            std::sort(it->second.begin(),it->second.end(),[&](int a,int b){
                return library.entries[a].total<library.entries[b].total;
            });
        }
        Entry candidate(p);
        for(int i:it->second) {
            const auto& test=library.entries[i];
            if(test.total>candidate.total) break;
            if(test.dominates(candidate)) return true;
        }
        return false;
    }
};
#ifndef FIVE_JOIN_LIBRARY
int main(int argc,char** argv) {
    if(argc!=3) throw std::runtime_error("supply path library and binary list of residual pairs");
    setup();join_setup();std::ifstream input(argv[1]);Profile p;OrientedBank bank;
    while(read_profile(input,p)) bank.add(p);
    std::vector<JoinArm> arms,anchors;
    for(const auto& a:bank.states) arms.emplace_back(a);
    for(const auto& a:bank.canonical_states) anchors.emplace_back(a);
    std::ifstream work(argv[2],std::ios::binary);
    if(!input.eof() || !work) throw std::runtime_error("missing search input");
    Lookup known(bank);uint32_t pair[2];long long seen=0,residual=0,checks=0;
    std::unordered_set<Profile,Hash> fresh;
    while(work.read(reinterpret_cast<char*>(pair),sizeof pair)) {
        const auto& a=anchors.at(pair[0]);const auto& b=arms.at(pair[1]);auto q=joined(a,b);
        if(seen<10 || seen%12000==0) {
            auto cap=capped(*b.p);
            for(int index=0;index<32;++index) {
                int f=(index*233+seen*37)&1023;
                if(q.danger.has(f)!=glue_contains(*a.p,add_edges(*b.p,f)) ||
                   q.apex.has(f)!=glue_contains(*a.p,add_edges(cap,f)))
                    throw std::runtime_error("independent filling test disagrees");
                ++checks;
            }
        }
        ++seen;
        if(q.danger.has(0) || !q.color) throw std::runtime_error("invalid residual pair");
        auto canonical_q=canonical(q);
        if(!known.represents(canonical_q)) {
            ++residual;
            if(fresh.insert(canonical_q).second) write_profile(canonical_q,std::cout);
        }
        if(seen%50000==0) std::cerr<<"pairs="<<seen<<" unmatched="<<residual<<" distinct="<<fresh.size()<<'\n';
    }
    std::cerr<<"complete pairs="<<seen<<" unmatched="<<residual<<" distinct="<<fresh.size()
             <<" filling cross-checks="<<checks<<'\n';
    return 0;
}
#endif
