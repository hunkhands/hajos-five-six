// In a counterexample with the fewest path arms, two arms cannot be
// replaced by a single path arm with stronger color constraints and fewer
// routings. Search cliques of the surviving labeled arm pairs.
#define FIVE_JOIN_LIBRARY
#include "five_join.cpp"

class BouquetSearch {
    OrientedBank bank;
    std::vector<Arm> arms;
    std::vector<std::array<int,120>> orbit;
    std::vector<int> source,action,inv;
    std::array<std::array<int,120>,120> multiply{};
    std::vector<std::vector<U>> permitted;
    std::vector<std::vector<int>> options;
    std::vector<int> chosen;
    unsigned long long nodes=0,triples=0,complete=0;

    bool allowed(int a,int b) const {
        int shift=multiply[inv[action[a]]][action[b]];
        int id=orbit[source[b]][shift];
        return (permitted[source[a]][id/64]>>(id%64))&1;
    }
    bool triple_model(int a,int b,int c) const {
        const auto& x=arms[a];const auto& y=arms[b];const auto& z=arms[c];
        return hosts(x,y,z)||hosts(y,x,z)||hosts(z,x,y);
    }
    bool has_model() const {
        Profile p=*arms[chosen.front()].p;
        for(size_t i=1;i<chosen.size();++i) {
            const auto& b=*arms[chosen[i]].p;
            if(glue_contains(p,b)) return true;
            p=joined(JoinArm(p),JoinArm(b));
        }
        return false;
    }
    bool search(U colors,const std::vector<int>& pool) {
        ++nodes;
        if(!colors) {
            ++complete;
            if(has_model()) return false;
            std::cerr<<"counterexample profile assembly with "<<chosen.size()<<" arms\n";
            for(int id:chosen) write_profile(*arms[id].p,std::cout);
            return true;
        }
        if(pool.empty()) return false;
        std::array<int,52> hits{};
        int pattern=low(colors);
        for(int j:pool) for(U s=colors&~arms[j].p->color;s;s&=s-1) ++hits[low(s)];
        for(U s=colors;s;s&=s-1) if(hits[low(s)]<hits[pattern]) pattern=low(s);
        if(!hits[pattern]) return false;
        U test=one(pattern);
        for(size_t i=0;i<pool.size();++i) {
            int v=pool[i];
            if(arms[v].p->color&test) continue;
            bool model=false;
            for(size_t a=0;a<chosen.size()&&!model;++a) for(size_t b=0;b<a&&!model;++b) {
                ++triples;model=triple_model(v,chosen[a],chosen[b]);
            }
            if(model) continue;
            U remain=colors&arms[v].p->color;
            std::vector<int> next;
            if(remain) for(size_t j=0;j<pool.size();++j) {
                int w=pool[j];
                if((j<=i && !(arms[w].p->color&test)) || !(remain&~arms[w].p->color)) continue;
                if(allowed(v,w)) next.push_back(w);
            }
            chosen.push_back(v);
            if(search(remain,next)) return true;
            chosen.pop_back();
        }
        return false;
    }
public:
    BouquetSearch(const char* path,const char* list) {
        std::ifstream input(path);Profile p;
        while(read_profile(input,p)) bank.add(p);
        if(!input.eof()||bank.states.empty()) throw std::runtime_error("missing path library");
        for(const auto& q:bank.states) arms.emplace_back(q);
        std::map<std::array<int,10>,int> keys;
        for(int g=0;g<120;++g) {
            std::array<int,10> key;
            for(int i=0;i<10;++i) key[i]=group[g].sets[1<<i];
            keys.emplace(key,g);
        }
        inv.resize(120);
        for(int g=0;g<120;++g) for(int h=0;h<120;++h) {
            std::array<int,10> key;
            for(int i=0;i<10;++i) key[i]=group[g].sets[group[h].sets[1<<i]];
            multiply[g][h]=keys.at(key);if(!multiply[g][h]) inv[g]=h;
        }
        size_t next=0;
        for(size_t i=0;i<bank.canonical_states.size();++i) {
            std::unordered_map<Profile,int,Hash> labeled;std::array<int,120> ids;
            for(int g=0;g<120;++g) {
                auto q=permute(bank.canonical_states[i],group[g]);
                auto [it,new_label]=labeled.emplace(q,next);
                if(new_label) {
                    if(!(bank.states.at(next)==q)) throw std::runtime_error("library order changed");
                    source.push_back(i);action.push_back(g);++next;
                }
                ids[g]=it->second;
            }
            orbit.push_back(ids);
        }
        permitted.assign(orbit.size(),std::vector<U>((arms.size()+63)/64));
        options.resize(orbit.size());
        std::ifstream pairs(list,std::ios::binary);uint32_t row[2];
        while(pairs.read(reinterpret_cast<char*>(row),sizeof row)) {
            unsigned i=row[0],j=row[1];permitted.at(i).at(j/64)|=one(j%64);
            int a=pop(bank.canonical_states[i].color),b=pop(arms.at(j).p->color);
            if(a<b || (a==b && i<=unsigned(source[j]))) options[i].push_back(j);
        }
        if(!pairs.eof()) throw std::runtime_error("missing pair list");
    }
    bool run() {
        for(size_t i=0;i<orbit.size();++i) {
            chosen={orbit[i][0]};
            if(search(arms[chosen[0]].p->color,options[i])) return true;
            if(i<5 || (i+1)%50==0) std::cerr<<"anchors="<<i+1<<" nodes="<<nodes<<" triples="<<triples<<" covers="<<complete<<'\n';
        }
        std::cerr<<"exhausted anchors="<<orbit.size()<<" nodes="<<nodes<<" triples="<<triples<<" covers="<<complete<<'\n';return false;
    }
};
int main(int argc,char** argv) {
    if(argc!=3) throw std::runtime_error("supply reduced path profiles and surviving pairs");
    setup();join_setup();
    return BouquetSearch(argv[1],argv[2]).run()?3:0;
}
