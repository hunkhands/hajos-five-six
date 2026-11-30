// Search for five-chromatic graphs without TK5. At a four-terminal
// separator, if branches occur on both strict sides, one side has exactly
// one. That side supplies a four-fan and optional disjoint terminal paths.
#define main four_port_old_driver
#include "clique_frontier.cpp"
#undef main
#include <unordered_map>

using Local=std::array<int,10>;
using Four=std::array<int,4>;
const Four initial{0,1,2,3};
const Edges boundary_edges=pairs(Labels{0,1,2,3});
void add_link(Local& g,int u,int v){g[u]|=1<<v;g[v]|=1<<u;}
void add_hub(Local& g,int v,const Four& boundary){for(int u:boundary)add_link(g,u,v);}
void add_edges(Local& g,const Four& b,int mask) {
    for(;mask;mask&=mask-1){auto [u,v]=boundary_edges[first(mask)];add_link(g,b[u],b[v]);}
}
void interiors5(const Local& g,int u,int target,int free,int path,std::vector<int>& ways) {
    if(g[u]&(1<<target)){ways.push_back(path);return;}
    for(int a=free&g[u];a;a&=a-1) {
        int v=first(a);interiors5(g,v,target,free&~g[u],path|(1<<v),ways);
    }
}
bool pack5(const std::vector<std::vector<int>>& ways,size_t i,int free) {
    if(i==ways.size())return true;
    for(int w:ways[i])if(!(w&~free)&&pack5(ways,i+1,free^w))return true;
    return false;
}
bool realize5(const Local& g,int n,int roots,const Local& wanted) {
    int free=((1<<n)-1)^roots;
    std::vector<std::vector<int>> ways;
    for(int s=roots;s;s&=s-1) {
        int v=first(s);
        for(int m=wanted[v]&((1<<v)-1)&~g[v];m;m&=m-1) {
            if(int(ways.size())>=size(free))return false;
            ways.emplace_back();interiors5(g,v,first(m),free,0,ways.back());if(ways.back().empty())return false;
        }
    }
    return pack5(ways,0,free);
}
bool clique5(const Local& g,int n) {
    int choices=0;for(int i=0;i<n;++i)if(size(g[i])>=4)choices|=1<<i;
    for(int s=choices;s;s=(s-1)&choices)if(size(s)==5) {
        Local want{};for(int t=s;t;t&=t-1){int v=first(t);want[v]=s^(1<<v);}
        if(realize5(g,n,s,want))return true;
    }
    return false;
}
struct Kern {
    U route=0,fan=0,danger=0,cap=0;
    void include(const Kern& p){route|=p.route;fan|=p.fan;danger|=p.danger;cap|=p.cap;}
};
Kern bare_metrics(const Local& g,int n) {
    Kern p;Local hub=g;add_hub(hub,n,initial);
    for(int f=0;f<64;++f) {
        Local want{};add_edges(want,initial,f);
        if(realize5(g,n,15,want))p.route|=unit(f);
        for(int i=4;i<n;++i)if(size(g[i])>=4) {
            Local star=want;add_hub(star,i,initial);
            if(realize5(g,n,15|(1<<i),star)){p.fan|=unit(f);break;}
        }
        auto h=g,cap=hub;add_edges(h,initial,f);add_edges(cap,initial,f);
        bool known=false,cap_known=false;
        for(int s=f;s;s&=s-1) {
            U lesser=unit(f^(s&-s));known|=bool(p.danger&lesser);cap_known|=bool(p.cap&lesser);
        }
        if(known||clique5(h,n))p.danger|=unit(f);
        if(known||cap_known||(p.danger&unit(f))||clique5(cap,n+1))p.cap|=unit(f);
    }
    return p;
}
std::unordered_map<U,Kern> geometry,with_boundary;
Kern metrics(const Local& input,int n,const Four& b) {
    std::array<int,10> order{};int touched=0,k=0;
    for(int v:b){order[k++]=v;touched|=1<<v;}
    for(int s=((1<<n)-1)^touched;s;s&=s-1)order[k++]=first(s);
    Local stripped{};U key=U(n)<<56;int f=0,bit_number=0;
    for(int i=0;i<6;++i) {auto [a,c]=boundary_edges[i];if(input[b[a]]&(1<<b[c]))f|=1<<i;}
    for(int j=4;j<n;++j)for(int i=0;i<j;++i,++bit_number)if(input[order[i]]&(1<<order[j])) {
        key|=unit(6+bit_number);add_link(stripped,i,j);
    }
    U full=key|f;auto already=with_boundary.find(full);
    if(already!=with_boundary.end()) return already->second;
    auto [it,fresh]=geometry.try_emplace(key);
    if(fresh)it->second=bare_metrics(stripped,n);
    const Kern& base=it->second;Kern p;
    for(int mask=0;mask<64;++mask) {
        if(base.route&unit(mask&~f))p.route|=unit(mask);
        if(base.fan&unit(mask&~f))p.fan|=unit(mask);
        if(base.danger&unit(mask|f))p.danger|=unit(mask);
        if(base.cap&unit(mask|f))p.cap|=unit(mask);
    }
    with_boundary.emplace(full,p);return p;
}
std::vector<int> maxima(U family) {
    std::vector<int> out;
    for(U m=family;m;m&=m-1){
        int f=first(m);bool best=true;
        for(int e=63^f;e&&best;e&=e-1)best=!(family&unit(f|(e&-e)));
        if(best)out.push_back(f);
    }
    return out;
}
struct Piece5 {
    unsigned color=0;Kern k;
    auto key()const{return std::make_tuple(color,k.route,k.fan,k.danger,k.cap);}
    bool dominates(const Piece5& b)const{
        return !(color&~b.color || k.route&~b.k.route || k.fan&~b.k.fan ||
                 k.danger&~b.k.danger || k.cap&~b.k.cap);
    }
};
struct Oriented5 {
    Piece5 p;std::vector<int> options;int permutation;
    Oriented5(Piece5 p,int permutation):p(p),options(maxima(p.k.route)),permutation(permutation) {
        for(int f:maxima(p.k.fan))options.push_back(f+64);
    }
};
struct Node5 {
    std::vector<Oriented5> orbit;int depth;bool live=true;
    Node5(Piece5 p,int d):depth(d) {
        std::set<decltype(p.key())> known;
        for(size_t i=0;i<motions[4].size();++i) {
            const auto& m=motions[4][i];auto translate=[&](U u){return remap(u,m.masks.data());};
            Piece5 q{unsigned(remap(p.color,m.patterns.data())),
                     {translate(p.k.route),translate(p.k.fan),translate(p.k.danger),translate(p.k.cap)}};
            if(known.insert(q.key()).second)orbit.emplace_back(q,i);
        }
    }
};
struct Junction5 {
    int n;Four a,b,c;unsigned colors[15][15]{};
    std::unordered_map<int,Kern> center,exterior_a,exterior_b;
    Junction5(int x):n(4+x) {
        int ai=0,bi=0,ci=0;
        for(int i=0;i<n;++i) {
            if(i<2*x || i>=3*x)a[ai++]=i;
            if(i<x || i>=2*x)b[bi++]=i;
            if(i>=x)c[ci++]=i;
        }
        Labels aa(a.begin(),a.end()),bb(b.begin(),b.end()),cc(c.begin(),c.end());
        for(const auto& p:parts[n])if(*std::max_element(p.begin(),p.end())<4)
            colors[restrict_colors(p,aa)][restrict_colors(p,bb)]|=1u<<restrict_colors(p,cc);
    }
    void add_option(Local& g,int& vertices,const Four& ports,int f)const {
        add_edges(g,ports,f&63);if(f&64)add_hub(g,vertices++,ports);
    }
    Kern local(int i,int j) {
        int id=i*128+j;auto [it,fresh]=center.try_emplace(id);
        if(fresh) {Local g{};int v=n;add_option(g,v,a,i);add_option(g,v,b,j);it->second=metrics(g,v,c);}
        return it->second;
    }
    Kern completion(bool host_a,int other,int filling) {
        auto& cache=host_a?exterior_a:exterior_b;int id=other*128+filling;
        auto [it,fresh]=cache.try_emplace(id);
        if(fresh) {
            Local g{};int v=n;add_option(g,v,host_a?b:a,other);add_option(g,v,c,filling);
            it->second=metrics(g,v,host_a?a:b);
        }
        return it->second;
    }
    bool hosts(bool left,const Oriented5& h,const Oriented5& other,int f) {
        for(int o:other.options) {auto x=completion(left,o,f);if((h.p.k.danger&x.route)||(h.p.k.cap&x.fan))return true;}
        return false;
    }
    // Return 1 for a subdivision, 2 for a simpler representable piece,
    // 3 for a noncolorable subdivision-free graph, 0 for a new profile.
    int combine(const Oriented5& lhs,const Oriented5& rhs,Piece5& p,bool raw=false) {
        for(unsigned i=lhs.p.color;i;i&=i-1)for(unsigned j=rhs.p.color;j;j&=j-1)
            p.color|=colors[first(i)][first(j)];
        for(int i:lhs.options)for(int j:rhs.options)p.k.include(local(i,j));
        auto hosted=[&](int f){return hosts(true,lhs,rhs,f)||hosts(false,rhs,lhs,f);};
        if(hosted(0))p.k.danger|=1;
        if(!raw) {
            if(p.k.danger&1)return 1;
            if(!p.color)return 3;
            for(U u=p.k.route;u;u&=u-1)if(!(bases[4][first(u)].color&~p.color))return 2;
            for(U u=p.k.fan;u;u&=u-1)if(!(bases[4][first(u)].color&~(1u<<14)&~p.color))return 2;
        }
        for(int f=0;f<64;++f) {
            U bit=unit(f);bool d=p.k.danger&bit,h=p.k.cap&bit;
            for(int e=f;e&&!(d&&h);e&=e-1) {
                U small=unit(f^(e&-e));d|=bool(p.k.danger&small);h|=bool(p.k.cap&small);
            }
            if(d||hosted(f))p.k.danger|=bit;
            if(h||(p.k.danger&bit)||hosted(f|64))p.k.cap|=bit;
        }
        return 0;
    }
};
#ifndef FOUR_PORT_FIVE_LIBRARY
int main(int argc,char** argv) {
    setup(false);int max_depth=argc>1?std::stoi(argv[1]):50;
    std::deque<Node5> db;std::vector<std::array<int,5>> history;
    auto insert=[&](Piece5 p,int d,std::array<int,5> trace){
        for(const auto& q:db)if(q.live)for(const auto& o:q.orbit)if(o.p.dominates(p))return;
        Node5 saved(p,d);
        for(auto& q:db)if(q.live)for(const auto& o:saved.orbit)if(o.p.dominates(q.orbit[0].p)){q.live=false;break;}
        db.push_back(std::move(saved));history.push_back(trace);
    };
    for(int o=0;o<128;++o) {
        Local g{};add_edges(g,initial,o&63);if(o&64)add_hub(g,4,initial);
        auto k=metrics(g,4+bool(o&64),initial);if(k.danger&1)continue;
        unsigned color=bases[4][o&63].color;if(o&64)color&=~(1u<<14);
        insert({color,k},0,{-1,o,0,0,0});
    }
    std::array<Junction5,3> shapes{Junction5(0),Junction5(1),Junction5(2)};uint64_t merges=0;
    for(int d=1;d<=max_depth;++d) {
        size_t before=db.size();
        for(size_t s=0;s<shapes.size();++s) for(size_t i=0;i<before;++i)for(size_t j=i;j<before;++j) {
            if(!db[i].live||!db[j].live||std::max(db[i].depth,db[j].depth)!=d-1)continue;
            for(const auto& a:db[i].orbit)for(const auto& b:db[j].orbit) {
                Piece5 p;++merges;int result=shapes[s].combine(a,b,p);
                std::array<int,5> trace{int(s),int(i),a.permutation,int(j),b.permutation};
                if(result==3) {
                    history.push_back(trace);
                    for(size_t h=0;h<history.size();++h) {std::cout<<h;for(int v:history[h])std::cout<<' '<<v;std::cout<<'\n';}
                    return 3;
                }
                if(!result)insert(p,d,trace);
            }
        }
        size_t live=0;for(const auto& n:db)live+=n.live;
        std::cerr<<"depth="<<d<<" live="<<live<<" records="<<db.size()<<" merges="<<merges<<" local geometries="<<geometry.size()<<'\n';
        if(db.size()==before){
            std::cerr<<"fixed point\n";
            if(argc>2 && std::string(argv[2])=="profiles") {
                std::vector<int> order(history.size());
                for(size_t h=0;h<db.size();++h) {
                    const auto& row=history[h];
                    order[h]=row[0]<0?4+bool(row[1]&64):order[row[1]]+order[row[3]]-(4-row[0]);
                    for(const auto& orientation:db[h].orbit) {
                        const auto& p=orientation.p;
                        std::cout<<p.color<<' '<<p.k.route<<' '<<p.k.fan<<' '<<p.k.danger<<' '<<p.k.cap<<' '<<order[h]-4<<'\n';
                    }
                }
            }
            return 0;
        }
    }
    return 1;
}
#endif
