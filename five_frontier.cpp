// Five active boundary vertices. A K6 model crossing their separator has
// exactly one branch on at least one side: p*q <= p+q-1 for the two numbers
// of strict-side branches. That side supplies a five-fan and disjoint links.
#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using U=uint64_t;
int low(U x){return __builtin_ctzll(x);}
int pop(U x){return __builtin_popcountll(x);}
U one(int i){return U(1)<<i;}
using Tiny=std::array<int,8>;
void link(Tiny& g,int u,int v){g[u]|=1<<v;g[v]|=1<<u;}
int pairno(int u,int v){if(u>v)std::swap(u,v);return v*(v-1)/2+u;}
std::array<std::pair<int,int>,10> pairs;

struct Family {
    std::array<U,16> words{};
    bool has(int i) const {return (words[i>>6]>>(i&63))&1;}
    void add(int i){words[i>>6]|=one(i&63);}
    bool meets(const Family& b) const {
        for(int i=0;i<16;++i) if(words[i]&b.words[i])return true;
        return false;
    }
    bool operator==(const Family& b)const{return words==b.words;}
};
struct Profile {
    U color=0;Family route,fan,danger,apex;
    bool operator==(const Profile& b)const{
        return color==b.color && route==b.route && fan==b.fan && danger==b.danger && apex==b.apex;
    }
};
struct Hash {
    size_t operator()(const Profile& p)const {
        U h=p.color;
        for(const auto* x:{&p.route,&p.fan,&p.danger,&p.apex})
            for(U w:x->words) h=(h^(w+(h>>27)))*0x9e3779b185ebca87ull;
        return h;
    }
};
bool glue_contains(const Profile& a,const Profile& b){
    return a.danger.meets(b.route) || a.apex.meets(b.fan) ||
           b.danger.meets(a.route) || b.apex.meets(a.fan);
}
void interiors(const Tiny& g,int v,int target,int free,int used,std::vector<int>& out){
    if(g[v]&(1<<target)){out.push_back(used);return;}
    for(int m=free&g[v];m;m &= m-1){int w=low(m);interiors(g,w,target,free&~g[v],used|(1<<w),out);}
}
bool pack(const std::vector<std::vector<int>>& options,int i,int free){
    if(i==int(options.size()))return true;
    for(int m:options[i])if(!(m&~free)&&pack(options,i+1,free^m))return true;
    return false;
}
bool fixed_pattern(const Tiny& g,int n,const Tiny& wanted,int terminals){
    int free=((1<<n)-1)^terminals;
    std::vector<std::vector<int>> options;
    for(int v=0;v<n;++v)for(int m=wanted[v]&((1<<v)-1)&~g[v];m;m &= m-1){
        if(int(options.size())>=pop(free))return false;
        options.emplace_back();interiors(g,v,low(m),free,0,options.back());
        if(options.back().empty())return false;
    }
    return pack(options,0,free);
}
bool six(const Tiny& g,int n) {
    for(int roots=0;roots<(1<<n);++roots)if(pop(roots)==6){
        Tiny want{};bool possible=true;
        for(int s=roots;s;s &= s-1){int v=low(s);want[v]=roots^(1<<v);if(pop(g[v])<5)possible=false;}
        if(possible&&fixed_pattern(g,n,want,roots))return true;
    }
    return false;
}
Tiny add_fill(Tiny g,int f){
    for(;f;f &= f-1){auto [u,v]=pairs[low(f)];link(g,u,v);}return g;
}
// Local terminal graph can have up to two additional vertices.
Profile small(const Tiny& g,int n){
    Profile p;
    for(int f=0;f<1024;++f){
        auto want=add_fill({},f);
        if(fixed_pattern(g,n,want,31))p.route.add(f);
        for(int x=5;x<n;++x){
            auto star=want;for(int v=0;v<5;++v)link(star,v,x);
            if(fixed_pattern(g,n,star,31|(1<<x))){p.fan.add(f);break;}
        }
        auto filled=add_fill(g,f);
        if(six(filled,n))p.danger.add(f);
        for(int v=0;v<5;++v)link(filled,v,n);
        if(six(filled,n+1))p.apex.add(f);
    }
    return p;
}
Profile add_edges(const Profile& p,int edges){
    Profile b;
    for(int f=0;f<1024;++f){
        if(p.route.has(f&~edges))b.route.add(f);
        if(p.fan.has(f&~edges))b.fan.add(f);
        if(p.danger.has(f|edges))b.danger.add(f);
        if(p.apex.has(f|edges))b.apex.add(f);
    }
    return b;
}
std::array<std::array<Profile,64>,32> slide_side;
std::array<Profile,1024> cap_side;
std::array<U,1024> proper{};
using Colors=std::array<int,5>;
std::vector<Colors> partitions;
int index_of(const Colors& colors){
    Colors out{},names{-1,-1,-1,-1,-1};int next=0;
    for(int v=0;v<5;++v){int c=colors[v];if(names[c]<0)names[c]=next++;out[v]=names[c];}
    return std::find(partitions.begin(),partitions.end(),out)-partitions.begin();
}
void generate(Colors c,int i,int used){
    if(i==5){partitions.push_back(c);return;}
    for(int j=0;j<=used;++j){c[i]=j;generate(c,i+1,std::max(used,j+1));}
}
std::array<std::array<U,52>,2> slide_colors{};
struct Motion {std::array<int,52> colors{};std::array<int,1024> sets{};};
std::vector<Motion> group;
std::array<int,5> swap_to_last{};
void setup(){
    for(int v=1;v<5;++v)for(int u=0;u<v;++u)pairs[pairno(u,v)]={u,v};
    generate({},0,0);if(partitions.size()!=52)throw std::runtime_error("partition count");
    for(size_t j=0;j<52;++j){
        const auto& c=partitions[j];int equal=0;
        for(int i=0;i<10;++i)if(c[pairs[i].first]==c[pairs[i].second])equal|=1<<i;
        for(int f=0;f<1024;++f)if(!(f&equal))proper[f]|=one(j);
        for(int x=0;x<5;++x){auto b=c;b[4]=x;int k=index_of(b);
            slide_colors[0][j]|=one(k);if(x!=c[4])slide_colors[1][j]|=one(k);}
    }
    Colors perm{0,1,2,3,4},identity=perm;
    do{
        Motion m;
        for(int j=0;j<52;++j){Colors p{};for(int v=0;v<5;++v)p[v]=partitions[j][perm[v]];m.colors[j]=index_of(p);}
        for(int f=0;f<1024;++f)for(int j=0;j<10;++j){auto [u,v]=pairs[j];if(f&(1<<pairno(perm[u],perm[v])))m.sets[f]|=1<<j;}
        for(int a=0;a<5;++a){auto sw=identity;std::swap(sw[a],sw[4]);if(sw==perm)swap_to_last[a]=group.size();}
        group.push_back(m);
    }while(std::next_permutation(perm.begin(),perm.end()));
    for(int nhood=0;nhood<32;++nhood){
        Tiny g{};for(int v=0;v<5;++v)if(nhood&(1<<v))link(g,5,v);
        for(int v=0;v<4;++v)link(g,6,v);link(g,5,6);
        auto p=small(g,7);for(int f=0;f<64;++f)slide_side[nhood][f]=add_edges(p,f);
    }
    Tiny caps{};for(int i=0;i<5;++i){link(caps,i,5);link(caps,i,6);}
    auto p=small(caps,7);for(int f=0;f<1024;++f)cap_side[f]=add_edges(p,f);
}
U perm_color(U colors,const Motion& m){
    U out=0;for(;colors;colors &= colors-1)out|=one(m.colors[low(colors)]);return out;
}
Family perm_family(const Family& a,const Motion& m){
    Family b;
    for(int i=0;i<16;++i)for(U w=a.words[i];w;w &= w-1)b.add(m.sets[64*i+low(w)]);
    return b;
}
Profile permute(const Profile& a,const Motion& m){
    return {perm_color(a.color,m),perm_family(a.route,m),perm_family(a.fan,m),perm_family(a.danger,m),perm_family(a.apex,m)};
}
Profile canonical(const Profile& a){
    U best_color=a.color;std::vector<int> choices;
    for(int i=0;i<120;++i){U c=perm_color(a.color,group[i]);
        if(c<best_color){choices.clear();best_color=c;}
        if(c==best_color)choices.push_back(i);
    }
    Profile best;bool first=true;
    for(int i:choices){
        const auto& m=group[i];auto r=perm_family(a.route,m);
        if(!first && best.route.words<r.words)continue;
        auto fan=perm_family(a.fan,m);
        if(!first && r==best.route && best.fan.words<fan.words)continue;
        auto d=perm_family(a.danger,m);
        if(!first && r==best.route && fan==best.fan && best.danger.words<d.words)continue;
        auto ap=perm_family(a.apex,m);
        if(!first && r==best.route && fan==best.fan && d==best.danger && best.apex.words<=ap.words)continue;
        best={best_color,r,fan,d,ap};first=false;
    }
    return best;
}
bool base_suffices(const Profile& p){
    // F forces a coloring allowed by P. Every completion in the bare
    // boundary graph F expands via the disjoint links that P supplies.
    for(int w=15;w>=0;--w){
        if(p.color&one(51))for(U m=p.route.words[w];m;m &= m-1)
            if(!(proper[64*w+low(m)]&~p.color))return true;
        // The base with a sixth vertex joined to the whole boundary forbids
        // just the rainbow partition in addition to the edges of F.
        for(U m=p.fan.words[w];m;m &= m-1)
            if(!(proper[64*w+low(m)] & ~one(51) & ~p.color))return true;
    }
    return false;
}
bool drop_one(const Family& p,int f){
    if(p.has(f))return true;
    for(int m=f;m;m &= m-1)if(p.has(f^(m&-m)))return true;
    return false;
}
Profile capped(const Profile& a){
    Profile b;b.color=a.color&~one(51);b.danger=a.apex;
    for(int f=0;f<1024;++f){
        if(drop_one(a.route,f))b.route.add(f);
        if(a.route.has(f)||drop_one(a.fan,f))b.fan.add(f);
        if(glue_contains(a,cap_side[f]))b.apex.add(f);
    }
    return b;
}
Profile slide(const Profile& a,bool edge){
    Profile b;
    for(U c=a.color;c;c &= c-1)b.color|=slide_colors[edge][low(c)];
    for(int f=0;f<1024;++f){
        int common=f&63,spokes=f>>6,neighbors=spokes|(edge?16:0);
        if(!spokes){
            bool r=a.route.has(common);
            for(int m=common;m && !r;m &= m-1){
                auto [u,v]=pairs[low(m)];
                r=a.route.has((common^(m&-m))|(1<<(6+u))|(1<<(6+v)));
            }
            if(r)b.route.add(f);
            if(edge && (a.fan.has(common)||a.route.has(common|960)))b.fan.add(f);
        }else if(edge && pop(spokes)==1 && a.route.has(f))b.route.add(f);
        bool d=a.danger.has(common)||(neighbors==31 && a.apex.has(common));
        for(int x=neighbors;x && !d;x &= x-1)for(int y=x&(x-1);y && !d;y &= y-1)
            d=a.danger.has(common|(1<<pairno(low(x),low(y))));
        if(d)b.danger.add(f);
        if(glue_contains(a,slide_side[neighbors][common]))b.apex.add(f);
    }
    return b;
}
struct Entry {
    const Profile* state;
    std::array<int,4> cardinality{};
    int total=0;
    explicit Entry(const Profile& p):state(&p) {
        int i=0;
        for(const auto* f:{&p.route,&p.fan,&p.danger,&p.apex}) {
            for(U w:f->words) cardinality[i]+=pop(w);
            total+=cardinality[i++];
        }
    }
    bool dominates(const Entry& other) const {
        for(int i=0;i<4;++i) if(cardinality[i]>other.cardinality[i]) return false;
        auto subset=[](const Family& a,const Family& b){
            for(int i=0;i<16;++i) if(a.words[i]&~b.words[i]) return false;
            return true;
        };
        const auto& a=*state;const auto& b=*other.state;
        return subset(a.fan,b.fan)&&subset(a.route,b.route)&&subset(a.danger,b.danger)&&subset(a.apex,b.apex);
    }
};
void write_profile(const Profile& p,std::ostream& output) {
    output<<std::hex<<p.color;
    for(const auto* f:{&p.route,&p.fan,&p.danger,&p.apex}) for(U w:f->words) output<<' '<<w;
    output<<'\n';
}
bool read_profile(std::istream& input,Profile& p) {
    if(!(input>>std::hex>>p.color)) return false;
    for(auto* f:{&p.route,&p.fan,&p.danger,&p.apex}) for(U& w:f->words)
        if(!(input>>w)) throw std::runtime_error("incomplete profile");
    return true;
}
int main(int argc,char** argv){
    size_t limit=argc>1?std::stoull(argv[1]):100000;
    size_t budget=argc>2?std::stoull(argv[2]):0;
    setup();std::unordered_set<Profile,Hash> seen;
    std::deque<const Profile*> queue;
    std::unordered_map<U,std::vector<Entry>> representatives;
    uint64_t subsumed=0;
    auto insert=[&](Profile p){
        auto key=canonical(p);
        if(!budget) {
            auto [it,fresh]=seen.insert(key);
            if(fresh) queue.push_back(&*it);
            return;
        }
        if(seen.count(key)) return;
        Entry candidate(key);auto& bank=representatives[key.color];
        for(const auto& old:bank) if(old.dominates(candidate)) {++subsumed;return;}
        auto [it,fresh]=seen.insert(key);
        if(!fresh) return;
        queue.push_back(&*it);candidate.state=&*it;
        bank.erase(std::remove_if(bank.begin(),bank.end(),[&](const Entry& old){return candidate.dominates(old);}),bank.end());
        if(bank.size()<budget) bank.push_back(candidate);
        else {
            auto largest=std::max_element(bank.begin(),bank.end(),[](const Entry& a,const Entry& b){return a.total<b.total;});
            if(candidate.total<largest->total) *largest=candidate;
        }
    };
    Profile empty;empty.color=proper[0];empty.route.add(0);empty.apex.add(1023);
    auto with_hub=capped(empty);
    for(int f=0;f<1024;++f){
        auto p=add_edges(empty,f);p.color=proper[f];insert(p);
        if(f!=1023){
            auto h=add_edges(with_hub,f);h.color=proper[f]&~one(51);insert(h);
        }
    }
    size_t processed=0;uint64_t positive=0,basic=0,actions=0;
    auto check=[&](Profile p){
        ++actions;
        if(p.danger.has(0)){++positive;return;}
        if(!p.color){std::cout<<"candidate at state "<<processed<<" action "<<actions<<std::endl;std::exit(3);}
        if(base_suffices(p)){++basic;return;}
        insert(std::move(p));
    };
    while(!queue.empty()){
        const Profile& a=*queue.front();queue.pop_front();++processed;
        for(int e=0;e<10;++e){auto p=add_edges(a,1<<e);p.color=a.color&proper[1<<e];check(std::move(p));}
        check(capped(a));
        for(int v=0;v<5;++v){auto p=permute(a,group[swap_to_last[v]]);check(slide(p,false));check(slide(p,true));}
        if(processed%1000==0)std::cerr<<"processed="<<processed<<" discovered="<<seen.size()<<" actions="<<actions<<" dominated="<<subsumed<<'\n';
        if(seen.size()>limit){std::cerr<<"state limit at "<<processed<<" processed, "<<seen.size()<<" discovered\n";return 1;}
    }
    std::cerr<<"exhausted states="<<processed<<" actions="<<actions<<" base reductions="<<basic<<" certified transitions="<<positive<<" dominated="<<subsumed<<'\n';
    if(argc>3 && std::string(argv[3])=="profiles") for(const auto& state:seen) write_profile(state,std::cout);
    return 0;
}
