// Extend a collection of realizable five-terminal pieces along a path.
// Compare every new terminal profile with all orientations of the input.
#define FIVE_PIECES_LIBRARY
#include "five_pieces.cpp"

class ColorBuckets {
    const OrientedBank& bank;
    std::array<std::vector<U>,52> includes;
    std::vector<int> order;
public:
    explicit ColorBuckets(const OrientedBank& input) : bank(input),order(input.states.size()) {
        std::iota(order.begin(),order.end(),0);
        std::stable_sort(order.begin(),order.end(),[&](int i,int j){
            return bank.entries[i].total<bank.entries[j].total;
        });
        for(auto& bucket:includes) bucket.resize((order.size()+63)/64);
        for(size_t j=0;j<order.size();++j) for(U c=bank.states[order[j]].color;c;c &= c-1)
            includes[low(c)][j/64]|=one(j%64);
    }
    bool covered(const Profile& p) const {
        Entry candidate(p);
        for(size_t j=0;j<order.size();j+=64) {
            if(bank.entries[order[j]].total>candidate.total) break;
            U allowed=~U(0);
            for(U c=proper[0]&~p.color;c&&allowed;c &= c-1) allowed&=~includes[low(c)][j/64];
            for(;allowed;allowed &= allowed-1) {
                size_t k=j+low(allowed);
                if(k>=order.size() || bank.entries[order[k]].total>candidate.total) return false;
                if(bank.entries[order[k]].dominates(candidate)) return true;
            }
        }
        return false;
    }
};

int main(int argc,char** argv) {
    if(argc!=3) throw std::runtime_error("supply input profiles and a new-state limit");
    std::ifstream input(argv[1]);if(!input) throw std::runtime_error("no input profiles");
    size_t limit=std::stoull(argv[2]);setup();
    OrientedBank bank;Profile p;while(read_profile(input,p)) bank.add(p);
    ColorBuckets fixed(bank);
    std::unordered_set<Profile,Hash> considered;
    std::deque<Profile> queue;std::deque<Profile> accepted;
    std::unordered_map<U,std::vector<Entry>> by_color;
    for(const Profile& seed:bank.canonical_states) {queue.push_back(seed);considered.insert(seed);}
    size_t n=0,actions=0;
    auto observe=[&](Profile next) {
        ++actions;if(next.danger.has(0)) return;
        if(!next.color) {std::cerr<<"counterexample after predecessor "<<n<<" action "<<actions<<'\n';write_profile(next,std::cout);std::exit(3);}
        if(base_suffices(next)) return;
        auto key=canonical(next);
        if(!considered.insert(key).second || fixed.covered(key)) return;
        Entry candidate(key);auto& entries=by_color[key.color];
        for(const Entry& earlier:entries) if(earlier.dominates(candidate)) return;
        accepted.push_back(key);candidate.state=&accepted.back();
        entries.erase(std::remove_if(entries.begin(),entries.end(),[&](const Entry& e){return candidate.dominates(e);}),entries.end());
        entries.push_back(candidate);queue.push_back(key);write_profile(key,std::cout);
        if(accepted.size()>=limit) {std::cerr<<"stopped at new-state limit "<<limit<<'\n';std::exit(1);}
    };
    while(!queue.empty()) {
        auto a=queue.front();queue.pop_front();++n;
        for(int e=0;e<10;++e){auto b=add_edges(a,1<<e);b.color=a.color&proper[1<<e];observe(b);}
        observe(capped(a));
        for(int i=0;i<5;++i){auto b=permute(a,group[swap_to_last[i]]);observe(slide(b,false));observe(slide(b,true));}
        if(n%1000==0) std::cerr<<"processed="<<n<<" pending="<<queue.size()<<" new="<<accepted.size()<<'\n';
    }
    std::cerr<<"exhausted "<<n<<" pieces, "<<actions<<" transitions, "<<accepted.size()<<" new profiles\n";
    return 0;
}
