// Exact gluing search within a supplied collection of four-terminal profiles.
// Each row records feasible color patterns, routable boundary graphs, boundary
// completions containing TK6 and a graph6 representative with terminals 0..3.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using U=uint64_t;
using P=std::array<int,4>;
constexpr int pairs[][2]={{0,1},{0,2},{0,3},{1,2},{1,3},{2,3}};
int pop(U x){return __builtin_popcountll(x);}
int low(U x){return __builtin_ctzll(x);}
U unit(int i){return U(1)<<i;}
std::vector<P> patterns;
unsigned valid[64]{};
struct Motion {P perm;std::array<int,64> fill{};std::array<int,15> pat{};};
std::vector<Motion> motions;
void partitions(P a,int v,int used) {
    if(v==4) {patterns.push_back(a);return;}
    for(int c=0;c<=used;++c) {a[v]=c;partitions(a,v+1,std::max(used,c+1));}
}
void setup() {
    partitions({},0,0);
    for(int j=0;j<15;++j) {
        int eq=0;for(int i=0;i<6;++i) if(patterns[j][pairs[i][0]]==patterns[j][pairs[i][1]]) eq|=1<<i;
        for(int f=0;f<64;++f) if(!(f&eq)) valid[f]|=1u<<j;
    }
    P p{0,1,2,3};
    do {
        Motion m;m.perm=p;
        for(int f=0;f<64;++f) for(int i=0;i<6;++i) if(f&(1<<i)) {
            int u=p[pairs[i][0]],v=p[pairs[i][1]];if(u>v) std::swap(u,v);
            for(int j=0;j<6;++j) if(pairs[j][0]==u && pairs[j][1]==v) m.fill[f]|=1<<j;
        }
        for(int j=0;j<15;++j) {
            P b{},normalize{-1,-1,-1,-1};int next=0;
            for(int i=0;i<4;++i) b[p[i]]=patterns[j][i];
            for(auto& c:b) {if(normalize[c]<0) normalize[c]=next++;c=normalize[c];}
            m.pat[j]=std::find(patterns.begin(),patterns.end(),b)-patterns.begin();
        }
        motions.push_back(m);
    } while(std::next_permutation(p.begin(),p.end()));
}
template<size_t N> U remap(U old,const std::array<int,N>& table) {
    U out=0;for(;old;old &= old-1) out|=unit(table[low(old)]);
    return out;
}
struct Piece {unsigned color;U route,danger;std::string graph;P perm;};
bool dominates(const Piece& a,const Piece& b) {
    return !(a.color&~b.color) && !(a.route&~b.route) && !(a.danger&~b.danger);
}
bool pair_ok(const Piece& a,const Piece& b) {return !(a.route&b.danger) && !(b.route&a.danger);}
U combined(U left,U right) {
    U result=0;
    for(U a=left;a;a &= a-1) for(U b=right;b;b &= b-1) result|=unit(low(a)|low(b));
    return result;
}
std::vector<Piece> read_pieces(int argc,char** argv) {
    std::vector<Piece> out;std::set<std::tuple<unsigned,U,U>> seen;
    for(int i=1;i<argc;++i) {
        std::ifstream in(argv[i]);if(!in) throw std::runtime_error("missing profile list");
        unsigned c;U r,d;std::string g;
        while(in>>c>>r>>d>>g) for(const auto& m:motions) {
            auto rc=unsigned(remap(c,m.pat));U rr=remap(r,m.fill),rd=remap(d,m.fill);
            if(seen.emplace(rc,rr,rd).second) out.push_back({rc,rr,rd,g,m.perm});
        }
        if(!in.eof()) throw std::runtime_error("bad profile or candidate record");
    }
    return out;
}
class Assembly {
    int edges;
    std::vector<Piece> parts;
    std::set<std::vector<int>> visited;
    void report(const std::vector<int>& ids) {
        std::cout<<"candidate boundary="<<edges<<" pieces="<<ids.size()<<'\n';
        for(int i:ids) {
            std::cout<<parts[i].graph<<' ';
            for(int v:parts[i].perm) std::cout<<v;
            std::cout<<'\n';
        }
        std::cout.flush();
    }
    bool search(const std::vector<int>& ids,unsigned possible,const std::vector<int>& options) {
        if(!visited.insert(ids).second) return false;
        for(int i:ids) {
            U outside=1;
            for(int j:ids) if(j!=i) outside=combined(outside,parts[j].route);
            if(outside&parts[i].danger) return false;
        }
        if(!possible) {report(ids);return true;}
        int best=-1,fewest=options.size()+1;
        for(U p=possible;p;p &= p-1) {
            int b=low(p),n=0;for(int j:options) if(!(parts[j].color&unit(b))) ++n;
            if(!n) return false;
            if(n<fewest) {fewest=n;best=b;}
        }
        for(int j:options) if(!(parts[j].color&unit(best))) {
            auto next=ids;next.insert(std::lower_bound(next.begin(),next.end(),j),j);
            auto allowed=possible&parts[j].color;
            std::vector<int> rest;
            if(allowed) for(int k:options) if(k!=j && (allowed&~parts[k].color) && pair_ok(parts[j],parts[k])) rest.push_back(k);
            if(search(next,allowed,rest)) return true;
        }
        return false;
    }
public:
    Assembly(int fixed,const std::vector<Piece>& all):edges(fixed) {
        std::vector<Piece> list;
        for(auto p:all) {
            p.color&=valid[fixed];
            if(p.color==valid[fixed] || (p.danger&unit(fixed))) continue;
            U danger=0,routes=0;
            for(int f=0;f<64;++f) {
                if(p.danger&unit(f|fixed)) danger|=unit(f);
                if(p.route&unit(f)) routes|=unit(f&~fixed);
            }
            p.danger=danger;p.route=routes;
            bool reducible=false;
            for(U r=routes;r;r &= r-1) if(!(valid[fixed|low(r)]&~p.color)) {reducible=true;break;}
            if(!reducible) list.push_back(std::move(p));
        }
        auto weight=[](const Piece& p){return pop(p.color)+pop(p.route)+pop(p.danger);};
        std::sort(list.begin(),list.end(),[&](const Piece& a,const Piece& b){return weight(a)<weight(b);});
        for(const auto& p:list) {
            bool weaker=false;for(const auto& q:parts) if(dominates(q,p)) {weaker=true;break;}
            if(!weaker) parts.push_back(p);
        }
    }
    bool run() {
        std::vector<int> all;for(int i=0;i<int(parts.size());++i) all.push_back(i);
        bool hit=search({},valid[edges],all);
        std::cerr<<"edges="<<edges<<" undominated="<<parts.size()<<" combinations="<<visited.size()<<" hit="<<hit<<'\n';
        return hit;
    }
};
int main(int argc,char** argv) {
    if(argc<2) throw std::runtime_error("supply at least one profile list");
    setup();auto all=read_pieces(argc,argv);
    std::cerr<<"labeled profiles="<<all.size()<<'\n';
    for(int e=0;e<64;++e) {
        if(std::any_of(motions.begin(),motions.end(),[&](const Motion& m){return m.fill[e]<e;})) continue;
        if(Assembly(e,all).run()) return 3;
    }
}
