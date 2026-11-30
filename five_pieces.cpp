// Reduce a collection of five-terminal profiles under relabeling and
// inclusion, and test every gluing of two members of the collection.
#define main five_path_driver
#include "five_frontier.cpp"
#undef main
#include <fstream>

struct Ranked {
    Profile state;
    int weight;
    explicit Ranked(const Profile& p):state(p),weight(Entry(p).total+pop(p.color)) {}
};
struct OrientedBank {
    std::deque<Profile> states;
    std::vector<Entry> entries;
    std::vector<Profile> canonical_states;
    bool covered(const Profile& p) const {
        Entry candidate(p);
        for(const auto& e:entries)
            if(!(e.state->color&~p.color) && e.total<=candidate.total && e.dominates(candidate)) return true;
        return false;
    }
    void add(const Profile& p) {
        canonical_states.push_back(p);
        std::unordered_set<Profile,Hash> orbit;
        for(const auto& m:group) {
            auto q=permute(p,m);
            if(orbit.insert(q).second) {
                states.push_back(std::move(q));entries.emplace_back(states.back());
            }
        }
    }
};
#ifndef FIVE_PIECES_LIBRARY
int main(int argc,char** argv) {
    if(argc<2 || argc>3) throw std::runtime_error("supply profile file and optional output library");
    setup();std::ifstream in(argv[1]);if(!in) throw std::runtime_error("profile file unavailable");
    std::vector<Ranked> records;Profile p;
    while(read_profile(in,p)) records.emplace_back(p);
    std::sort(records.begin(),records.end(),[](const Ranked& a,const Ranked& b){return a.weight<b.weight;});
    OrientedBank bank;
    for(const auto& x:records) if(!bank.covered(x.state)) bank.add(x.state);
    std::cerr<<"inputs="<<records.size()<<" undominated="<<bank.canonical_states.size()<<" labeled="<<bank.states.size()<<'\n';
    if(argc==3) {std::ofstream out(argv[2]);for(const auto& x:bank.canonical_states) write_profile(x,out);}
    uint64_t total=0,disjoint=0,incomparable=0,unfinished=0;
    for(const auto& a:bank.canonical_states) for(const auto& b:bank.states) {
        ++total;
        if(!(a.color&b.color)) {
            ++disjoint;
            if(!glue_contains(a,b)) {std::cerr<<"candidate pair\n";write_profile(a,std::cout);write_profile(b,std::cout);return 3;}
        } else if((a.color&~b.color) && (b.color&~a.color)) {
            ++incomparable;
            if(!glue_contains(a,b)) ++unfinished;
        }
    }
    std::cerr<<"pairs="<<total<<" pairs without common coloring="<<disjoint<<" candidates=0 incomparable="<<incomparable
             <<" incomparable and subdivision-free="<<unfinished<<'\n';return 0;
}
#endif
