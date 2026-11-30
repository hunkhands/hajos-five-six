// Independent tests of the five-terminal recurrences on ordinary graphs.
#define main frontier_main
#include "five_frontier.cpp"
#undef main
#define HAJOS_MAX_VERTICES 30
#include "certified_graph.hpp"
#include <random>

using Ends = std::pair<int,int>;
using Boundary = std::array<int,5>;

void add_link(Matrix& g,int u,int v) {
    g[u] |= bit(v);
    g[v] |= bit(u);
}

bool precolor(const Matrix& g,Mask left,std::array<Mask,5>& classes) {
    if (!left) return true;
    int best=-1, choices=0, best_size=6;
    for (Mask m=left;m;m &= m-1) {
        int v=first(m), available=0;
        for (int c=0;c<5;++c) if (!(g[v]&classes[c])) available |= 1<<c;
        int size=pop(available);
        if (!size) return false;
        if (size<best_size) {best=v;choices=available;best_size=size;}
    }
    for (int m=choices;m;m &= m-1) {
        int c=low(m);
        classes[c] |= bit(best);
        bool ok=precolor(g,left^bit(best),classes);
        classes[c] ^= bit(best);
        if (ok) return true;
    }
    return false;
}

U direct_colors(const Matrix& g,int n,const Boundary& s) {
    U answer=0;
    for (int i=0;i<52;++i) {
        std::array<Mask,5> classes{};
        bool ok=true;
        Mask left=bit(n)-1;
        for (int j=0;j<5;++j) {
            int v=s[j], c=partitions[i][j];
            if (g[v]&classes[c]) {ok=false;break;}
            classes[c] |= bit(v); left ^= bit(v);
        }
        if (ok && precolor(g,left,classes)) answer |= one(i);
    }
    return answer;
}

using Routes=std::vector<std::vector<Mask>>;
void list_paths(const Matrix& g,int current,int end,Mask available,Mask path,
                std::vector<Mask>& possibilities) {
    if (g[current]&bit(end)) {possibilities.push_back(path);return;}
    for (Mask m=g[current]&available;m;m &= m-1) {
        int v=first(m);
        list_paths(g,v,end,available^bit(v),path|bit(v),possibilities);
    }
}
bool choose_paths(const Routes& routes,size_t i,Mask used) {
    if (i==routes.size()) return true;
    for (Mask path:routes[i])
        if (!(path&used) && choose_paths(routes,i+1,used|path)) return true;
    return false;
}
bool direct_routes(const Matrix& g,int n,const Boundary& s,int fill,int hub=-1) {
    Mask interior=bit(n)-1;
    for (int v:s) interior ^= bit(v);
    if (hub>=0) interior ^= bit(hub);
    std::vector<Ends> requests;
    for (int m=fill;m;m &= m-1) {
        auto [u,v]=pairs[low(m)];
        requests.emplace_back(s[u],s[v]);
    }
    if (hub>=0) for (int v:s) requests.emplace_back(hub,v);
    Routes routes;
    for (auto [u,v]:requests) if (!(g[u]&bit(v))) {
        if (routes.size()>=size_t(count(interior))) return false;
        routes.emplace_back();
        list_paths(g,u,v,interior,0,routes.back());
        if (routes.back().empty()) return false;
    }
    std::sort(routes.begin(),routes.end(),[](const auto& a,const auto& b){return a.size()<b.size();});
    return choose_paths(routes,0,0);
}

int main(int argc,char** argv) {
    int trials=argc>1 ? std::stoi(argv[1]) : 250;
    int fill_count=argc>2 ? std::stoi(argv[2]) : 12;
    int seed=argc>3 ? std::stoi(argv[3]) : 123457;
    std::mt19937 rng(seed); setup();
    long long fillings=0, negatives=0, profiles=0;
    for (int t=0;t<trials;++t) {
        Matrix g{};
        int n=5, f=rng()%1024;
        Boundary s{0,1,2,3,4};
        for (int m=f;m;m &= m-1) {auto [u,v]=pairs[low(m)];add_link(g,u,v);}
        Profile p; p.color=proper[0];p.route.add(0);p.apex.add(1023);
        p=add_edges(p,f);p.color=proper[f];
        for (int step=0;step<16 && n<=13;++step) {
            if (direct_colors(g,n,s)!=p.color) {std::cerr<<"colors "<<t<<' '<<step<<'\n';return 2;}
            ++profiles;
            Mask boundary=0;for (int v:s) boundary |= bit(v);
            for (int j=0;j<fill_count;++j) {
                int e=fill_count==1024?j:j==0?0:j==1?1023:int(rng()%1024);
                Matrix filled=g;
                for (int m=e;m;m &= m-1) {auto [u,v]=pairs[low(m)];add_link(filled,s[u],s[v]);}
                bool r=direct_routes(g,n,s,e), a=false;
                for (Mask m=(bit(n)-1)^boundary;m && !a;m &= m-1) a=direct_routes(g,n,s,e,first(m));
                bool d=certified(filled,n);
                bool b=d || certified(add_vertex(filled,n,boundary),n+1);
                if (r!=p.route.has(e) || a!=p.fan.has(e) || d!=p.danger.has(e) || b!=p.apex.has(e)) {
                    std::cerr<<"profile mismatch at trial "<<t<<" step "<<step<<" order "<<n<<" fill "<<e
                             <<" direct "<<r<<a<<d<<b<<" profile "<<p.route.has(e)<<p.fan.has(e)
                             <<p.danger.has(e)<<p.apex.has(e)<<" graph "<<graph6(g,n)<<" roots ";
                    for(int v:s)std::cerr<<v<<' '; std::cerr<<'\n';return 2;
                }
                ++fillings;negatives+=!d;
            }
            if (p.danger.has(0) && rng()%3) break;
            int op=rng()%6;
            if (op<3) {
                int edge=rng()%10;auto [u,v]=pairs[edge];add_link(g,s[u],s[v]);
                auto c=p.color&proper[1<<edge];p=add_edges(p,1<<edge);p.color=c;
            } else if (op==3) {g=add_vertex(g,n++,boundary);p=capped(p);}
            else {
                int v=rng()%5;bool edge=rng()%2;
                std::swap(s[v],s[4]);p=permute(p,group[swap_to_last[v]]);
                g=add_vertex(g,n,edge?bit(s[4]):0);s[4]=n++;p=slide(p,edge);
            }
        }
    }
    std::cout<<"matched "<<profiles<<" color profiles, "<<fillings<<" four-part comparisons, "
             <<negatives<<" subdivision-free filled graphs\n";
}
